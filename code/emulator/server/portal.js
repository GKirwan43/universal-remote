'use strict';
// What the settings website asks for (net/portal): /api/...
const fs = require('fs'), path = require('path'), crypto = require('crypto');
const store = require('./store'), { haTest } = require('./home_assistant');
const { REDIRECT_URI, spotifyAuthStart, spotifyAuthFinish, spotifyForget } = require('./spotify_auth');

const FW = path.join(__dirname, '..', '..', 'firmware', 'src');
const VERSION = (fs.readFileSync(path.join(FW, 'config', 'version.h'), 'utf8').match(/FW_VERSION = "([^"]*)"/) || [])[1] || '?';
// The website itself: the firmware's own page.
const portalHtml = () => fs.readFileSync(path.join(FW, 'net', 'portal_html.h'), 'utf8').split('R"HTML(')[1].split(')HTML"')[0];

const sessions = new Set();
const sid = req => ((req.headers.cookie || '').match(/sid=([0-9a-f]{32})/) || [])[1] || '';
const loggedIn = req => sessions.has(sid(req));
const newSession = res => { const t = crypto.randomBytes(16).toString('hex'); sessions.add(t); res.setHeader('Set-Cookie', `sid=${t}; Path=/; HttpOnly; SameSite=Strict`); };
const derive = (pass, salt) => crypto.pbkdf2Sync(pass, Buffer.from(salt, 'hex'), 10000, 32, 'sha256').toString('hex');
// The PC has nothing to update: always up to date.
const UPDATE = { installed: VERSION, latest: VERSION, state: 'upToDate', progress: 0, error: '' };
const WIFI = { saved: 'PC network (emulator)', ip: '127.0.0.1' };

function sendJson(res, code, obj) {
  res.writeHead(code, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' });
  res.end(JSON.stringify(obj));
}
const fail = (res, code, error) => sendJson(res, code, { error });

const routes = {
  'GET /api/state': (req, res) => {
    const s = { hasAccount: !!store.data.account, loggedIn: loggedIn(req), setupDone: true };
    if (s.loggedIn)
      Object.assign(s, { wifi: WIFI, tryError: '',
        ha: { set: !!store.data.ha, url: store.data.ha ? store.data.ha.url : '' },
        spotify: { set: !!store.data.spotify, user: store.data.spotify ? store.data.spotify.user : '', redirect: REDIRECT_URI },
        update: UPDATE });
    sendJson(res, 200, s);
  },
  'POST /api/account': (req, res, a) => {
    if (store.data.account) return fail(res, 409, 'An account already exists. Log in instead.');
    const user = (a.get('user') || '').trim(), pass = a.get('pass') || '';
    if (!user || user.length > 32) return fail(res, 400, 'Username must be 1 to 32 characters.');
    if (pass.length < 8 || pass.length > 64) return fail(res, 400, 'Password must be 8 to 64 characters.');
    const salt = crypto.randomBytes(16).toString('hex');
    store.data.account = { user, salt, hash: derive(pass, salt) };
    store.save();
    newSession(res);
    sendJson(res, 200, { ok: true });
  },
  'POST /api/login': (req, res, a) => {
    const acc = store.data.account;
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
    if (!token) token = store.data.ha ? store.data.ha.token : '';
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
        store.data.ha = { url: t, token };
        store.save();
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
    spotifyForget();
    sendJson(res, 200, { ok: true });
  },
  'POST /api/password': (req, res, a) => {
    const acc = store.data.account, next = a.get('next') || '';
    if (next.length < 8 || next.length > 64) return fail(res, 400, 'New password must be 8 to 64 characters.');
    if (!acc || derive(a.get('current') || '', acc.salt) !== acc.hash) return fail(res, 400, 'Current password is wrong.');
    acc.salt = crypto.randomBytes(16).toString('hex');
    acc.hash = derive(next, acc.salt);
    store.save();
    sendJson(res, 200, { ok: true });
  },
  'GET /api/update': (req, res) => sendJson(res, 200, UPDATE),
  'POST /api/update/check': (req, res) => sendJson(res, 200, UPDATE),
  'POST /api/update/install': (req, res) => sendJson(res, 200, UPDATE),
  'POST /api/restart': (req, res) => sendJson(res, 200, { ok: true }),   // nothing to restart
  'POST /api/reset': (req, res) => {
    store.data = {};
    spotifyForget();   // saves
    sessions.clear();
    sendJson(res, 200, { ok: true });
  },
};
const OPEN = new Set(['GET /api/state', 'POST /api/account', 'POST /api/login', 'POST /api/logout']);

function portalApi(req, res, route, args) {
  if (!routes[route]) return fail(res, 404, 'Not found.');
  if (!OPEN.has(route) && !loggedIn(req)) return fail(res, 401, 'Please log in.');
  return routes[route](req, res, args);
}

module.exports = { portalHtml, portalApi, sendJson, fail };
