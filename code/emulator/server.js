'use strict';
// Local stand-in for the remote's network side, so the emulator can drive the real Home
// Assistant and Spotify. No packages needed:
//
//   node server.js          then open http://127.0.0.1:8888
//
//   /            the emulator (index.html, style.css, js/), in live mode
//   /settings    the remote's settings website: the firmware's own page, read from portal_html.h
//   /api/...     what net/portal.cpp answers; settings are kept in settings.json next to this file
//   /emu/...     what the emulator calls instead of net/ha_client and net/spotify
//   /callback    where Spotify sends the browser after signing in (same Redirect URI as the firmware)
//
// Wi-Fi isn't real: the PC's own connection is used. Only this PC can reach the server. The parts are in
// server/, named after the firmware files they stand in for.

const http = require('http'), fs = require('fs'), path = require('path');
const store = require('./server/store');
const { haGroups, haToggle } = require('./server/home_assistant');
const { spotifyJob } = require('./server/spotify_player');
const { spotifyAuthFinish } = require('./server/spotify_auth');
const { portalHtml, portalApi, sendJson, fail } = require('./server/portal');

const HOST = '127.0.0.1', PORT = 8888;
const TYPES = { html: 'text/html', css: 'text/css', js: 'text/javascript' };

function send(res, type, body) {
  res.writeHead(200, { 'Content-Type': `${type}; charset=utf-8`, 'Cache-Control': 'no-store' });
  res.end(body);
}

// What the emulator calls. Not behind the website login: only this PC can reach the server, and the
// emulator is the device.
async function emu(req, res, route, a) {
  try {
    if (route === 'GET /emu/status') return sendJson(res, 200, { ok: true, ha: !!store.data.ha, spotify: !!store.data.spotify });
    if (route === 'POST /emu/ha/groups') return sendJson(res, 200, { ok: true, groups: await haGroups() });
    if (route === 'POST /emu/ha/toggle') { await haToggle(a.get('ids') || ''); return sendJson(res, 200, { ok: true }); }
    const m = route.match(/^POST \/emu\/spotify\/(\w+)$/);
    if (m) return sendJson(res, 200, { ok: true, player: await spotifyJob(m[1]) });
    fail(res, 404, 'Not found.');
  } catch (e) {
    fail(res, 400, e.message);
  }
}

http.createServer(async (req, res) => {
  const url = new URL(req.url, `http://${HOST}:${PORT}`);
  const route = `${req.method} ${url.pathname}`;
  let body = '';
  for await (const c of req) body += c;
  const args = new URLSearchParams(body);

  if (url.pathname.startsWith('/api/')) return portalApi(req, res, route, args);
  if (url.pathname.startsWith('/emu/')) return emu(req, res, route, args);
  if (route === 'GET /settings') return send(res, TYPES.html, portalHtml());
  if (route === 'GET /callback') {   // Spotify sent the browser back here: finish signing in
    let text;
    try { text = `Spotify connected as <b>${(await spotifyAuthFinish(req.url)).replace(/[<>&]/g, '')}</b>. You can close this tab.`; }
    catch (e) { text = e.message; }
    return send(res, TYPES.html, `<!DOCTYPE html><meta charset="utf-8"><title>Spotify</title><body style="font:16px system-ui;background:#111113;color:#ececef;padding:40px;text-align:center">${text}</body>`);
  }
  // The emulator itself. Only these types, and no dots in folders: settings.json and other files stay private.
  const file = url.pathname === '/' ? '/index.html' : url.pathname;
  const type = (file.match(/^(?:\/\w+)+\.(html|css|js)$/) || [])[1];
  if (req.method === 'GET' && type && fs.existsSync(path.join(__dirname, file)))
    return send(res, TYPES[type], fs.readFileSync(path.join(__dirname, file)));
  res.writeHead(404);
  res.end('Not found');
}).listen(PORT, HOST, () => {
  console.log(`Emulator:          http://${HOST}:${PORT}/`);
  console.log(`Settings website:  http://${HOST}:${PORT}/settings`);
});
