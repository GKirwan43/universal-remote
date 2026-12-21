// Spotify: the player (ui/pages/spotify_page).
const spotifyPage = (() => {
  const POLL_MS = 5000, POLL_UNNAMED_MS = 2000, BUSY_CHECK_MS = 100, WAIT_CHECK_MS = 1000;
  const NO_WIFI = "No Wi-Fi.";

  let known = false, failed = false;
  let player = emptyPlayer(), playerAt = 0, lastPoll = 0;
  let running = false, runningCmd = SpCmd.Refresh;
  let pending = SpCmd.Refresh;                        // Refresh = no press waiting

  const SLIDE_PX = 18, SLIDE_MS = 160, POP = 307;
  const textAnim = new Anim(), iconAnim = new Anim(), leftArrow = new Anim(), rightArrow = new Anim();
  let skipDir = ANIM_LEFT;                            // the way a new track slides in: follows the last skip
  const trackText = makeMarquee(), artistText = makeMarquee();   // names too long scroll

  const elapsedMs = () => Math.min(player.progressMs + (player.playing ? millis() - playerAt : 0), player.durationMs);
  function setElapsed(ms) { player.progressMs = ms; playerAt = millis(); }
  const commandBusy = () => pending !== SpCmd.Refresh || (running && runningCmd !== SpCmd.Refresh);

  // ---- talking to Spotify
  function queue(cmd) {                               // false (and says so) without Wi-Fi
    if (!wifiConnected()) { modalShow(NO_WIFI); return false; }
    pending = cmd;
    return true;
  }
  function start(cmd) {                               // tried again at the next check if Spotify is still busy
    if (spotifyStart(cmd)) { running = true; runningCmd = cmd; pending = SpCmd.Refresh; }
    animRequestFrameIn(BUSY_CHECK_MS);
  }
  function refreshNow() { lastPoll = millis() - POLL_MS; }

  function collect(ok) {
    running = false;
    lastPoll = millis();
    if (pending !== SpCmd.Refresh) return;            // a press is waiting: keep what it shows
    if (!ok) {
      if (runningCmd !== SpCmd.Refresh) {
        modalShow(spotifyJobError());
        soundTone(220, 150);
        refreshNow();                                 // undo what the press already showed
      }
      else if (!known) { failed = true; modalShow(spotifyJobError(), true); }   // no player to show
      return;
    }
    const p = spotifyPlayer();
    if (player.track.length && p.track !== player.track) textAnim.slideIn(skipDir, SLIDE_PX, SLIDE_MS);
    player = { ...p };
    playerAt = spotifyPlayerAt();
    known = true;
  }

  function poll() {
    if (running) {
      const s = spotifyJobState();
      if (s === "Busy") { animRequestFrameIn(BUSY_CHECK_MS); return; }
      collect(s === "Done");
    }
    if (pending !== SpCmd.Refresh) { start(pending); return; }
    if (failed) return;
    if (!known) {
      const why = !spotifyConfigured() ? "Spotify not set up. Connect it in the web app." : !wifiConnected() ? NO_WIFI : null;
      if (why) { modalShow(why, true); animRequestFrameIn(WAIT_CHECK_MS); return; }   // loads as soon as it can
      modalClear();
    }
    else if (!wifiConnected()) return;

    const since = millis() - lastPoll;
    const every = player.playing && !player.durationMs ? POLL_UNNAMED_MS : POLL_MS;   // DJ talking, adverts: short
    const trackEnded = player.playing && player.durationMs && elapsedMs() >= player.durationMs;
    if (since >= every || (trackEnded && since >= 1000)) start(SpCmd.Refresh);
    else animRequestFrameIn(every - since);
  }

  // ---- drawing
  const TRACK_Y = BODY_Y + 2, ARTIST_Y = TRACK_Y + 9;
  const ICON_W = 12, ICON_X = idiv(SCREEN_W - ICON_W, 2), ICON_Y = TRACK_Y + 21;   // play / pause
  const ARROW_W = 6, ARROW_GAP = 13, ARROW_Y = ICON_Y + 1;
  const TIME_Y = SCREEN_H - FONT_H - 1;
  const IDLE_DY = BODY_CY - 16 - TRACK_Y;             // "Nothing playing" has no time row: its 32 rows are centred
  const BAR_H = FONT_H - 1;                           // as tall as the digits beside it
  const clock = ms => { const s = idiv(ms, 1000); return `${idiv(s, 60)}:${String(s % 60).padStart(2, "0")}`; };

  function drawProgress(ms) {                         // elapsed time, progress bar, length
    const total = clock(player.durationMs), totalW = textWidth(total);
    printText(clock(ms), 0, TIME_Y);
    printText(total, SCREEN_W - totalW, TIME_Y);
    const x = totalW + 5, w = SCREEN_W - 2 * x;       // clear of the times, however long
    display.drawRoundRect(x, TIME_Y, w, BAR_H, 1, 1);
    display.fillRect(x + 2, TIME_Y + 2, idiv((w - 4) * ms, player.durationMs), BAR_H - 4, 1);
  }

  // ---- buttons
  function skip(next) {
    if (!queue(next ? SpCmd.Next : SpCmd.Previous)) return;
    (next ? rightArrow : leftArrow).bump(POP);
    skipDir = next ? ANIM_LEFT : ANIM_RIGHT;
    setElapsed(0);                                    // shown straight away; the new name follows from Spotify
  }
  function playPause() {
    if (!queue(player.playing ? SpCmd.Pause : SpCmd.Resume)) return;
    setElapsed(elapsedMs());
    player.playing = !player.playing;
    iconAnim.bump(POP);
  }

  return {
    name: "Spotify",
    draw() {
      poll();
      if (!player.active && commandBusy()) return loaderDraw();
      if (!known) { if (!modalOpen()) loaderDraw(); return; }
      const d = display;
      if (!player.active) {
        printCentred("Nothing playing", TRACK_Y + IDLE_DY);
        printCentred("OK to resume", ARTIST_Y + IDLE_DY);
        drawIcon(d, ICON_PLAY, ICON_X, ICON_Y + IDLE_DY);
        return;
      }
      marqueeDraw(d, trackText, player.track, 0, TRACK_Y, SCREEN_W, true, textAnim);
      marqueeDraw(d, artistText, player.artist, 0, ARTIST_Y, SCREEN_W, true, textAnim);
      drawIconAnim(d, player.playing ? ICON_PAUSE : ICON_PLAY, ICON_X, ICON_Y, iconAnim);
      drawIconAnim(d, ICON_PREV, ICON_X - ARROW_GAP - ARROW_W, ARROW_Y, leftArrow);
      drawIconAnim(d, ICON_NEXT, ICON_X + ICON_W + ARROW_GAP, ARROW_Y, rightArrow);
      if (!player.durationMs) return;                 // length not known: no clock or bar
      const ms = elapsedMs();
      if (player.playing) animRequestFrameIn(1000 - ms % 1000 + 5);   // tick the clock
      drawProgress(ms);
    },
    onButton(b) {
      if (!player.active) { if (b === BTN.CENTRE && known && !commandBusy()) queue(SpCmd.Resume); }
      else if (b === BTN.LEFT || b === BTN.RIGHT) skip(b === BTN.RIGHT);
      else if (b === BTN.CENTRE) playPause();
    },
    onEnter() {
      known = failed = false;
      running = false;                                // an answer still on its way from last time is ignored
      pending = SpCmd.Refresh;
      player = emptyPlayer();
      refreshNow();
      marqueeReset(trackText);
      marqueeReset(artistText);
    },
  };
})();
