'use strict';
// Local stand-in for the remote's network side, so the emulator can drive the real Home
// Assistant and Spotify. No packages needed:
//
//   node server.js          then open http://127.0.0.1:8888
//
//   /            the emulator (index.html), in live mode
//   /settings    the remote's settings website: the firmware's own page, read from portal_html.h
//   /api/...     what net/portal.cpp answers; settings are kept in settings.json next to this file
//   /emu/...     what the emulator calls instead of net/ha_client and net/spotify_client
//   /callback    where Spotify sends the browser after signing in (same Redirect URI as the firmware)
//
// Wi-Fi isn't real: the PC's own connection is used. Only this PC can reach the server.

const http = require('http'), https = require('https'), fs = require('fs'), path = require('path'), crypto = require('crypto');

const HOST = '127.0.0.1', PORT = 8888;
const ROOT = __dirname, FW = path.join(ROOT, '..', 'firmware', 'src');
const STORE_FILE = path.join(ROOT, 'settings.json');   // holds tokens: kept out of git
const REDIRECT_URI = `http://${HOST}:${PORT}/callback`;
const FORM = 'application/x-www-form-urlencoded';
const sleep = ms => new Promise(r => setTimeout(r, ms));
const parseJson = t => { try { return JSON.parse(t); } catch (e) { return null; } };

const VERSION = (fs.readFileSync(path.join(FW, 'config', 'version.h'), 'utf8').match(/FW_VERSION = "([^"]*)"/) || [])[1] || '?';
const portalHtml = () => fs.readFileSync(path.join(FW, 'net', 'portal_html.h'), 'utf8').split('R"HTML(')[1].split(')HTML"')[0];

// ============================ Settings (the remote's flash) ============================

let store = parseJson(fs.existsSync(STORE_FILE) ? fs.readFileSync(STORE_FILE, 'utf8') : '') || {};
const save = () => fs.writeFileSync(STORE_FILE, JSON.stringify(store, null, 2));

// One HTTP(S) request. Redirects aren't followed (HTTPClient doesn't either). status < 0 = no reply.
function request(method, url, { headers = {}, body = '', insecure = false, timeout = 10000 } = {}) {
  return new Promise(resolve => {
    let u;
    try { u = new URL(url); } catch (e) { return resolve({ status: -1, text: '' }); }
    const h = { ...headers };
    if (method !== 'GET') h['Content-Length'] = Buffer.byteLength(body);
    const req = (u.protocol === 'https:' ? https : http).request(u, { method, headers: h, rejectUnauthorized: !insecure, timeout }, res => {
      let text = '';
      res.setEncoding('utf8');
      res.on('data', c => text += c);
      res.on('end', () => resolve({ status: res.statusCode, text }));
    });
    req.on('timeout', () => req.destroy(new Error('timed out')));
    req.on('error', e => { console.log(`${method} ${url}: ${e.message}`); resolve({ status: -1, text: '' }); });
    req.end(body);
  });
}

// ============================ Home Assistant (net/ha_client) ============================

async function haRequest(url, token, method, p, body = '') {
  const headers = { Authorization: 'Bearer ' + token };
  if (body) headers['Content-Type'] = 'application/json';
  // Home servers usually have self-signed or LAN-only certificates.
  const r = await request(method, url + p, { headers, body, insecure: true });
  if (r.status === 401) r.error = "Home Assistant didn't accept the access token.";
  else if (r.status >= 300 && r.status < 400) r.error = 'That address redirects somewhere else. Try https:// or the address it redirects to.';
  else if (r.status < 0) r.error = "Couldn't reach Home Assistant at that address.";
  else if (r.status !== 200) r.error = `Home Assistant replied with error ${r.status}.`;
  return r;
}

async function haTest(url, token) {
  const r = await haRequest(url, token, 'GET', '/api/config');
  if (r.error) return { error: r.error };
  return { version: (parseJson(r.text) || {}).version || '' };
}

function haSaved() {
  if (!store.ha) throw new Error('Home Assistant not set up. Set it up in the web app.');
  return store.ha;
}

const GROUPS_TEMPLATE = JSON.stringify({ template:
  "{% for s in states | selectattr('entity_id', 'in', integration_entities('group')) | sort(attribute='name') %}" +
  '{{ s.entity_id }}\t{{ s.name }}\n{% endfor %}' });

async function haGroups() {
  const { url, token } = haSaved();
  const r = await haRequest(url, token, 'POST', '/api/template', GROUPS_TEMPLATE);
  if (r.error) throw new Error(r.error);
  return r.text.split('\n').map(l => l.split('\t')).filter(p => p.length > 1 && p[0]).map(([id, name]) => ({ id, name }));
}

