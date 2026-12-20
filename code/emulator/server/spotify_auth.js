'use strict';
// Signing in to Spotify, with PKCE (net/spotify/spotify_auth).
const crypto = require('crypto');
const { request, parseJson } = require('./http'), store = require('./store'), toAscii = require('./ascii');
const { ACCOUNTS, API, spErrorFor, form, dropToken } = require('./spotify_api');

const REDIRECT_URI = 'http://127.0.0.1:8888/callback';   // same as the firmware, and where server.js listens
const SCOPES = 'user-read-playback-state user-modify-playback-state';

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

  const t = await request('POST', ACCOUNTS + '/api/token', form({
    grant_type: 'authorization_code', code, redirect_uri: REDIRECT_URI, client_id: auth.clientId, code_verifier: auth.verifier }));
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
  store.data.spotify = { clientId: auth.clientId, refresh: tok.refresh_token, user };
  store.save();
  dropToken();
  auth = null;
  console.log(`Spotify account "${user}" connected`);
  return user;
}

function spotifyForget() {
  delete store.data.spotify;
  store.save();
  dropToken();
}

module.exports = { REDIRECT_URI, spotifyAuthStart, spotifyAuthFinish, spotifyForget };
