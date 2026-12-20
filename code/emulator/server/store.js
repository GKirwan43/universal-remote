'use strict';
// The remote's flash (store/settings_store): settings.json next to server.js.
const fs = require('fs'), path = require('path');

const FILE = path.join(__dirname, '..', 'settings.json');   // holds tokens: kept out of git

const store = {
  data: fs.existsSync(FILE) ? JSON.parse(fs.readFileSync(FILE, 'utf8')) : {},   // { account, ha, spotify }
  save() { fs.writeFileSync(FILE, JSON.stringify(store.data, null, 2)); },
};
module.exports = store;
