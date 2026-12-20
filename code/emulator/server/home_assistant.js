'use strict';
// Talking to Home Assistant (net/ha_client).
const { request, parseJson } = require('./http'), store = require('./store');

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
  if (!store.data.ha) throw new Error('Home Assistant not set up. Set it up in the web app.');
  return store.data.ha;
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

module.exports = { haTest, haGroups, haToggle };
