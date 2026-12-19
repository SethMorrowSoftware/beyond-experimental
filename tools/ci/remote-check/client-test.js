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

// Links to files: what linkUrl makes of what a handler made with
// remoteFileLink, and that the address gives the file to a plain fetch
// (repeat.lc of the check keeps a picture and a page, and links them).
const LINK_PICTURE = 'iVBORw0KGgoAAAANSUhEUgAAAAIAAAADCAIAAAA2iEnWAAAAEElEQVR42mM4YSMHRAwoFABLbwbN7hMTSwAAAABJRU5ErkJggg==';
async function links() {
  const page = url.replace(/remote\.lc$/, 'repeat.lc');
  const remote = BeyondRemote.connect(page);
  const link = await remote.call('pictureLink', 60);
  const address = remote.linkUrl(link);
  check('js link: linkUrl puts the link beside the server\'s page',
    /^repeat\.lc\?l=[0-9]+\.-\.[0-9a-f]{80}\.\.[A-Za-z0-9_-]{43}$/.test(link) && address === page.replace(/repeat\.lc$/, '') + link,
    link + ' ' + address);
  let response = await fetch(address);
  let bytes = Buffer.from(await response.arrayBuffer());
  check('js link: the address gives the file to a fetch with no header of the client\'s',
    response.status === 200 && response.headers.get('content-type') === 'image/png' && bytes.toString('base64') === LINK_PICTURE
    && response.headers.get('content-disposition') === 'inline; filename="file.png"', response.status + ' ' + bytes.length);
  response = await fetch(remote.linkUrl(await remote.call('pictureLink', 60, true)));
  check('js link: one made to be saved says so', response.headers.get('content-disposition') === 'attachment; filename="file.png"',
    response.headers.get('content-disposition'));
  response = await fetch(remote.linkUrl(await remote.call('pageLink')));
  bytes = Buffer.from(await response.arrayBuffer());
  check('js link: a page a user sent is handed over as a download, not as a page',
    response.status === 200 && response.headers.get('content-type') === 'application/octet-stream'
    && response.headers.get('content-disposition') === 'attachment; filename="a page.html"'
    && response.headers.get('content-security-policy') === "sandbox; default-src 'none'" && bytes.toString().includes('<script>'),
    response.status + ' ' + response.headers.get('content-type'));
  // (what follows a "?" or a "#" is no part of where the page is, a "/"
  // in it neither)
  for (const where of ['/remote.lc', 'remote.lc', 'https://example.org/app/remote.lc?x=1#y', '../srv/remote.lc',
    'https://example.org/app/remote.lc?next=/a/b', 'https://example.org/app/remote.lc#/a/b', '/remote.lc?next=/a/b#/c/d']) {
    const made = BeyondRemote.connect(where, { fetch: fetch }).linkUrl(link);
    check('js link: beside a server named as ' + where, made === where.replace(/[?#].*$/, '').replace(/remote\.lc$/, '') + link, made);
  }
  for (const bad of ['https://elsewhere.example/x?l=1', '//elsewhere.example/x?l=1', '../x.lc?l=1', 'a/remote.lc?l=1',
    'remote.lc?l=1&m=2', 'remote.lc?l=', 'remote.lc', '.hidden?l=1', 'remote.lc?l=1#x', 'remote.lc?l=a b', link + '\n', '', 12, null,
    undefined, { link: link }, [link]]) {
    let threw = null;
    try { remote.linkUrl(bad); } catch (e) { threw = e; }
    check('js link: no address for what is no link (' + JSON.stringify(bad) + ')', threw instanceof TypeError, String(threw));
  }
}

// Uploads: a call whose file goes as it is after the call, against a
// page of the check's own (u.lc: its handlers say what arrived, and
// every one that took a file leaves a record, so that how often a
// handler ran can be counted).
function sha1(bytes) {
  return require('crypto').createHash('sha1').update(Buffer.from(bytes)).digest('hex');
}
async function uploads() {
  const page = url.replace(/remote\.lc$/, 'u.lc');
  const sent = [];
  const watched = async function (address, init) {
    sent.push({ type: init.headers['Content-Type'], size: typeof init.body === 'string' ? init.body.length : init.body.size,
      body: init.body });
    return cookieFetch(address, init);
  };
  const remote = BeyondRemote.connect(page, { fetch: watched });
  const runs = () => remote.call('runs');
  const every = new Uint8Array(1000);
  for (let i = 0; i < every.length; i++) every[i] = i % 256;
  const told = [];
  // (a label beyond ASCII: the call's length before it is in bytes)
  let said = await remote.upload('takeFile', ['b\u00fdtes \u2603', every, 'a note'], { onProgress: (s, t) => told.push([s, t]) });
  check('js upload: a Uint8Array arrives whole, with the parameters beside it',
    said && said.size === 1000 && said.sha1 === sha1(every) && said.label === 'b\u00fdtes \u2603' && said.note === 'a note', JSON.stringify(said));
  const asked = sent.filter((r) => r.type === 'application/octet-stream');
  check('js upload: the server was asked once whether it takes uploads, then sent the file as it is',
    asked.length === 2 && asked[0].size < 200 && asked[1].size > 1000 && asked[1].size < 1200, JSON.stringify(asked.map((r) => r.size)));
  const head = Buffer.from(await asked[1].body.arrayBuffer());
  const line = head.indexOf(10);
  const call = JSON.parse(head.slice(line + 1, line + 1 + Number(head.slice(0, line).toString())).toString());
  check('js upload: as the call, its length before it, and the file after it, the place of the file left null',
    call.call === 'takeFile' && call.file === 2 && JSON.stringify(call.params) === JSON.stringify(['b\u00fdtes \u2603', null, 'a note'])
    && Buffer.from(head.slice(line + 1 + Number(head.slice(0, line).toString()))).equals(Buffer.from(every)), JSON.stringify(call));
  check('js upload: onProgress is told the whole file once it has gone (fetch tells no more)',
    JSON.stringify(told) === '[[1000,1000]]', JSON.stringify(told));
  said = await remote.upload('takeFile', ['blob', new Blob([every])]);
  check('js upload: a Blob', said && said.sha1 === sha1(every) && said.note === '', JSON.stringify(said));
  said = await remote.upload('takeFile', ['buffer', every.buffer]);
  check('js upload: an ArrayBuffer', said && said.sha1 === sha1(every), JSON.stringify(said));
  check('js upload: the server is asked only the once', sent.filter((r) => r.type === 'application/octet-stream').length === 4,
    String(sent.length));
  const big = require('crypto').randomBytes(2500000);
  said = await remote.upload('takeFile', ['big', new Uint8Array(big)]);
  check('js upload: 2500000 bytes', said && said.size === 2500000 && said.sha1 === sha1(big), JSON.stringify(said));
  let error = await failure(remote.upload('takePicture', [new Uint8Array(big.slice(0, 3000))]));
  check('js upload: the server\'s refusal is a RemoteError as for any call',
    error instanceof BeyondRemote.RemoteError && error.code === 'bad_params' && error.status === 422 && /at most 2000 bytes/.test(error.message),
    error && error.message);
  error = await failure(remote.upload('takeFile', [every, 'x']));
  check('js upload: the bytes go only where the page says a file goes', error && error.code === 'bad_params'
    && /Parameter 1 is not a file/.test(error.message), error && error.message);

  // what the client refuses before anything is sent
  const before = sent.length;
  for (const [label, made] of [
    ['parameters that are no list', () => remote.upload('takeFile', every)],
    ['no file among them', () => remote.upload('takeFile', ['a', 'b'])],
    ['two files', () => remote.upload('takeTwo', [every, every])],
    ['a key that is none', () => remote.upload('takeFile', ['a', every], { once: 'short' })],
    ['an onProgress that is no function', () => remote.upload('takeFile', ['a', every], { onProgress: 'yes' })],
    ['a signal that is none', () => remote.upload('takeFile', ['a', every], { signal: {} })]]) {
    error = await failure(made());
    check('js upload: refused, nothing sent: ' + label, error instanceof TypeError, String(error));
  }
  const stopped = new AbortController();
  stopped.abort();
  error = await failure(remote.upload('takeFile', ['a', every], { signal: stopped.signal }));
  check('js upload: a signal stopped before it began', error && error.code === 'aborted' && error.status === 0, String(error));
  check('js upload: and none of those sent anything', sent.length === before, String(sent.length - before));
  const stop = new AbortController();
  const going = remote.upload('takeFile', ['stopped', new Uint8Array(big)], { signal: stop.signal });
  stop.abort();
  error = await failure(going);
  check('js upload: a signal stopped while it is under way', error && error.code === 'aborted', String(error));

  // one handler, once for a key
  const key = BeyondRemote.newKey();
  const count = await runs();
  const first = await remote.upload('takeOnce', [every, 'once'], { once: key });
  const second = await remote.upload('takeOnce', [every, 'once'], { once: key });
  check('js upload: under a key the handler runs once', JSON.stringify(first) === JSON.stringify(second)
    && first.sha1 === sha1(every) && (await runs()) === count + 1, JSON.stringify([first, second]));

  // signed in: the session's token goes with it
  await remote.call('signUp', 'grace', 'hopper-1906-files');
  error = await failure(remote.upload('myUpload', [every]));
  check('js upload: for a signed-in user, from nobody', error && error.code === 'sign_in', error && error.code);
  await remote.call('signIn', 'grace', 'hopper-1906-files');
  said = await remote.upload('myUpload', [every]);
  check('js upload: signed in, the handler knows who sent it', said && said.user === 'grace' && said.sha1 === sha1(every),
    JSON.stringify(said));
  const fresh = BeyondRemote.connect(page, { fetch: cookieFetch });
  said = await fresh.upload('myUpload', [every]);
  check('js upload: a second client of the same cookies gets the session\'s token first', said && said.user === 'grace',
    JSON.stringify(said));
  const tokens = BeyondRemote.connect(page, { mode: 'token' });
  await tokens.call('signIn', 'grace', 'hopper-1906-files');
  said = await tokens.upload('myUpload', [every]);
  check('js upload: in token mode', said && said.user === 'grace', JSON.stringify(said));

  // a server from before uploads: it takes JSON alone, and is sent the
  // file the old way, inside the call
  const old = [];
  const before415 = async function (address, init) {
    old.push(init.headers['Content-Type']);
    if (init.headers['Content-Type'] !== 'application/json') {
      return new Response(JSON.stringify({ v: 1, ok: false, error: { status: 415, code: 'content_type',
        message: 'Calls are sent as application/json.' } }), { status: 415 });
    }
    return fetch(address, init);
  };
  const older = BeyondRemote.connect(page, { fetch: before415 });
  const progress = [];
  said = await older.upload('takeFile', ['older', every], { onProgress: (s, t) => progress.push([s, t]) });
  check('js upload: a server from before uploads is sent the file inside the call',
    said && said.sha1 === sha1(every) && said.label === 'older' && JSON.stringify(old) === '["application/octet-stream","application/json"]',
    JSON.stringify([said, old]));
  check('js upload: and onProgress is still told when it has gone', JSON.stringify(progress) === '[[1000,1000]]', JSON.stringify(progress));
  said = await older.upload('takeFile', ['older again', every]);
  check('js upload: that server is not asked again', said && said.sha1 === sha1(every)
    && old.filter((t) => t === 'application/octet-stream').length === 1, JSON.stringify(old));
  // stopped while the connection still asks whether the server takes
  // uploads: nothing is sent after the question, whichever way the file
  // would have gone
  for (const [label, how] of [['a server that takes uploads', fetch], ['a server from before uploads', before415]]) {
    const asks = [];
    const asking = BeyondRemote.connect(page, { fetch: async function (address, init) {
      asks.push(init.headers['Content-Type']);
      return how(address, init);
    } });
    const was = await runs();
    const early = new AbortController();
    const going = asking.upload('takeFile', ['stopped while asked', every], { signal: early.signal });
    early.abort();
    error = await failure(going);
    check('js upload: stopped while it asks, ' + label + ': nothing is sent after the question',
      error && error.code === 'aborted' && asks.length === 1 && (await runs()) === was, JSON.stringify([error && error.code, asks]));
  }
  // a server that could not be asked: the upload fails, and the next one asks again
  let down = true;
  const flaky = BeyondRemote.connect(page, { fetch: async function (address, init) {
    if (down) throw new TypeError('fetch failed');
    return fetch(address, init);
  } });
  error = await failure(flaky.upload('takeFile', ['flaky', every]));
  down = false;
  said = await flaky.upload('takeFile', ['flaky', every]);
  check('js upload: a server that could not be asked is asked again the next time', error && error.code === 'network'
    && said && said.sha1 === sha1(every), JSON.stringify([error && error.code, said]));
}

// Calls sent again, calls under a key and several calls in one request,
// against a page of the check's own (repeat.lc: every "order" leaves a
// record, so that how often a handler ran can be counted).
async function repeatCalls() {
  const page = url.replace(/remote\.lc$/, 'repeat.lc');
  const plain = BeyondRemote.connect(page);
  const count = () => plain.call('countOrders');
  const bodies = [];
  // a fetch that sends the request and loses the answer, as often as told
  let lose = 0;
  const lossy = async function (address, init) {
    bodies.push(JSON.parse(init.body));
    const response = await fetch(address, init);
    if (lose > 0) {
      lose -= 1;
      await response.text();
      throw new Error('the answer was lost');
    }
    return response;
  };

  // --- keys
  const key = BeyondRemote.newKey();
  check('js once: newKey makes a key nobody had', /^[0-9a-f]{32}$/.test(key) && BeyondRemote.newKey() !== key, key);
  // Node 18 has no crypto of its own name: hidden here, a key is made all the same
  const hadCrypto = Object.getOwnPropertyDescriptor(globalThis, 'crypto');
  let bare = '';
  try {
    Object.defineProperty(globalThis, 'crypto', { value: undefined, configurable: true, writable: true });
    bare = [BeyondRemote.newKey(), BeyondRemote.newKey()];
  } catch (e) {
    bare = [String(e), ''];
  } finally {
    if (hadCrypto) Object.defineProperty(globalThis, 'crypto', hadCrypto); else delete globalThis.crypto;
  }
  check('js once: newKey makes one where nothing is named crypto, as in Node 18',
    /^[0-9a-f]{32}$/.test(bare[0]) && /^[0-9a-f]{32}$/.test(bare[1]) && bare[0] !== bare[1] && typeof globalThis.crypto === 'object', bare[0]);
  let base = await count();
  const first = await plain.callOnce(key, 'publicOrder', 'tea');
  const second = await plain.callOnce(key, 'publicOrder', 'tea');
  check('js once: a call under a key runs once, and is answered the same again',
    first && first.what === 'tea' && JSON.stringify(second) === JSON.stringify(first) && (await count()) === base + 1, JSON.stringify(second));
  let error = await failure(plain.callOnce(key, 'publicOrder', 'coffee'));
  check('js once: the key with another call is refused', error && error.code === 'once_mismatch' && error.status === 422, error && error.code);
  const other = await plain.callOnce(BeyondRemote.newKey(), 'publicOrder', 'tea');
  check('js once: another key is another call', other.number !== first.number && (await count()) === base + 2, JSON.stringify(other));
  const refusals = [];
  for (const bad of ['short', 12, null, undefined, 'a key with spaces in it', 'k'.repeat(129)]) {
    error = await failure(plain.callOnce(bad, 'publicOrder', 'tea'));
    refusals.push(error instanceof TypeError);
  }
  check('js once: what is no key is refused here, and nothing is sent', refusals.every(Boolean) && (await count()) === base + 2,
    JSON.stringify(refusals));
  error = await failure(plain.callOnce(BeyondRemote.newKey(), 'failingOrder', 'cake'));
  check('js once: a refusal under a key is a refusal', error && error.code === 'sold_out' && error.status === 422, error && error.code);

  // --- a call that got no answer
  base = await count();
  bodies.length = 0;
  const never = BeyondRemote.connect(page, { fetch: lossy });
  lose = 1;
  error = await failure(never.call('publicOrder', 'lost'));
  check('js retry: without retries a lost answer is the end of the call, and no key is sent',
    error && error.code === 'network' && bodies.length === 1 && !('once' in bodies[0]) && (await count()) === base + 1,
    JSON.stringify(bodies));

  base = await count();
  bodies.length = 0;
  const sure = BeyondRemote.connect(page, { fetch: lossy, retries: 2, retryWait: 20 });
  lose = 1;
  const kept = await sure.call('publicOrder', 'kept');
  check('js retry: with retries the call is sent again under the same key, and the handler runs once',
    kept && kept.what === 'kept' && bodies.length === 2 && /^[0-9a-f]{32}$/.test(bodies[0].once || '') && bodies[1].once === bodies[0].once
      && (await count()) === base + 1, JSON.stringify(bodies));
  await sure.call('publicOrder', 'kept');
  check('js retry: each call has a key of its own', bodies.length === 3 && bodies[2].once && bodies[2].once !== bodies[0].once
    && (await count()) === base + 2, JSON.stringify(bodies.map((b) => b.once)));
  bodies.length = 0;
  lose = 2;
  const mine = BeyondRemote.newKey();
  const own = await sure.callOnce(mine, 'publicOrder', 'own');
  check('js retry: a key of the page\'s own is the one sent each time', own.what === 'own' && bodies.length === 3
    && bodies.every((b) => b.once === mine), JSON.stringify(bodies.map((b) => b.once)));
  bodies.length = 0;
  lose = 5;
  error = await failure(sure.call('publicOrder', 'never'));
  check('js retry: after the retries the call fails as it would have', error && error.code === 'network' && bodies.length === 3,
    (error && error.code) + ' ' + bodies.length);
  lose = 0;
  base = await count();
  bodies.length = 0;
  lose = 1;
  await sure.call('plainOrder', 'twice');
  check('js retry: a handler the page did not name with remoteOnce runs each time', (await count()) === base + 2, String((await count()) - base));
  error = await failure(sure.call('failingOrder', 'cake'));
  check('js retry: a call the server answered is not sent again', error && error.code === 'sold_out' && bodies.length === 3, String(bodies.length));

  bodies.length = 0;
  const some = BeyondRemote.connect(page, { fetch: lossy, retries: 2, retryWait: 20, retryCalls: 'countOrders, echo' });
  lose = 1;
  error = await failure(some.call('publicOrder', 'not named'));
  lose = 1;
  const echoed = await some.call('echo', 'named');
  check('js retry: only the calls named are sent again',
    error && error.code === 'network' && echoed === 'named' && bodies.length === 3 && !('once' in bodies[0]) && bodies[1].once === bodies[2].once,
    JSON.stringify(bodies));
  const wrong = [];
  for (const options of [{ retries: -1 }, { retries: 11 }, { retries: 1.5 }, { retries: '2' }, { retryWait: -1 }, { retryWait: 60001 },
    { retryWait: 'soon' }, { retryCalls: 5 }]) {
    let threw = null;
    try { BeyondRemote.connect(page, options); } catch (e) { threw = e; }
    wrong.push(threw instanceof TypeError);
  }
  check('js retry: retries that are none are refused', wrong.every(Boolean), JSON.stringify(wrong));

  // the first try still runs on the server when this side gives up
  base = await count();
  const hasty = BeyondRemote.connect(page, { timeout: 700, retries: 4, retryWait: 300 });
  const began = Date.now();
  const slow = await hasty.call('slowOrder', 3);
  check('js retry: a call given up while the server still worked on it is answered by that first run',
    slow && slow.what === 'slow 3' && (await count()) === base + 1 && Date.now() - began < 9000, JSON.stringify(slow));
  // (told that the call is being worked on: asked again, not failed)
  let told = 0;
  const scripted = BeyondRemote.connect(page, { retries: 3, retryWait: 10, fetch: async function (address, init) {
    told += 1;
    const answer = told < 3
      ? { v: 1, ok: false, error: { status: 409, code: 'once_running', message: 'This call is still being worked on.' } }
      : { v: 1, ok: true, result: 'done at last', again: true };
    return new Response(JSON.stringify(answer), { status: answer.ok ? 200 : 409 });
  } });
  check('js retry: "still being worked on" is asked again', (await scripted.call('anything')) === 'done at last' && told === 3, String(told));
  told = 0;
  error = await failure(BeyondRemote.connect(page, { fetch: async function () {
    told += 1;
    return new Response(JSON.stringify({ v: 1, ok: false, error: { status: 409, code: 'once_running', message: 'Working.' } }), { status: 409 });
  } }).callOnce(BeyondRemote.newKey(), 'anything'));
  check('js retry: but not without retries', error && error.code === 'once_running' && error.status === 409 && told === 1, String(told));

  // --- several calls in one request
  base = await count();
  bodies.length = 0;
  const batcher = BeyondRemote.connect(page, { fetch: lossy });
  let got = await batcher.batch([['echo', 'one'], ['publicOrder', 'in a batch'], ['failingOrder', 'buns'], ['noSuchCall'],
    { call: 'echo', params: [{ a: [1, 2] }] }, { call: 'echo', params: 'not a list' }, ['countOrders']]);
  check('js batch: several calls go in one request and come back in their order',
    bodies.length === 1 && Array.isArray(bodies[0].calls) && bodies[0].calls.length === 7 && !('call' in bodies[0]) && got.length === 7
      && got[0].status === 'fulfilled' && got[0].value === 'one' && got[1].value.what === 'in a batch'
      && JSON.stringify(got[4].value) === '{"a":[1,2]}' && got[5].value === 'not a list' && got[6].value === base + 2,
    JSON.stringify(got));
  check('js batch: a call that was refused is told as one, with its error',
    got[2].status === 'rejected' && got[2].reason instanceof BeyondRemote.RemoteError && got[2].reason.code === 'sold_out'
      && got[2].reason.status === 422 && /buns/.test(got[2].reason.message) && got[3].reason.code === 'no_such_call'
      && got[3].reason.status === 404 && !('value' in got[2]) && !('reason' in got[0]), JSON.stringify(got[2]));
  const fine = await Promise.all((await batcher.batch([['echo', 1], ['echo', 2]])).map((one) => one.value));
  check('js batch: the list is what Promise.allSettled gives', JSON.stringify(fine) === '[1,2]', JSON.stringify(fine));
  const refusedLists = [];
  for (const bad of [[], 'echo', undefined, [['echo'], 'echo'], [[5]], [{ params: [1] }], [{ call: 'echo', once: 'short' }]]) {
    error = await failure(batcher.batch(bad));
    refusedLists.push(error instanceof TypeError);
  }
  bodies.length = 0;
  check('js batch: what is no list of calls is refused here', refusedLists.every(Boolean), JSON.stringify(refusedLists));
  error = await failure(batcher.batch(new Array(11).fill(['echo', 1])));
  check('js batch: a request the server refuses whole rejects', error instanceof BeyondRemote.RemoteError && error.code === 'bad_request'
    && error.status === 400, error && error.code);
  lose = 1;
  error = await failure(batcher.batch([['echo', 1]]));
  check('js batch: and so does one that got no answer', error && error.code === 'network', error && error.code);

  // sent again: every call under its key
  base = await count();
  bodies.length = 0;
  lose = 1;
  got = await BeyondRemote.connect(page, { fetch: lossy, retries: 1, retryWait: 10 }).batch(
    [['publicOrder', 'a'], ['publicOrder', 'b'], { call: 'publicOrder', params: ['c'], once: mine + 'c' }]);
  check('js batch: sent again, each call goes under its own key and runs once',
    got.every((one) => one.status === 'fulfilled') && (await count()) === base + 3 && bodies.length === 2
      && JSON.stringify(bodies[0]) === JSON.stringify(bodies[1]) && bodies[0].calls[2].once === mine + 'c'
      && new Set(bodies[0].calls.map((c) => c.once)).size === 3, JSON.stringify(bodies[0]));
  bodies.length = 0;
  lose = 1;
  error = await failure(BeyondRemote.connect(page, { fetch: lossy, retries: 1, retryWait: 10, retryCalls: ['echo'] }).batch(
    [['echo', 1], ['publicOrder', 'x']]));
  check('js batch: not sent again when one of its calls may not be', error && error.code === 'network' && bodies.length === 1
    && !('once' in bodies[0].calls[0]), JSON.stringify(bodies));

  // who is calling: the session's token, as for one call
  jar.clear();
  const tab = BeyondRemote.connect(page, { fetch: cookieFetch });
  got = await tab.batch([['echo', 'before'], ['signInPlain', 'ada'], ['needsUser'], ['publicOrder', 'after']]);
  check('js batch: after a sign-in the rest are not run', got[0].value === 'before' && got[1].value === 'ada'
    && got[2].reason && got[2].reason.code === 'not_run' && got[2].reason.status === 409 && got[3].reason.code === 'not_run',
    JSON.stringify(got));
  check('js batch: and the sign-in holds', (await tab.call('needsUser')) === 'for ada', '');
  const asked = [];
  const tab2 = BeyondRemote.connect(page, { fetch: function (address, init) {
    asked.push(JSON.parse(init.body));
    return cookieFetch(address, init);
  } });
  base = await count();
  got = await tab2.batch([['needsUser'], ['plainOrder', 'once only'], ['placeOrder', 'tea', 1]]);
  check('js batch: calls refused for the session\'s token are asked once more, and only they',
    got.map((one) => one.status).join() === 'fulfilled,fulfilled,fulfilled' && got[0].value === 'for ada' && asked.length === 3
      && asked[0].calls.length === 3 && asked[1].call === 'remote.hello' && asked[2].calls.length === 2
      && asked[2].calls.map((c) => c.call).join() === 'needsUser,placeOrder' && (await count()) === base + 2, JSON.stringify(asked));
  // (a server that refuses the token it has just given: told so, not
  // asked for ever)
  const told2 = [];
  const stubborn = BeyondRemote.connect(page, { retries: 2, retryWait: 10, fetch: async function (address, init) {
    const body = JSON.parse(init.body);
    told2.push(body);
    if (body.call === 'remote.hello') return new Response(JSON.stringify({ v: 1, ok: true, result: { csrf: 'c'.repeat(64) } }));
    return new Response(JSON.stringify({ v: 1, ok: true, results: body.calls.map((one) => (one.call === 'fine'
      ? { v: 1, ok: true, result: 'yes' }
      : { v: 1, ok: false, error: { status: 403, code: 'csrf', message: 'Not this page.' } })) }));
  } });
  got = await stubborn.batch([['fine'], ['guarded', 1], ['fine']]);
  check('js batch: refused for the token a second time is told so, and not asked a third',
    got.length === 3 && got[0].value === 'yes' && got[2].value === 'yes' && got[1].status === 'rejected'
      && got[1].reason.code === 'csrf' && got[1].reason.status === 403 && told2.length === 3
      && told2[1].call === 'remote.hello' && told2[2].calls.length === 1, JSON.stringify(told2));
  got = await tab.batch([['needsUser'], ['signOutPlain'], ['needsUser']]);
  check('js batch: a sign-out ends it as well', got[1].value === true && got[2].reason.code === 'not_run'
    && (await failure(tab.call('needsUser'))).code === 'sign_in', JSON.stringify(got));

  // by token
  const tokens = [];
  const app = BeyondRemote.connect(page, { mode: 'token', onToken: (t) => tokens.push(t) });
  got = await app.batch([['signInPlain', 'cy'], ['needsUser']]);
  check('js batch: a sign-in among several calls gives its token', got[0].value === 'cy' && got[1].reason.code === 'not_run'
    && /^[0-9a-f]{64}$/.test(app.token() || '') && tokens.length === 1, JSON.stringify(got));
  got = await app.batch([['needsUser'], ['whoAmI'], { call: 'placeOrder', params: ['tea', 2], once: BeyondRemote.newKey() }]);
  check('js batch: and signs the next request in', got[0].value === 'for cy' && got[1].value === 'cy' && got[2].value.user === 'cy',
    JSON.stringify(got));
  const stale = BeyondRemote.connect(page, { mode: 'token', token: 'f'.repeat(64), onToken: (t) => tokens.push(t) });
  got = await stale.batch([['echo', 1], ['needsUser']]);
  check('js batch: a token the server does not know is forgotten', got[0].value === 1 && got[1].reason.code === 'sign_in'
    && stale.token() === null && tokens[tokens.length - 1] === null, JSON.stringify(tokens));

  // an answer that is none
  for (const [what, answer] of [['fewer answers than calls', { v: 1, ok: true, results: [{ v: 1, ok: true, result: 1 }] }],
    ['no list of answers', { v: 1, ok: true, result: 5 }]]) {
    error = await failure(BeyondRemote.connect(page, { fetch: async () => new Response(JSON.stringify(answer)) }).batch([['a'], ['b']]));
    check('js batch: ' + what + ' is no answer', error && error.code === 'bad_answer', error && error.code);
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
  await repeatCalls();
  await links();
  await uploads();

  console.log('DONE');
})().catch(function (error) {
  console.log('FAIL js run: ' + (error && error.stack || error));
  console.log('DONE');
});
