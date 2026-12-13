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

  console.log('DONE');
})().catch(function (error) {
  console.log('FAIL js run: ' + (error && error.stack || error));
  console.log('DONE');
});
