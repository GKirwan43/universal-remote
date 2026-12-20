// Spotify client (net/spotify). Live: server.js talks to Spotify. Offline: a fake account.
const SpCmd = { Refresh: "refresh", Resume: "resume", Pause: "pause", Next: "next", Previous: "previous" };
const emptyPlayer = () => ({ active: false, playing: false, track: "", artist: "", progressMs: 0, durationMs: 0 });
const spClient = { state: "Idle", error: "", player: emptyPlayer(), playerAt: 0 };

// Offline: a few songs and a player that runs on the clock. Answers take a moment, like Spotify.
const SP_FAKE_MS = 400;
const fakeSp = {
  queue: [["Midnight City", "M83", 243], ["Holocene", "Bon Iver", 336], ["Dreams", "Fleetwood Mac", 257],
          ["Motion Sickness", "Phoebe Bridgers", 230], ["Intro", "The xx", 128]],
  idx: 0, playing: true, posMs: 82000, since: 0,

  elapsed() { return this.posMs + (this.playing ? millis() - this.since : 0); },
  seek(ms) { this.posMs = ms; this.since = millis(); },
  skip(dir) { this.idx = (this.idx + dir + this.queue.length) % this.queue.length; this.seek(0); },
  setPlaying(on) { this.seek(this.elapsed()); this.playing = on; },

  run(cmd) {
    if (!sim.spotifyConfigured) throw new Error("Spotify not set up. Connect it in the web app.");
    if (sim.spotifyDown) throw new Error("Couldn't reach Spotify.");
    if (sim.spotifyIdle) {                            // nothing loaded until something starts
      this.playing = false;
      if (cmd === SpCmd.Resume) {
        if (sim.spotifyNoResume) throw new Error("Nothing to resume. Start a song in Spotify first.");
        sim.spotifyIdle = false;
        syncControls();
      }
    }
    if (cmd === SpCmd.Resume) this.setPlaying(true);
    else if (cmd === SpCmd.Pause) this.setPlaying(false);
    else if (cmd === SpCmd.Next) this.skip(+1);
    else if (cmd === SpCmd.Previous) this.skip(-1);

    if (this.elapsed() >= this.queue[this.idx][2] * 1000) this.skip(+1);
    const { playing } = this, [track, artist, seconds] = this.queue[this.idx];
    if (sim.spotifyIdle || (sim.spotifyDj && !playing)) return emptyPlayer();
    if (sim.spotifyDj) return { ...emptyPlayer(), active: true, playing, track: "Spotify DJ" };
    return { active: true, playing, track, artist, progressMs: this.elapsed(), durationMs: seconds * 1000 };
  },
};

async function spotifyRequest(cmd) {
  if (live) return (await postJson(`/emu/spotify/${cmd}`)).player;
  await new Promise(resolve => setTimeout(resolve, SP_FAKE_MS));
  return fakeSp.run(cmd);
}

const spotifyConfigured = () => live ? liveStatus.spotify : sim.spotifyConfigured;
function spotifyStart(cmd) {
  if (spClient.state === "Busy") return false;
  spClient.state = "Busy";
  spotifyRequest(cmd).then(player => {
    spClient.player = player;
    spClient.playerAt = millis();
    spClient.state = "Done";
  }, e => { spClient.error = e.message; spClient.state = "Failed"; });
  return true;
}
const spotifyJobState = () => spClient.state;
const spotifyPlayer = () => spClient.player;
const spotifyPlayerAt = () => spClient.playerAt;
const spotifyJobError = () => spClient.error;