// Turns the entities all off if any of them is on, otherwise all on.
async function haToggle(ids) {
  const { url, token } = haSaved();
  const list = ids.replace(/ /g, '').split(',').filter(Boolean);
  const check = JSON.stringify({ template: `{{ ['${list.join("', '")}'] | select('is_state', 'on') | list | count > 0 }}` });
  let r = await haRequest(url, token, 'POST', '/api/template', check);
  if (r.error) throw new Error(r.error);
  const service = r.text.startsWith('True') ? 'turn_off' : 'turn_on';
  r = await haRequest(url, token, 'POST', '/api/services/homeassistant/' + service, JSON.stringify({ entity_id: list }));
  if (r.error) throw new Error(r.error);
}

// ============================ Spotify (net/spotify_client) ============================

const ACCOUNTS = 'https://accounts.spotify.com', API = 'https://api.spotify.com/v1';
const SCOPES = 'playlist-read-private playlist-read-collaborative user-read-playback-state user-modify-playback-state';
const NOT_SET_UP = 'Spotify not set up. Connect it in the web app.';
const SIGNED_OUT = 'Spotify sign-in expired. Connect it again in the web app.';
const SETTLE_MS = 500;
const ok = s => s >= 200 && s < 300;

function spErrorFor(code, raw) {
  if (code < 0) return "Couldn't reach Spotify.";
  if (code === 401) return SIGNED_OUT;
  if (code === 403) return raw.includes('PREMIUM_REQUIRED') ? 'Spotify Premium is needed to control playback.' : 'Spotify refused that.';
  if (code === 404) return raw.includes('NO_ACTIVE_DEVICE') ? 'No Spotify device. Open Spotify on a phone or speaker.' : "Spotify couldn't find that.";
  if (code === 429) return 'Spotify is busy. Try again in a minute.';
  return `Spotify replied with error ${code}.`;
}

// The screen font is plain ASCII (same table as the firmware).
const LATIN1 = 'AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy';
function toAscii(s) {
  let o = '';
  for (const ch of s || '') {
    const cp = ch.codePointAt(0);
    if (cp < 0x80) o += ch;
    else if (cp >= 0xC0 && cp <= 0xFF) o += LATIN1[cp - 0xC0];
    else if (cp === 0x2018 || cp === 0x2019) o += "'";
    else if (cp === 0x201C || cp === 0x201D) o += '"';
    else if (cp === 0x2013 || cp === 0x2014) o += '-';
    else if (cp === 0x2026) o += '...';
    else if (cp >= 0xA0 && cp < 0xC0) o += ' ';
    else o += '?';
  }
  return o;
}

let accessToken = '', tokenUntil = 0;

async function refreshAccess() {
  const sp = store.spotify;
  if (!sp) throw new Error(NOT_SET_UP);
  const r = await request('POST', ACCOUNTS + '/api/token', { headers: { 'Content-Type': FORM },
    body: new URLSearchParams({ grant_type: 'refresh_token', refresh_token: sp.refresh, client_id: sp.clientId }).toString() });
  if (r.status !== 200) throw new Error(r.status === 400 ? SIGNED_OUT : spErrorFor(r.status, r.text));
  const j = parseJson(r.text) || {};
  accessToken = j.access_token || '';
  tokenUntil = Date.now() + ((j.expires_in || 3600) - 60) * 1000;
  if (j.refresh_token && j.refresh_token !== sp.refresh) { sp.refresh = j.refresh_token; save(); }
}

// A Web API call as the user. Refreshes the access token when needed and retries once on 401.
async function api(method, p, body = '') {
  if (!accessToken || Date.now() >= tokenUntil) await refreshAccess();
  const send = () => request(method, API + p, { headers: { Authorization: 'Bearer ' + accessToken, ...(body ? { 'Content-Type': 'application/json' } : {}) }, body });
  let r = await send();
  if (r.status === 401) { await refreshAccess(); r = await send(); }
  if (!ok(r.status)) console.log(`Spotify ${method} ${p}: ${r.status} ${r.text}`);
  return r;
}
async function must(method, p, body) {
  const r = await api(method, p, body);
  if (!ok(r.status)) throw new Error(spErrorFor(r.status, r.text));
  return r;
}

