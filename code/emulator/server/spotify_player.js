'use strict';
// What Spotify is playing, and its buttons (net/spotify/spotify_player).
const { parseJson } = require('./http'), toAscii = require('./ascii');
const { REFUSED, NOT_FOUND, ok, spErrorFor, api, must } = require('./spotify_api');

const SETTLE_MS = 500, WAKE_TRIES = 4;
const NOTHING = 'Nothing to resume. Start a song in Spotify first.';
const sleep = ms => new Promise(r => setTimeout(r, ms));

// The playlist Spotify's DJ plays from; the same for everyone.
const DJ_CONTEXT = 'spotify:playlist:37i9dQZF1EYkqdzj48dyYq';

// What to show when Spotify is playing something it doesn't name.
function unnamedTrack(j) {
  if (j.currently_playing_type === 'ad') return 'Advert';
  return j.context?.uri === DJ_CONTEXT ? 'Spotify DJ' : 'Playing';
}

async function readPlayer() {
  const r = await must('GET', '/me/player?additional_types=episode');
  const j = parseJson(r.text) || {}, item = j.item || {}, playing = !!j.is_playing;   // 204, no body: nothing loaded
  const active = !!j.item || playing;   // no item, but playing: the DJ is talking, or an ad
  return { active, playing, track: toAscii(item.name) || (active ? unnamedTrack(j) : ''),
           artist: toAscii(item.artists?.[0]?.name || item.show?.name),
           progressMs: j.progress_ms || 0, durationMs: item.duration_ms || 0 };
}

// Carry on with the last music. With no active device, use the first one Spotify lists.
async function resume() {
  const r = await api('PUT', '/me/player/play');
  if (ok(r.status)) return;
  if (r.status !== 404) throw new Error(spErrorFor(r.status, r.text));
  const d = await api('GET', '/me/player/devices');
  const id = d.status === 200 && ((parseJson(d.text) || {}).devices || [])[0]?.id;
  if (!id) throw new Error(spErrorFor(r.status, r.text));
  await must('PUT', '/me/player/play?device_id=' + encodeURIComponent(id));
}

const COMMANDS = {
  refresh: () => {},
  resume,
  pause: () => must('PUT', '/me/player/pause'),
  next: () => must('POST', '/me/player/next'),
  previous: () => must('POST', '/me/player/previous'),
};

// Runs a command, then reads the player.
async function spotifyJob(cmd) {
  if (!Object.hasOwn(COMMANDS, cmd)) throw new Error('Unknown command.');
  const resuming = cmd === 'resume';
  try { await COMMANDS[cmd](); }
  catch (e) {   // "nothing to resume" has no error of its own: the player tells
    if (!resuming || (e.message !== REFUSED && e.message !== NOT_FOUND)) throw e;
    const player = await readPlayer();
    if (player.playing) return player;
    throw player.active ? e : new Error(NOTHING);
  }
  let player;
  for (let i = 0; i < (resuming ? WAKE_TRIES : 1) && !player?.active; i++) {
    if (cmd !== 'refresh') await sleep(SETTLE_MS);   // Spotify takes a moment to show the change
    player = await readPlayer();
  }
  if (resuming && !player.active) throw new Error(NOTHING);
  return player;
}

module.exports = { spotifyJob };
