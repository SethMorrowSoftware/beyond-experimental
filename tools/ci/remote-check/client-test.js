// Beyond Remote: the JavaScript client against a running server
// (tools/ci/remote_check.py runs it with node; the address is argv[2]).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const path = require('path');
const BeyondRemote = require(path.resolve(process.argv[3]));
const url = process.argv[2];

// node's fetch keeps no cookies; a browser does. This is the browser's part.
const jar = new Map();
async function cookieFetch(address, init) {
  init = Object.assign({}, init, { headers: Object.assign({}, init.headers) });
  if (jar.size) init.headers.Cookie = Array.from(jar, ([k, v]) => k + '=' + v).join('; ');
  const response = await fetch(address, init);
  for (const line of response.headers.getSetCookie()) {
    const pair = line.split(';')[0];
    const at = pair.indexOf('=');
    if (at > 0) jar.set(pair.slice(0, at).trim(), pair.slice(at + 1));
  }
  return response;
}

function check(name, ok, why) {
  console.log(ok ? 'PASS ' + name : 'FAIL ' + name + ': ' + why);
}
async function failure(promise) {
  try { await promise; } catch (error) { return error; }
  return null;
}

// Token mode: a sign-in gives a token, which the connection keeps and
// sends; no cookie is sent or kept, and nothing goes on to where a
// redirect leads.
async function tokenMode() {
  const sent = [];
  const plainFetch = function (address, init) {
    sent.push(init);
    return fetch(address, init);
  };
  const tokens = [];
  const remote = BeyondRemote.connect(url, { mode: 'token', fetch: plainFetch, onToken: (t) => tokens.push(t) });
  check('js token: the connection says its mode', remote.mode === 'token' && remote.token() === null
    && BeyondRemote.connect(url, { fetch: plainFetch }).mode === 'cookie', remote.mode);

  let error = await failure(remote.call('loyaltyQuote', 10, 'plain'));
  check('js token: a signed-in call before sign-in', error && error.code === 'sign_in' && error.status === 401 && tokens.length === 0,
    error && error.code);
  check('js token: nobody is signed in', (await remote.hello()).user === '', '');

  const who = await remote.call('signIn', 'ada', 'lovelace-1843');
  const token = remote.token();
  check('js token: a sign-in gives a token', who === 'ada' && /^[0-9a-f]{64}$/.test(token || ''), who + ' ' + token);
  check('js token: onToken is told of it, once', tokens.length === 1 && tokens[0] === token, JSON.stringify(tokens));
  const loyal = await remote.call('loyaltyQuote', 10, 'plain');
  check('js token: a signed-in call', loyal && loyal.customer === 'ada' && loyal.total === 51.81, JSON.stringify(loyal));
  check('js token: hello says who', (await remote.hello()).user === 'ada', '');
  const last = sent[sent.length - 1];
  check('js token: every call asks for no cookie and follows no redirect',
    sent.length > 4 && sent.every((i) => i.credentials === 'omit' && i.redirect === 'manual' && i.headers['X-Beyond-Remote-Auth'] === 'token'
      && !('Cookie' in i.headers) && !('X-Beyond-CSRF' in i.headers)), JSON.stringify(last && [last.credentials, last.redirect]));
  check('js token: the token goes in its header', last.headers['X-Beyond-Token'] === token && !('X-Beyond-Token' in sent[0].headers), '');

  // kept, and given back to a connection made later (another run of the app)
  const later = BeyondRemote.connect(url, { mode: 'token', token: token, fetch: plainFetch });
  check('js token: a token kept from before signs its connection in', (await later.hello()).user === 'ada' && later.token() === token, '');
  const third = BeyondRemote.connect(url, { mode: 'token', fetch: plainFetch });
  third.setToken(token);
  check('js token: setToken gives one back', (await third.call('loyaltyQuote', 10, 'plain')).customer === 'ada', '');

  // a sign-in again gives a new token and ends the one it came with
  await remote.call('signIn', 'ada', 'lovelace-1843');
  const second = remote.token();
  check('js token: a sign-in again gives another token', /^[0-9a-f]{64}$/.test(second || '') && second !== token
    && tokens.length === 2 && tokens[1] === second, JSON.stringify(tokens.map((t) => t && t.slice(0, 6))));
  const laterTokens = [];
  const stale = BeyondRemote.connect(url, { mode: 'token', token: token, fetch: plainFetch, onToken: (t) => laterTokens.push(t) });
  error = await failure(stale.call('loyaltyQuote', 10, 'plain'));
  check('js token: the token it came with is over, and is forgotten', error && error.code === 'sign_in' && stale.token() === null
    && laterTokens.length === 1 && laterTokens[0] === null, error && error.code + ' ' + JSON.stringify(laterTokens));

  // sign-out ends it on the server; the next refusal forgets it here
  check('js token: sign out', (await remote.call('signOut')) === true, '');
  error = await failure(remote.call('loyaltyQuote', 10, 'plain'));
  check('js token: after sign-out the token is refused and forgotten', error && error.code === 'sign_in' && remote.token() === null
    && tokens[tokens.length - 1] === null, error && error.code + ' ' + JSON.stringify(tokens.map((t) => t && t.slice(0, 6))));
  const count = tokens.length;
  error = await failure(remote.call('loyaltyQuote', 10, 'plain'));
  check('js token: with no token there is nothing to forget', error && error.code === 'sign_in' && tokens.length === count, '');
  check('js token: a call for anyone still works', (await remote.call('quoteFor', 250, 'gold')).total === 2374.24, '');

  // what is no token is not taken for one
  let threw = [];
  for (const bad of ['nope', 'A'.repeat(64), 'a'.repeat(63), 12, {}, 'a'.repeat(64) + '\r\nX-Other: 1']) {
    try { remote.setToken(bad); threw.push(false); } catch (e) { threw.push(e instanceof TypeError); }
    try { BeyondRemote.connect(url, { mode: 'token', token: bad, fetch: plainFetch }); threw.push(false); } catch (e) { threw.push(e instanceof TypeError); }
  }
  check('js token: a text that is no token is refused', threw.length === 12 && threw.every(Boolean) && remote.token() === null, JSON.stringify(threw));
  remote.setToken('');
  remote.setToken(null);
  check('js token: null and "" forget it', remote.token() === null, '');
  threw = null;
  try { BeyondRemote.connect(url, { fetch: plainFetch }).setToken(token); } catch (e) { threw = e; }
  check('js token: setToken is refused in cookie mode', threw instanceof Error && /mode: 'token'/.test(threw.message), threw && threw.message);
  threw = null;
  try { BeyondRemote.connect(url, { mode: 'tokens', fetch: plainFetch }); } catch (e) { threw = e; }
  check('js token: a mode that is none is refused', threw instanceof TypeError, threw && threw.message);

  // an onToken that throws is the application's: the call is answered
  const loud = BeyondRemote.connect(url, { mode: 'token', fetch: plainFetch, onToken: () => { throw new Error('mine'); } });
  check('js token: an onToken that throws does not fail the call',
    (await loud.call('signIn', 'ada', 'lovelace-1843')) === 'ada' && /^[0-9a-f]{64}$/.test(loud.token() || ''), '');
  await loud.call('signOut');

  // answers out of order: a refusal of the old token must not forget
  // the one a sign-in brought meanwhile (a server of the test's own)
  const answers = [];
  const scripted = function (address, init) {
    return new Promise(function (resolve) { answers.push({ init: init, resolve: resolve }); });
  };
  const answerWith = function (entry, status, body) {
    entry.resolve({ status: status, type: 'basic', text: () => Promise.resolve(JSON.stringify(body)) });
  };
  const old = 'a'.repeat(64), fresh = 'b'.repeat(64);
  const seen = [];
  const racing = BeyondRemote.connect('http://example.invalid/remote.lc', { mode: 'token', token: old, fetch: scripted, onToken: (t) => seen.push(t) });
  const slow = failure(racing.call('loyaltyQuote', 10, 'plain'));
  const quick = racing.call('signIn', 'ada', 'x');
  answerWith(answers[1], 200, { v: 1, ok: true, result: 'ada', token: fresh });
  await quick;
  answerWith(answers[0], 401, { v: 1, ok: false, error: { status: 401, code: 'sign_in', message: 'Sign in first.' } });
  error = await slow;
  check('js token: a late refusal of the old token leaves the new one', error && error.code === 'sign_in' && racing.token() === fresh
    && seen.length === 1 && seen[0] === fresh, racing.token() + ' ' + JSON.stringify(seen));
  // an application's own error of that name, with another status, forgets nothing
  const own = failure(racing.call('anything'));
  answerWith(answers[2], 422, { v: 1, ok: false, error: { status: 422, code: 'sign_in', message: 'Its own.' } });
  error = await own;
  check('js token: an error of the application\'s own forgets nothing', error && error.status === 422 && racing.token() === fresh, racing.token());
  // a token of a server that is not one, or of the wrong form, is not kept
  const odd = racing.call('anything');
  answerWith(answers[3], 200, { v: 1, ok: true, result: 1, token: 'not-a-token\r\nX-Injected: 1' });
  await odd;
  check('js token: an answer\'s token of another form is not kept', racing.token() === fresh, racing.token());

  // a redirect: a server of the test's own, which says where each request came to
  const http = require('http');
  const hits = [];
  const server = http.createServer(function (request, response) {
    hits.push([request.method, request.url, request.headers['x-beyond-token'] || '']);
    request.resume();
    request.on('end', function () {
      const code = /^\/r(30[12378])$/.exec(request.url);
      if (code) {
        response.writeHead(Number(code[1]), { Location: '/caught', 'Content-Length': '0' });
        response.end();
      } else {
        const body = JSON.stringify({ v: 1, ok: true, result: 'caught' });
        response.writeHead(200, { 'Content-Type': 'application/json', 'Content-Length': Buffer.byteLength(body) });
        response.end(body);
      }
    });
  });
  await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));
  const base = 'http://127.0.0.1:' + server.address().port;
  try {
    const codes = [];
    for (const status of [301, 302, 303, 307, 308]) {
      const led = BeyondRemote.connect(base + '/r' + status, { mode: 'token', token: fresh });
      error = await failure(led.call('quoteFor', 1, 'gold'));
      codes.push(error && error.code === 'redirect' && error.status === status && /redirect/.test(error.message) && led.token() === fresh);
    }
    check('js token: a call is not led on by a redirect, and says so', codes.every(Boolean), JSON.stringify(codes));
    check('js token: nothing went on to where the redirects led', hits.length === 5 && hits.every((h) => h[1] !== '/caught' && h[2] === fresh),
      JSON.stringify(hits));
    // (a browser follows for a page in cookie mode, as it always did: no token is there to lose)
    const followed = await BeyondRemote.connect(base + '/r307').call('quoteFor', 1, 'gold');
    check('js: in cookie mode a redirect is followed as before', followed === 'caught' && hits[hits.length - 1][1] === '/caught'
      && hits[hits.length - 1][2] === '', JSON.stringify(hits.slice(-2)));
  } finally {
    server.close();
  }
}

