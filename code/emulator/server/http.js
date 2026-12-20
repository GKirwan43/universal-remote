'use strict';
const http = require('http'), https = require('https');

const parseJson = t => { try { return JSON.parse(t); } catch (e) { return null; } };

// One HTTP(S) request. Redirects aren't followed (HTTPClient doesn't either). status < 0 = no reply.
function request(method, url, { headers = {}, body = '', insecure = false, timeout = 10000 } = {}) {
  return new Promise(resolve => {
    let u;
    try { u = new URL(url); } catch (e) { return resolve({ status: -1, text: '' }); }
    const h = { ...headers };
    if (method !== 'GET') h['Content-Length'] = Buffer.byteLength(body);
    const req = (u.protocol === 'https:' ? https : http).request(u, { method, headers: h, rejectUnauthorized: !insecure, timeout }, res => {
      let text = '';
      res.setEncoding('utf8');
      res.on('data', c => text += c);
      res.on('end', () => resolve({ status: res.statusCode, text }));
    });
    req.on('timeout', () => req.destroy(new Error('timed out')));
    req.on('error', e => { console.log(`${method} ${url}: ${e.message}`); resolve({ status: -1, text: '' }); });
    req.end(body);
  });
}


module.exports = { request, parseJson };