async function readPlayer() {
  const r = await must('GET', '/me/player?additional_types=episode');
  const j = r.status === 204 ? null : parseJson(r.text);
  const item = j && j.item;
  if (!item) return { active: false, playing: false, track: '', artist: '', progressMs: 0, durationMs: 0 };
  const artist = (item.artists && item.artists[0] && item.artists[0].name) || (item.show && item.show.name) || '';
  return { active: true, playing: !!j.is_playing, track: toAscii(item.name), artist: toAscii(artist),
           progressMs: j.progress_ms || 0, durationMs: item.duration_ms || 0 };
}

async function readPlaylists() {
  const j = parseJson((await must('GET', '/me/playlists?limit=50')).text) || {};
  return (j.items || []).map(o => {
    const total = (o.items && o.items.total) ?? (o.tracks && o.tracks.total) ?? -1;   // renamed in February 2026
    return { name: toAscii(o.name), uri: o.uri, tracks: total };
  });
}

// Start playback (a playlist, or resume). With no active device, use the first one Spotify lists.
async function play(uri) {
  const body = uri ? JSON.stringify({ context_uri: uri }) : '';
  const r = await api('PUT', '/me/player/play', body);
  if (r.status !== 404) {
    if (!ok(r.status)) throw new Error(spErrorFor(r.status, r.text));
    return;
  }
  const d = await api('GET', '/me/player/devices');
  const id = d.status === 200 && ((parseJson(d.text) || {}).devices || [])[0]?.id;
  if (!id) throw new Error(spErrorFor(r.status, r.text));
  await must('PUT', '/me/player/play?device_id=' + encodeURIComponent(id), body);
}

async function spotifyJob(cmd, uri) {
  let playlists;
  switch (cmd) {
    case 'refresh': break;
    case 'playlists': playlists = await readPlaylists(); break;
    case 'play': await play(uri); break;
    case 'resume': await play(''); break;
    case 'pause': await must('PUT', '/me/player/pause'); break;
    case 'next': await must('POST', '/me/player/next'); break;
    case 'previous': await must('POST', '/me/player/previous'); break;
    default: throw new Error('Unknown command.');
  }
  if (cmd !== 'refresh' && cmd !== 'playlists') await sleep(SETTLE_MS);   // Spotify takes a moment to show it
  return { player: await readPlayer(), playlists };
}

// ---- sign-in (PKCE) ----
let auth = null;   // the sign-in in progress: {clientId, verifier, state}

function spotifyAuthStart(clientId) {
  const verifier = crypto.randomBytes(48).toString('base64url');
  auth = { clientId, verifier, state: crypto.randomBytes(12).toString('hex') };
  const challenge = crypto.createHash('sha256').update(verifier).digest('base64url');
  return ACCOUNTS + '/authorize?' + new URLSearchParams({ response_type: 'code', client_id: clientId, scope: SCOPES,
    redirect_uri: REDIRECT_URI, code_challenge_method: 'S256', code_challenge: challenge, state: auth.state });
}

async function spotifyAuthFinish(pasted) {
  pasted = (pasted || '').trim();
  if (!auth) throw new Error('Press Connect to Spotify first.');
  const q = new URLSearchParams(pasted.includes('?') ? pasted.slice(pasted.indexOf('?') + 1) : pasted.includes('=') ? pasted : '');
  if (q.get('error')) throw new Error('Spotify sign-in was cancelled. Press Connect to Spotify to try again.');
  const code = q.get('code') || (!pasted.includes('=') && !pasted.includes('/') ? pasted : '');
  if (!code) throw new Error('Paste the whole address of the page Spotify sent you to.');
  if (q.get('state') && q.get('state') !== auth.state) throw new Error('That address is from an older try. Press Connect to Spotify again.');

  const t = await request('POST', ACCOUNTS + '/api/token', { headers: { 'Content-Type': FORM }, body: new URLSearchParams({
    grant_type: 'authorization_code', code, redirect_uri: REDIRECT_URI, client_id: auth.clientId, code_verifier: auth.verifier }).toString() });
  if (t.status !== 200) {
    console.log(`Spotify sign-in: ${t.status} ${t.text}`);
    if (t.text.includes('invalid_grant')) throw new Error('That code has expired or was already used. Press Connect to Spotify again.');
    if (t.text.includes('invalid_client')) throw new Error("Spotify doesn't know that Client ID.");
    if (t.text.includes('redirect_uri')) throw new Error(`Add ${REDIRECT_URI} as a Redirect URI in your Spotify app.`);
    throw new Error(spErrorFor(t.status, t.text));
  }
  const tok = parseJson(t.text) || {};
  const me = await request('GET', API + '/me', { headers: { Authorization: 'Bearer ' + tok.access_token } });
  if (me.status !== 200) {
    console.log(`Spotify /me: ${me.status} ${me.text}`);
    throw new Error(me.status === 403 ? 'Spotify refused this account. Add it under User Management in your Spotify app.' : spErrorFor(me.status, me.text));
  }
  const m = parseJson(me.text) || {};
  const user = toAscii(m.display_name || m.id || 'Spotify');
  store.spotify = { clientId: auth.clientId, refresh: tok.refresh_token, user };
  save();
  accessToken = '';
  auth = null;
  console.log(`Spotify account "${user}" connected`);
  return user;
}

