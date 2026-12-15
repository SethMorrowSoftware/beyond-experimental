// Beyond Remote: the JavaScript client as an ES module, against a running
// server (tools/ci/remote_check.py runs it with node; argv[2] is the
// server's address, argv[3] beyond-remote.mjs and argv[4] beyond-remote.js).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
import { createRequire } from 'node:module';
import { pathToFileURL } from 'node:url';
import path from 'node:path';

function check(name, ok, why) {
  console.log(ok ? 'PASS ' + name : 'FAIL ' + name + ': ' + why);
}

try {
  const module = await import(pathToFileURL(path.resolve(process.argv[3])).href);
  const script = createRequire(import.meta.url)(path.resolve(process.argv[4]));
  const names = Object.keys(module).filter((n) => n !== 'default').sort();
  check('js module: it exports what the script has, by name',
    JSON.stringify(names) === JSON.stringify(Object.keys(script).sort()) && names.includes('connect'), JSON.stringify(names));
  check('js module: and all of it as the default', names.every((n) => module.default[n] === module[n])
    && Object.keys(module.default).length === names.length, JSON.stringify(Object.keys(module.default)));
  check('js module: it leaves no global behind', typeof globalThis.BeyondRemote === 'undefined', typeof globalThis.BeyondRemote);
  check('js module: the protocol is the script\'s', module.protocol === script.protocol && module.protocol === 1, module.protocol);

  const remote = module.connect(process.argv[2], { mode: 'token' });
  const quote = await remote.call('quoteFor', 250, 'gold');
  check('js module: a call', quote && quote.total === 2374.24, JSON.stringify(quote));
  let error = null;
  try { await remote.call('loyaltyQuote', 10, 'plain'); } catch (e) { error = e; }
  check('js module: a refusal is a RemoteError of the module\'s', error instanceof module.RemoteError && error.code === 'sign_in'
    && !(error instanceof script.RemoteError), error && error.code);
  check('js module: a sign-in', (await remote.call('signIn', 'ada', 'lovelace-1843')) === 'ada'
    && /^[0-9a-f]{64}$/.test(remote.token() || '') && (await remote.call('loyaltyQuote', 10, 'plain')).customer === 'ada', remote.token());
  await remote.call('signOut');
  const outcomes = await remote.batch([['quoteFor', 1, 'plain'], ['qaSecretFormula']]);
  check('js module: several calls in one request, and a key', outcomes.length === 2 && outcomes[0].status === 'fulfilled'
    && outcomes[1].reason instanceof module.RemoteError && outcomes[1].reason.code === 'no_such_call'
    && /^[0-9a-f]{32}$/.test(module.newKey()), JSON.stringify(outcomes));
  const sent = await module.fileParam(new Uint8Array([1, 2, 3]));
  check('js module: the file helpers', sent === 'AQID' && module.fileBytes({ beyondRemoteFile: true, base64: sent }).length === 3, sent);
} catch (error) {
  console.log('FAIL js module run: ' + (error && error.stack || error));
}
console.log('DONE');