(async function () {
  const remote = BeyondRemote.connect(url, { fetch: cookieFetch });

  const quote = await remote.call('quoteFor', 250, 'gold');
  check('js call', quote && quote.total === 2374.24 && quote.finish === 'gold', JSON.stringify(quote));

  let error = await failure(remote.call('qaSecretFormula'));
  check('js unexposed', error instanceof BeyondRemote.RemoteError && error.code === 'no_such_call' && error.status === 404,
    error && error.code);

  error = await failure(remote.call('quoteFor', 0, 'gold'));
  check('js application error', error && error.code === 'bad_quantity' && error.status === 422 && /whole number/.test(error.message),
    error && error.code);

  error = await failure(remote.call('brokenCall'));
  check('js script error', error && error.code === 'internal' && error.status === 500 && /^[0-9a-f]{12}$/.test(error.ref || '') &&
    !/quote-app|brokenCall|livecodescript/.test(error.message), error && JSON.stringify([error.code, error.message, error.ref]));

  error = await failure(remote.call('loyaltyQuote', 10, 'plain'));
  check('js signed-in call before sign-in', error && error.code === 'sign_in' && error.status === 401, error && error.code);

  error = await failure(remote.call('signIn', 'ada', 'wrong'));
  check('js wrong password', error && error.code === 'sign_in_failed', error && error.code);

  const who = await remote.call('signIn', 'ada', 'lovelace-1843');
  check('js sign in', who === 'ada', who);

  const loyal = await remote.call('loyaltyQuote', 10, 'plain');
  check('js signed-in call', loyal && loyal.customer === 'ada' && loyal.total === 51.81, JSON.stringify(loyal));

  const hello = await remote.hello();
  check('js hello', hello.user === 'ada' && hello.protocol === 1 && !('csrf' in hello), JSON.stringify(hello));

  // a second client in the same browser (the same cookies) has no token
  // yet: its first signed-in call is refused, and tried again by itself
  const second = BeyondRemote.connect(url, { fetch: cookieFetch });
  const again = await second.call('loyaltyQuote', 10, 'plain');
  check('js token fetched after a refusal', again && again.customer === 'ada', JSON.stringify(again));

  error = await failure(remote.callWith('quoteFor', 3));
  check('js callWith a value', error && error.code === 'bad_finish', error && error.code);
  error = await failure(remote.callWith('quoteFor', { quantity: 3 }));
  check('js callWith an object', error && error.code === 'bad_quantity', error && error.code);

  check('js sign out', (await remote.call('signOut')) === true, 'not true');
  error = await failure(remote.call('loyaltyQuote', 10, 'plain'));
  check('js signed-in call after sign-out', error && error.code === 'sign_in', error && error.code);

  const dead = BeyondRemote.connect('http://127.0.0.1:9/remote.lc', { fetch: cookieFetch });
  error = await failure(dead.call('quoteFor', 1, 'gold'));
  check('js no server', error && error.code === 'network' && error.status === 0, error && error.code);

  // the file helpers: what a page sends for a file, and what it reads
  // back from one a handler answered with remoteFileAnswer
  const bytes = new Uint8Array(300);
  for (let i = 0; i < bytes.length; i++) bytes[i] = (i * 7) % 256;
  const sent = await BeyondRemote.fileParam(bytes);
  check('js fileParam of bytes', sent === Buffer.from(bytes).toString('base64') && !/\s/.test(sent), sent.slice(0, 40));
  check('js fileParam of a buffer', (await BeyondRemote.fileParam(bytes.buffer)) === sent, 'differs');
  if (typeof Blob === 'function')
    check('js fileParam of a blob', (await BeyondRemote.fileParam(new Blob([bytes]))) === sent, 'differs');
  check('js fileParam of nothing', (await BeyondRemote.fileParam(new Uint8Array(0))) === '', 'not empty');
  error = await failure(BeyondRemote.fileParam('some text'));
  check('js fileParam refuses text', error instanceof TypeError, error && error.message);
  const answer = { beyondRemoteFile: true, base64: sent, name: 'a.bin', type: 'image/png', size: 300 };
  const back = BeyondRemote.fileBytes(answer);
  check('js fileBytes', back instanceof Uint8Array && back.length === 300 && Buffer.from(back).equals(Buffer.from(bytes)),
    back && back.length);
  if (typeof Blob === 'function') {
    const blob = BeyondRemote.fileBlob(answer);
    check('js fileBlob', blob.size === 300 && blob.type === 'image/png', blob.size + ' ' + blob.type);
  }
  let threw = null;
  try { BeyondRemote.fileBytes({ base64: sent }); } catch (e) { threw = e; }
  check('js fileBytes refuses what is not a file', threw instanceof TypeError, threw && threw.message);

  await tokenMode();

  console.log('DONE');
})().catch(function (error) {
  console.log('FAIL js run: ' + (error && error.stack || error));
  console.log('DONE');
});