// ============================ Settings website (net/portal) ============================

const sessions = new Set();
const sid = req => ((req.headers.cookie || '').match(/sid=([0-9a-f]{32})/) || [])[1] || '';
const loggedIn = req => sessions.has(sid(req));
const newSession = res => { const t = crypto.randomBytes(16).toString('hex'); sessions.add(t); res.setHeader('Set-Cookie', `sid=${t}; Path=/; HttpOnly; SameSite=Strict`); };
const derive = (pass, salt) => crypto.pbkdf2Sync(pass, Buffer.from(salt, 'hex'), 10000, 32, 'sha256').toString('hex');
const WIFI = { saved: 'PC network (emulator)', ip: HOST };

function sendJson(res, code, obj) {
  res.writeHead(code, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' });
  res.end(JSON.stringify(obj));
}
const fail = (res, code, error) => sendJson(res, code, { error });

const routes = {
  'GET /api/state': (req, res) => {
    const s = { hasAccount: !!store.account, loggedIn: loggedIn(req), setupDone: true };
    if (s.loggedIn)
      Object.assign(s, { wifi: WIFI, tryError: '',
        ha: { set: !!store.ha, url: store.ha ? store.ha.url : '' },
        spotify: { set: !!store.spotify, user: store.spotify ? store.spotify.user : '', redirect: REDIRECT_URI },
        update: { installed: VERSION, latest: VERSION } });
    sendJson(res, 200, s);
  },
  'POST /api/account': (req, res, a) => {
    if (store.account) return fail(res, 409, 'An account already exists. Log in instead.');
    const user = (a.get('user') || '').trim(), pass = a.get('pass') || '';
    if (!user || user.length > 32) return fail(res, 400, 'Username must be 1 to 32 characters.');
    if (pass.length < 8 || pass.length > 64) return fail(res, 400, 'Password must be 8 to 64 characters.');
    const salt = crypto.randomBytes(16).toString('hex');
    store.account = { user, salt, hash: derive(pass, salt) };
    save();
    newSession(res);
    sendJson(res, 200, { ok: true });
  },
  'POST /api/login': (req, res, a) => {
    const acc = store.account;
    if (!acc || (a.get('user') || '').trim() !== acc.user || derive(a.get('pass') || '', acc.salt) !== acc.hash)
      return fail(res, 401, 'Wrong username or password.');
    newSession(res);
    sendJson(res, 200, { ok: true });
  },
  'POST /api/logout': (req, res) => {
    sessions.delete(sid(req));
    res.setHeader('Set-Cookie', 'sid=; Path=/; Max-Age=0');
    sendJson(res, 200, { ok: true });
  },
  // Wi-Fi is the PC's: the only "network" connects at once.
  'GET /api/scan': (req, res) => sendJson(res, 200, { scanning: false, networks: [{ ssid: WIFI.saved, secure: false }] }),
  'POST /api/wifi': (req, res) => sendJson(res, 200, { ok: true }),
  'GET /api/wifi': (req, res) => sendJson(res, 200, { state: 'ok', error: '', wifi: WIFI }),
  'POST /api/ha': async (req, res, a) => {
    let url = (a.get('url') || '').trim().replace(/\/+$/, ''), token = (a.get('token') || '').trim();
    if (!/^https?:\/\//.test(url)) return fail(res, 400, 'The address must start with http:// or https://');
    if (url.length > 128) return fail(res, 400, 'That address is too long.');
    if (!token) token = store.ha ? store.ha.token : '';
    if (!token) return fail(res, 400, 'Paste a long-lived access token.');
    // As typed, then with https, then with HA's default port (see handleHaSet in portal.cpp).
    const host = url.slice(url.indexOf('://') + 3);
    const tries = [url];
    if (url.startsWith('http://')) tries.push('https://' + url.slice(7));
    if (!host.includes(':') && !host.includes('/')) tries.push(url + ':8123');
    let first = '';
    for (const t of tries) {
      const r = await haTest(t, token);
      console.log(`HA test ${t}: ${r.error || 'ok'}`);
      if (!r.error) {
        store.ha = { url: t, token };
        save();
        return sendJson(res, 200, { ok: true, version: r.version });
      }
      first = first || r.error;
    }
    fail(res, 400, first);
  },
  'POST /api/spotify/start': (req, res, a) => {
    const id = (a.get('clientId') || '').trim();
    if (!/^[0-9a-fA-F]{32}$/.test(id)) return fail(res, 400, "A Client ID is 32 letters and numbers. Copy it from your Spotify app's settings.");
    sendJson(res, 200, { ok: true, url: spotifyAuthStart(id) });
  },
  'POST /api/spotify/finish': async (req, res, a) => {
    try { sendJson(res, 200, { ok: true, user: await spotifyAuthFinish(a.get('url')) }); }
    catch (e) { fail(res, 400, e.message); }
  },
  'POST /api/spotify/forget': (req, res) => {
    delete store.spotify;
    save();
    accessToken = '';
    sendJson(res, 200, { ok: true });
  },
  'POST /api/password': (req, res, a) => {
    const acc = store.account, next = a.get('next') || '';
    if (next.length < 8 || next.length > 64) return fail(res, 400, 'New password must be 8 to 64 characters.');
    if (!acc || derive(a.get('current') || '', acc.salt) !== acc.hash) return fail(res, 400, 'Current password is wrong.');
    acc.salt = crypto.randomBytes(16).toString('hex');
    acc.hash = derive(next, acc.salt);
    save();
    sendJson(res, 200, { ok: true });
  },
  'POST /api/reset': (req, res) => {
    store = {};
    save();
    sessions.clear();
    accessToken = '';
    sendJson(res, 200, { ok: true });
  },
};
const OPEN = new Set(['GET /api/state', 'POST /api/account', 'POST /api/login', 'POST /api/logout']);

// ============================ Emulator endpoints ============================
// Not behind the website login: only this PC can reach the server, and the emulator is the device.

async function emu(req, res, route, a) {
  try {
    if (route === 'GET /emu/status') return sendJson(res, 200, { ok: true, ha: !!store.ha, spotify: !!store.spotify });
    if (route === 'POST /emu/ha/groups') return sendJson(res, 200, { ok: true, groups: await haGroups() });
    if (route === 'POST /emu/ha/toggle') { await haToggle(a.get('ids') || ''); return sendJson(res, 200, { ok: true }); }
    const m = route.match(/^POST \/emu\/spotify\/(\w+)$/);
    if (m) return sendJson(res, 200, { ok: true, ...(await spotifyJob(m[1], a.get('uri') || '')) });
    fail(res, 404, 'Not found.');
  } catch (e) {
    fail(res, 400, e.message);
  }
}

// ============================ Server ============================

function page(res, html) {
  res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8', 'Cache-Control': 'no-store' });
  res.end(html);
}

http.createServer(async (req, res) => {
  const url = new URL(req.url, `http://${HOST}:${PORT}`);
  const route = `${req.method} ${url.pathname}`;
  let body = '';
  for await (const c of req) body += c;
  const args = new URLSearchParams(body);

  if (url.pathname.startsWith('/api/')) {
    const h = routes[route];
    if (!h) return fail(res, 404, 'Not found.');
    if (!OPEN.has(route) && !loggedIn(req)) return fail(res, 401, 'Please log in.');
    return h(req, res, args);
  }
  if (url.pathname.startsWith('/emu/')) return emu(req, res, route, args);
  if (route === 'GET /settings') return page(res, portalHtml());
  if (route === 'GET /callback') {   // Spotify sent the browser back here: finish signing in
    let text;
    try { text = `Spotify connected as <b>${(await spotifyAuthFinish(req.url)).replace(/[<>&]/g, '')}</b>. You can close this tab.`; }
    catch (e) { text = e.message; }
    return page(res, `<!DOCTYPE html><meta charset="utf-8"><title>Spotify</title><body style="font:16px system-ui;background:#111113;color:#ececef;padding:40px;text-align:center">${text}</body>`);
  }
  // The emulator's pages (only .html: settings.json stays private).
  const file = url.pathname === '/' ? 'index.html' : url.pathname.slice(1);
  if (req.method === 'GET' && /^[\w.-]+\.html$/.test(file) && fs.existsSync(path.join(ROOT, file)))
    return page(res, fs.readFileSync(path.join(ROOT, file), 'utf8'));
  res.writeHead(404);
  res.end('Not found');
}).listen(PORT, HOST, () => {
  console.log(`Emulator:          http://${HOST}:${PORT}/`);
  console.log(`Settings website:  http://${HOST}:${PORT}/settings`);
});
