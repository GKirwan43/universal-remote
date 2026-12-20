'use strict';
// Requests to Spotify's Web API (net/spotify/spotify_api).
const { request, parseJson } = require('./http'), store = require('./store');

const ACCOUNTS = 'https://accounts.spotify.com', API = 'https://api.spotify.com/v1';
const NOT_SET_UP = 'Spotify not set up. Connect it in the web app.';
const SIGNED_OUT = 'Spotify sign-in expired. Connect it again in the web app.';
const REFUSED = 'Spotify refused that.', NOT_FOUND = "Spotify couldn't find that.";
const ok = s => s >= 200 && s < 300;
const form = fields => ({ headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: new URLSearchParams(fields).toString() });

function spErrorFor(code, raw) {
  if (code < 0) return "Couldn't reach Spotify.";
  if (code === 401) return SIGNED_OUT;
  if (code === 403) return raw.includes('PREMIUM_REQUIRED') ? 'Spotify Premium is needed to control playback.' : REFUSED;
  if (code === 404) return raw.includes('NO_ACTIVE_DEVICE') ? 'No Spotify device. Open Spotify on a phone or speaker.' : NOT_FOUND;
  if (code === 429) return 'Spotify is busy. Try again in a minute.';
  return `Spotify replied with error ${code}.`;
}

let accessToken = '', tokenUntil = 0;
const dropToken = () => { accessToken = ''; };   // the account changed

async function refreshAccess() {
  const sp = store.data.spotify;
  if (!sp) throw new Error(NOT_SET_UP);
  const r = await request('POST', ACCOUNTS + '/api/token', form({ grant_type: 'refresh_token', refresh_token: sp.refresh, client_id: sp.clientId }));
  if (r.status !== 200) throw new Error(r.status === 400 ? SIGNED_OUT : spErrorFor(r.status, r.text));
  const j = parseJson(r.text) || {};
  accessToken = j.access_token || '';
  tokenUntil = Date.now() + ((j.expires_in || 3600) - 60) * 1000;
  if (j.refresh_token && j.refresh_token !== sp.refresh) { sp.refresh = j.refresh_token; store.save(); }
}

// A Web API call as the user. Refreshes the access token when needed and retries once on 401.
async function api(method, p) {
  if (!accessToken || Date.now() >= tokenUntil) await refreshAccess();
  const send = () => request(method, API + p, { headers: { Authorization: 'Bearer ' + accessToken } });
  let r = await send();
  if (r.status === 401) { await refreshAccess(); r = await send(); }
  if (!ok(r.status)) console.log(`Spotify ${method} ${p}: ${r.status} ${r.text}`);
  return r;
}
async function must(method, p) {
  const r = await api(method, p);
  if (!ok(r.status)) throw new Error(spErrorFor(r.status, r.text));
  return r;
}

module.exports = { ACCOUNTS, API, REFUSED, NOT_FOUND, ok, form, spErrorFor, dropToken, api, must };
