// Stands in for drivers/restart. main.js starts the "device" again when it is time.
const RESTART_MS = 2000;
let restartAt = 0;                                // 0 = not asked for
const restartDevice = () => { restartAt = millis() + RESTART_MS; };
const restartPending = () => restartAt !== 0;
const restartDue = () => restartPending() && millis() >= restartAt;
