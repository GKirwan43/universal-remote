#pragma once

// The whole settings site: one page, three views (create account / log in / setup or settings).
// The script talks to the JSON endpoints in net/portal.cpp. Lives in flash, served as-is.

static const char PORTAL_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Universal Remote</title>
<style>
:root{--bg:#111113;--card:#1c1c1f;--field:#141416;--line:#2c2c30;--text:#ececef;--muted:#9a9aa2;
--accent:#3b82f6;--err:#f87171;--ok:#4ade80}
*{box-sizing:border-box}
html,body{margin:0}
body{background:var(--bg);color:var(--text);font:15px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
.wrap{max-width:420px;margin:0 auto;padding:24px 16px 40px}
header{position:relative;display:flex;align-items:center;justify-content:center;height:36px;margin-bottom:20px}
#logout{position:absolute;right:0}
.brand{font-weight:600}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:22px;margin-bottom:14px;text-align:center}
/* everything in a card is centred except labels, fields and errors */
label,input,select,.msg{text-align:left}
h1{font-size:20px;margin:0 0 4px}
h2{font-size:16px;margin:0}
.sub{color:var(--muted);margin:0 0 18px;font-size:14px}
label{display:block;font-size:13px;color:var(--muted);margin:14px 0 6px}
input,select{width:100%;height:44px;padding:0 12px;background:var(--field);border:1px solid var(--line);
border-radius:10px;color:var(--text);font:inherit;outline:none}
input:focus,select:focus{border-color:var(--accent)}
select{appearance:none;-webkit-appearance:none;padding-right:36px;cursor:pointer;
background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='8'%3E%3Cpath d='M1 1l5 5 5-5' fill='none' stroke='%239a9aa2' stroke-width='2'/%3E%3C/svg%3E");
background-repeat:no-repeat;background-position:right 14px center}
button{font:inherit;cursor:pointer}
button:disabled{cursor:default}
.btn{display:flex;align-items:center;justify-content:center;width:100%;height:46px;margin-top:20px;border:0;
border-radius:10px;background:var(--accent);color:#fff;font-weight:600}
.btn:disabled{opacity:.55}
.ghost{display:inline-flex;align-items:center;justify-content:center;min-width:76px;height:32px;padding:0 12px;
background:transparent;border:1px solid var(--line);border-radius:8px;color:var(--muted);font-size:13px}
.ghost:hover:not(:disabled){color:var(--text)}
.pw{position:relative}
.pw input{padding-right:64px}
.pw .ghost{position:absolute;right:6px;top:6px;min-width:0;border:0}
.msg{margin-top:12px;font-size:14px}
.msg:empty{display:none}
.msg.err{color:var(--err)}.msg.ok{color:var(--ok)}
.msg.above{margin:16px 0 -6px}   /* errors sit just above the blue button */
.cardhead{position:relative;display:flex;align-items:center;justify-content:center;height:32px}
.cardhead .ghost{position:absolute;right:0}
.spin{width:16px;height:16px;border:2px solid currentColor;border-right-color:transparent;border-radius:50%;
animation:s .7s linear infinite}
@keyframes s{to{transform:rotate(360deg)}}
.loading{display:flex;justify-content:center;padding:56px 0}
.loading .spin{width:28px;height:28px;border-width:3px;color:var(--accent)}
.hidden{display:none!important}
.done a{color:var(--accent)}
.title{text-align:center;margin:4px 0 0}
.section{font-size:12px;color:var(--muted);text-transform:uppercase;letter-spacing:.06em;margin:22px 6px 8px}
.list{background:var(--card);border:1px solid var(--line);border-radius:14px;overflow:hidden;margin-bottom:14px}
.row{display:flex;align-items:center;gap:12px;width:100%;min-height:50px;padding:0 16px;background:none;border:0;
border-top:1px solid var(--line);color:var(--text);text-align:left}
.row:first-child{border-top:0}
.row .grow{flex:1}
.row .val{color:var(--muted);font-size:14px;max-width:55%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.row .chev{color:#5c5c63;font-size:18px}
.back{display:inline-flex;align-items:center;gap:6px;height:34px;padding:0 14px 0 10px;margin:0 0 14px;
background:var(--card);border:1px solid var(--line);border-radius:99px;color:var(--text);font-size:14px}
.back svg{width:8px;height:14px;stroke:var(--accent)}
.back:hover{border-color:#3a3a40}
.hint{color:var(--muted);font-size:13px;text-align:left;margin-top:6px}
.summary{display:flex;justify-content:space-between;gap:10px;text-align:left;margin-top:10px}
.summary .val{color:var(--muted)}
#wifiHead.big{font-size:20px}
.steps{text-align:left;color:var(--muted);font-size:14px;margin:12px 0 0;padding-left:20px}
.steps li{margin:6px 0}
.steps a{color:var(--accent)}
code{background:var(--field);border:1px solid var(--line);border-radius:6px;padding:1px 5px;color:var(--text);
font-size:13px;word-break:break-all;user-select:all}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div class="brand">Universal Remote</div>
    <button id="logout" class="ghost hidden">Log out</button>
  </header>

  <section id="account" class="card hidden">
    <h1>Welcome</h1>
    <p class="sub">Create an account to protect your remote's settings.</p>
    <form id="accountForm">
      <label for="su">Username</label>
      <input id="su" autocomplete="username" maxlength="32" required>
      <label for="sp">Password</label>
      <div class="pw"><input id="sp" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
        <button type="button" class="ghost eye">Show</button></div>
      <label for="sp2">Confirm password</label>
      <input id="sp2" type="password" autocomplete="new-password" required>
      <div id="accountMsg" class="msg above"></div>
      <button class="btn">Create account</button>
    </form>
  </section>

  <section id="login" class="card hidden">
    <h1>Log in</h1>
    <p class="sub">Sign in to change your remote's settings.</p>
    <form id="loginForm">
      <label for="lu">Username</label>
      <input id="lu" autocomplete="username" required>
      <label for="lp">Password</label>
      <div class="pw"><input id="lp" type="password" autocomplete="current-password" required>
        <button type="button" class="ghost eye">Show</button></div>
      <div id="loginMsg" class="msg above"></div>
      <button class="btn">Log in</button>
    </form>
  </section>

  <section id="main" class="hidden">
    <button id="back" class="back hidden" type="button" data-go="home"><svg viewBox="0 0 8 14" fill="none" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 1L1 7l6 6"/></svg>Settings</button>
    <div id="loading" class="card loading hidden"><span class="spin"></span></div>

    <div id="home" class="hidden">
      <h1 class="title">Settings</h1>
      <div class="section">Connections</div>
      <div class="list">
        <button class="row" data-go="wifi"><span class="grow">Wi-Fi</span><span id="wifiVal" class="val"></span><span class="chev">›</span></button>
        <button class="row" data-go="ha"><span class="grow">Home Assistant</span><span id="haVal" class="val"></span><span class="chev">›</span></button>
        <button class="row" data-go="spotify"><span class="grow">Spotify</span><span id="spVal" class="val"></span><span class="chev">›</span></button>
      </div>
      <div class="section">Account</div>
      <div class="list">
        <button class="row" data-go="password"><span class="grow">Change password</span><span class="chev">›</span></button>
      </div>
      <div class="section">Remote</div>
      <div class="list">
        <button class="row" data-go="update"><span class="grow">Update</span><span id="updVal" class="val"></span><span class="chev">›</span></button>
        <button class="row" data-go="restart"><span class="grow">Restart</span><span class="chev">›</span></button>
        <button class="row" data-go="reset"><span class="grow">Factory reset</span><span class="chev">›</span></button>
      </div>
    </div>

    <div id="wifiCard" class="card hidden">
      <h1 id="mainTitle">Setup</h1>
      <p id="mainSub" class="sub">Connect your remote to your home Wi-Fi.</p>
      <div class="cardhead"><h2 id="wifiHead">Wi-Fi</h2><button id="rescan" class="ghost" type="button">Refresh</button></div>
      <form id="wifiForm">
        <label for="net">Network</label>
        <select id="net"></select>
        <div id="otherBox" class="hidden">
          <label for="ssid">Network name</label>
          <input id="ssid" maxlength="32" autocapitalize="off" autocorrect="off" spellcheck="false">
        </div>
        <div id="passBox">
          <label for="wp">Password</label>
          <div class="pw"><input id="wp" type="password" maxlength="63" autocomplete="off">
            <button type="button" class="ghost eye">Show</button></div>
        </div>
        <div id="wifiMsg" class="msg above"></div>
        <button id="connect" class="btn">Connect</button>
      </form>
    </div>

    <div id="haCard" class="card hidden">
      <h1>Home Assistant</h1>
      <form id="haForm">
        <label for="haUrl">Home Assistant address</label>
        <input id="haUrl" type="url" placeholder="http://homeassistant.local:8123" autocapitalize="off" autocorrect="off" spellcheck="false" required>
        <label for="haToken">Long-lived access token</label>
        <div class="pw"><input id="haToken" type="password" autocomplete="off" spellcheck="false">
          <button type="button" class="ghost eye">Show</button></div>
        <div class="hint">Create one in Home Assistant: your profile → Security → Long-lived access tokens.</div>
        <div id="haMsg" class="msg above"></div>
        <button class="btn">Save and test</button>
      </form>
    </div>

    <div id="spCard" class="card hidden">
      <h1>Spotify</h1>
      <div id="spLinked" class="hidden">
        <div class="summary"><span>Account</span><span id="spUser" class="val"></span></div>
        <div id="spLinkedMsg" class="msg above"></div>
        <button id="spForget" class="btn" type="button">Disconnect</button>
      </div>
      <div id="spSetup">
        <ol class="steps">
          <li>Create an app at <a href="https://developer.spotify.com/dashboard" target="_blank" rel="noopener">developer.spotify.com/dashboard</a>
            (your account needs Premium). Tick <b>Web API</b> and add this Redirect URI: <code id="spRedirect"></code></li>
          <li>Paste the app's Client ID below and press Connect. Spotify opens in a new tab.</li>
          <li>Agree there. The tab then says it can't connect: that's expected. Copy that page's address and paste it here.</li>
        </ol>
        <form id="spForm">
          <label for="spClient">Client ID</label>
          <input id="spClient" maxlength="32" autocapitalize="off" autocorrect="off" spellcheck="false" required>
          <div id="spMsg" class="msg above"></div>
          <button class="btn">Connect to Spotify</button>
        </form>
        <form id="spForm2" class="hidden">
          <label for="spUrl">Address of the page Spotify opened</label>
          <input id="spUrl" autocapitalize="off" autocorrect="off" spellcheck="false" placeholder="http://127.0.0.1:8888/callback?code=…" required>
          <div id="spMsg2" class="msg above"></div>
          <button class="btn">Finish</button>
        </form>
      </div>
    </div>

    <div id="pwCard" class="card hidden">
      <h1>Change password</h1>
      <form id="pwForm">
        <label for="pwCur">Current password</label>
        <div class="pw"><input id="pwCur" type="password" autocomplete="current-password" required>
          <button type="button" class="ghost eye">Show</button></div>
        <label for="pwNew">New password</label>
        <div class="pw"><input id="pwNew" type="password" autocomplete="new-password" minlength="8" maxlength="64" required>
          <button type="button" class="ghost eye">Show</button></div>
        <label for="pwNew2">Confirm new password</label>
        <input id="pwNew2" type="password" autocomplete="new-password" required>
        <div id="pwMsg" class="msg above"></div>
        <button class="btn">Change password</button>
      </form>
    </div>

    <div id="updateCard" class="card hidden">
      <h1>Update</h1>
      <div class="summary"><span>Installed version</span><span id="updInstalled" class="val"></span></div>
      <div class="summary"><span>Latest version</span><span id="updLatest" class="val"></span></div>
      <div id="updMsg" class="msg above" style="text-align:center"></div>
      <button id="updBtn" class="btn">Check again</button>
      <div class="hint" style="text-align:center">Updates come from GitHub. Your settings are kept.</div>
    </div>

    <div id="restartCard" class="card hidden">
      <h1>Restart</h1>
      <p class="sub" style="margin:6px 0 0">Restarts the remote. Your settings are kept.</p>
      <div id="restartMsg" class="msg above"></div>
      <button id="restartBtn" class="btn">Restart remote</button>
    </div>

    <div id="resetCard" class="card hidden">
      <h1>Factory reset</h1>
      <p class="sub" style="margin:6px 0 0">Erases Wi-Fi, Home Assistant, Spotify and your account. The remote restarts
        and goes back to the <b>Universal Remote</b> setup network, as if new.</p>
      <div id="resetMsg" class="msg above"></div>
      <button id="resetBtn" class="btn">Reset remote</button>
    </div>

    <div id="doneCard" class="card done hidden">
      <h1>Setup complete</h1>
      <p id="doneText" class="sub" style="margin:0"></p>
    </div>
  </section>
</div>

<script>
const $ = id => document.getElementById(id);
const sleep = ms => new Promise(r => setTimeout(r, ms));
let nets = [];
let setupDone = false;

async function api(path, data) {
  const opt = data ? {method: 'POST', body: new URLSearchParams(data)} : {};
  const r = await fetch(path, opt);
  let j = {};
  try { j = await r.json(); } catch (e) {}
  if (r.status === 401 && path !== '/api/login') show('login');
  return Object.assign({ok: r.ok}, j);
}

function show(view) {
  for (const v of ['account', 'login', 'main']) $(v).classList.toggle('hidden', v !== view);
  $('logout').classList.toggle('hidden', view !== 'main' || !setupDone);   // not during setup
}

function msg(id, text, kind) {
  $(id).className = 'msg above ' + (kind || '');
  $(id).textContent = text || '';
}

// While fn runs, the button shows a spinner instead of its label.
async function busy(btn, fn) {
  const label = btn.textContent;
  btn.disabled = true;
  btn.innerHTML = '<span class="spin"></span>';
  try { return await fn(); }
  finally { btn.textContent = label; btn.disabled = false; }
}
const submitBtn = e => e.submitter || e.target.querySelector('.btn');

document.querySelectorAll('.eye').forEach(b => b.onclick = () => {
  const i = b.previousElementSibling, hide = i.type === 'password';
  i.type = hide ? 'text' : 'password';
  b.textContent = hide ? 'Hide' : 'Show';
});

async function boot() {
  const s = await api('/api/state');
  if (s.finished) { setupDone = true; show('main'); return showDone(s.finished); }
  if (!s.hasAccount) return show('account');
  if (!s.loggedIn) return show('login');
  setupDone = s.setupDone;
  show('main');
  setMode();
  render(s);
  if (setupDone) return page('home');
  msg('wifiMsg', s.tryError, 'err');   // a failed attempt from before the page was reopened
  await openWifi();
}

// ---- Pages inside the main view: the settings list, one card per setting, setup's Wi-Fi card ----

const CARDS = ['loading', 'home', 'wifiCard', 'haCard', 'spCard', 'pwCard', 'updateCard', 'restartCard', 'resetCard', 'doneCard'];
const PAGES = {ha: 'haCard', spotify: 'spCard', password: 'pwCard', update: 'updateCard', restart: 'restartCard', reset: 'resetCard'};

function page(id) {
  CARDS.forEach(c => $(c).classList.toggle('hidden', c !== id));
  $('back').classList.toggle('hidden', !setupDone || id === 'home' || id === 'doneCard');
  document.querySelectorAll('.msg').forEach(m => { m.textContent = ''; });
  scrollTo(0, 0);
}

// Spinner until the network list arrives, then the Wi-Fi card.
async function openWifi() {
  page('loading');
  await loadNets();
  page('wifiCard');
}

async function go(name) {
  if (name === 'wifi') return openWifi();
  if (name === 'update') return openUpdate();
  if (name !== 'home') return page(PAGES[name]);
  page('home');
  render(await api('/api/state'));   // pick up anything changed on the other pages
}
document.addEventListener('click', e => { const b = e.target.closest('[data-go]'); if (b) go(b.dataset.go); });

function render(s) {
  if (!s.loggedIn) return;
  $('wifiVal').textContent = s.wifi.saved;
  $('haVal').textContent = s.ha.set ? s.ha.url.replace(/^https?:\/\//, '') : 'Not set up';
  $('haUrl').value = s.ha.url;
  $('haToken').placeholder = s.ha.set ? 'Saved. Leave empty to keep it.' : '';
  renderSpotify(s.spotify);
  $('spRedirect').textContent = s.spotify.redirect;
  $('updVal').textContent = s.update.state === 'available' ? s.update.latest + ' available' : s.update.installed;
}

$('accountForm').onsubmit = e => {
  e.preventDefault();
  if ($('sp').value !== $('sp2').value) return msg('accountMsg', 'Passwords don\'t match.', 'err');
  busy(submitBtn(e), async () => {
    const r = await api('/api/account', {user: $('su').value, pass: $('sp').value});
    if (!r.ok) return msg('accountMsg', r.error || 'Something went wrong.', 'err');
    msg('accountMsg', '');
    await boot();
  });
};

$('loginForm').onsubmit = e => {
  e.preventDefault();
  busy(submitBtn(e), async () => {
    const r = await api('/api/login', {user: $('lu').value, pass: $('lp').value});
    if (!r.ok) return msg('loginMsg', r.error || 'Something went wrong.', 'err');
    $('lp').value = '';
    msg('loginMsg', '');
    await boot();
  });
};

$('logout').onclick = () => busy($('logout'), async () => { await api('/api/logout', {}); show('login'); });

// During setup the Wi-Fi card carries the "Setup" title; afterwards it is the Wi-Fi settings page.
function setMode() {
  $('mainTitle').classList.toggle('hidden', setupDone);
  $('mainSub').classList.toggle('hidden', setupDone);
  $('wifiHead').classList.toggle('big', setupDone);
}

function fillNets() {
  const sel = $('net'), keep = sel.value;
  sel.innerHTML = '';
  const add = (text, value) => { const o = document.createElement('option'); o.text = text; o.value = value; sel.add(o); };
  if (!nets.length) add('No networks found', '');
  nets.forEach((n, i) => add(n.ssid, i));
  add('Other network…', 'other');
  if ([...sel.options].some(o => o.value === keep)) sel.value = keep;
  netChanged();
}

function netChanged() {
  const v = $('net').value, n = nets[v];
  $('otherBox').classList.toggle('hidden', v !== 'other');
  $('passBox').classList.toggle('hidden', !!n && !n.secure);   // open network: nothing to type
}
$('net').onchange = () => { netChanged(); msg('wifiMsg', ''); };
$('wp').oninput = $('ssid').oninput = () => msg('wifiMsg', '');   // error goes once they change something

async function loadNets() {
  let r = await api('/api/scan?start=1');
  for (let i = 0; r.ok && r.scanning && i < 20; i++) { await sleep(700); r = await api('/api/scan'); }
  if (r.ok) { nets = r.networks || []; fillNets(); }
}
$('rescan').onclick = () => busy($('rescan'), loadNets);

$('wifiForm').onsubmit = e => {
  e.preventDefault();
  const v = $('net').value, n = nets[v];
  const ssid = v === 'other' ? $('ssid').value.trim() : (n ? n.ssid : '');
  const pass = (n && !n.secure) ? '' : $('wp').value;
  if (!ssid) return msg('wifiMsg', 'Pick a network.', 'err');
  msg('wifiMsg', '');
  busy($('connect'), async () => {
    const r = await api('/api/wifi', {ssid, pass});
    if (!r.ok) return msg('wifiMsg', r.error || 'Something went wrong.', 'err');
    // The device may briefly drop this connection while it switches channels, so keep asking.
    for (let i = 0; i < 60; i++) {
      await sleep(1000);
      let s;
      try { s = await api('/api/wifi'); } catch (err) { continue; }
      if (s.state === 'ok') {
        $('wp').value = '';
        if (!setupDone) return showDone(s.wifi);   // the device finished setup when it connected
        return msg('wifiMsg', 'Connected.', 'ok');
      }
      if (s.state === 'failed') return msg('wifiMsg', s.error || 'Couldn\'t connect.', 'err');
    }
    msg('wifiMsg', 'Lost contact with the remote. Check its screen.', 'err');
  });
};

function showDone(w) {
  setupDone = true;
  const url = 'http://' + w.ip;
  page('doneCard');
  $('logout').classList.add('hidden');
  $('doneText').innerHTML = 'Your remote is connected to <b></b>. You can close this page and ' +
    'reconnect your phone to your home Wi-Fi. Change settings any time at <a></a>.';
  $('doneText').querySelector('b').textContent = w.saved;
  const a = $('doneText').querySelector('a');
  a.href = url;
  a.textContent = url;
}

$('haForm').onsubmit = e => {
  e.preventDefault();
  busy(submitBtn(e), async () => {
    const r = await api('/api/ha', {url: $('haUrl').value.trim(), token: $('haToken').value.trim()});
    if (!r.ok) return msg('haMsg', r.error || 'Something went wrong.', 'err');
    $('haToken').value = '';
    $('haToken').placeholder = 'Saved. Leave empty to keep it.';
    msg('haMsg', 'Connected' + (r.version ? ' to Home Assistant ' + r.version : '') + '.', 'ok');
  });
};
$('haUrl').oninput = $('haToken').oninput = () => msg('haMsg', '');

function renderSpotify(sp) {
  $('spVal').textContent = sp.set ? sp.user : 'Not set up';
  $('spUser').textContent = sp.user;
  $('spLinked').classList.toggle('hidden', !sp.set);
  $('spSetup').classList.toggle('hidden', sp.set);
}

$('spForm').onsubmit = e => {
  e.preventDefault();
  const tab = window.open('', '_blank');   // now, while it still counts as a click (else it's blocked)
  busy(submitBtn(e), async () => {
    const r = await api('/api/spotify/start', {clientId: $('spClient').value.trim()});
    if (!r.ok) { if (tab) tab.close(); return msg('spMsg', r.error || 'Something went wrong.', 'err'); }
    if (!tab) return msg('spMsg', 'Your browser blocked the new tab. Allow pop-ups for this page and try again.', 'err');
    tab.opener = null;
    tab.location = r.url;
    $('spForm2').classList.remove('hidden');
    msg('spMsg', 'Spotify opened in a new tab. Sign in, then paste the address below.', 'ok');
  });
};
$('spClient').oninput = () => msg('spMsg', '');

$('spForm2').onsubmit = e => {
  e.preventDefault();
  busy(submitBtn(e), async () => {
    const r = await api('/api/spotify/finish', {url: $('spUrl').value.trim()});
    if (!r.ok) return msg('spMsg2', r.error || 'Something went wrong.', 'err');
    $('spUrl').value = '';
    $('spForm2').classList.add('hidden');
    msg('spMsg', '');
    renderSpotify({set: true, user: r.user});
    msg('spLinkedMsg', 'Connected.', 'ok');
  });
};
$('spUrl').oninput = () => msg('spMsg2', '');

$('spForget').onclick = () => {
  if (!confirm('Disconnect Spotify from the remote?')) return;
  busy($('spForget'), async () => {
    const r = await api('/api/spotify/forget', {});
    if (!r.ok) return msg('spLinkedMsg', r.error || 'Something went wrong.', 'err');
    renderSpotify({set: false, user: ''});
  });
};

$('pwForm').onsubmit = e => {
  e.preventDefault();
  if ($('pwNew').value !== $('pwNew2').value) return msg('pwMsg', 'New passwords don\'t match.', 'err');
  busy(submitBtn(e), async () => {
    const r = await api('/api/password', {current: $('pwCur').value, next: $('pwNew').value});
    if (!r.ok) return msg('pwMsg', r.error || 'Something went wrong.', 'err');
    $('pwForm').reset();
    msg('pwMsg', 'Password changed.', 'ok');
  });
};

// ---- Updates: the remote does the work, this shows how far it is ----

let updPolling = false;

function renderUpdate(u) {
  const waiting = ['checking', 'installing', 'installed'].includes(u.state);
  $('updInstalled').textContent = u.installed;
  $('updLatest').textContent = u.latest || (u.state === 'checking' ? '...' : 'Unknown');
  const [text, kind] = {
    checking: ['Checking...'], upToDate: ['The remote is up to date.', 'ok'], available: ['A new version is available.'],
    installing: ['Installing: ' + u.progress + '%. Keep the remote plugged in.'],
    installed: ['Installed. The remote is restarting.', 'ok'], failed: [u.error, 'err'],
  }[u.state] || [''];
  msg('updMsg', text, kind);
  $('updBtn').disabled = waiting;
  $('updBtn').textContent = u.state === 'available' || u.state === 'installing' ? 'Install update' : 'Check again';
  $('updBtn').dataset.job = u.state === 'available' ? 'install' : 'check';
  return waiting;
}

// Starts a job, then follows it until it ends or the page is left.
async function runUpdate(job) {
  if (updPolling) return;
  updPolling = true;
  try {
    let u = await api('/api/update/' + job, {}), restarting = false;
    while (u.ok && renderUpdate(u) && !$('updateCard').classList.contains('hidden')) {
      restarting = u.state === 'installed';
      await sleep(restarting ? 6000 : 1000);
      try { u = await api('/api/update'); }
      catch (e) {                            // gone for a moment: normal while it restarts
        if (!restarting && u.state !== 'installing') throw e;
      }
      if (u.ok === false) return;            // restarted: the login page is showing
    }
  } catch (e) {
    msg('updMsg', 'The remote isn\'t answering.', 'err');
    $('updBtn').disabled = false;
  } finally { updPolling = false; }
}

function openUpdate() {
  page('updateCard');
  return runUpdate('check');
}
$('updBtn').onclick = () => {
  const job = $('updBtn').dataset.job;
  if (job === 'install' && !confirm('Plug the remote in first. Install the update now?')) return;
  runUpdate(job);
};

$('restartBtn').onclick = () => busy($('restartBtn'), async () => {
  const r = await api('/api/restart', {});
  if (!r.ok) return msg('restartMsg', r.error || 'Something went wrong.', 'err');
  msg('restartMsg', 'The remote is restarting. Log in again in a few seconds.', 'ok');
});

$('resetBtn').onclick = () => {
  if (!confirm('Erase all settings and reset the remote?')) return;
  busy($('resetBtn'), async () => {
    const r = await api('/api/reset', {});
    if (!r.ok) return msg('resetMsg', r.error || 'Something went wrong.', 'err');
    msg('resetMsg', 'Done. The remote is restarting: join the Universal Remote network to set it up again.', 'ok');
  }).then(() => { $('resetBtn').disabled = true; });
};

boot();
</script>
</body>
</html>
)HTML";
