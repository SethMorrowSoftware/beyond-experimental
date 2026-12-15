// Beyond Remote: the types of the web client as require() gives it
// (node, and a bundler in its CommonJS mode). Compiled and never run
// (see module.mts).
import BeyondRemote = require('../../../remote/client/beyond-remote.js');

const nodeRemote = BeyondRemote.connect('https://example.org/remote.lc', { mode: 'token', fetch: fetch });
const token: string | null = nodeRemote.token();
async function nodeUse(): Promise<number> {
  const quote = await nodeRemote.call<{ total: number }>('quoteFor', 250, 'gold');
  return quote.total;
}
const sure = BeyondRemote.connect('https://example.org/remote.lc', { retries: 3, retryCalls: null });
const key: string = BeyondRemote.newKey();
void [token, nodeUse, sure, key];
// @ts-expect-error a connection's mode cannot be set
nodeRemote.mode = 'cookie';
