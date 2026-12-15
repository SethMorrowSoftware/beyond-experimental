// Beyond Remote: the types of the web client as a module uses them.
// Compiled and never run (tools/ci/remote_check.py, when tsc is there):
// every line must be taken, and each line under @ts-expect-error refused.
import { connect, RemoteError, fileParam, fileBytes, fileBlob, newKey, protocol } from '../../../remote/client/beyond-remote.mjs';
import type { BatchCall, BatchResult, Connection, ConnectOptions, FileAnswer, Hello, Mode, UploadOptions } from '../../../remote/client/beyond-remote.mjs';
import whole from '../../../remote/client/beyond-remote.mjs';

const options: ConnectOptions = { mode: 'token', token: null, onToken: (token: string | null) => { void token; }, timeout: 5000 };
const remote: Connection = connect('https://example.org/remote.lc', options);
const mode: Mode = remote.mode;
const kept: string | null = remote.token();
remote.setToken(kept);
remote.setToken(null);

async function use(): Promise<void> {
  const hello: Hello = await remote.hello();
  const user: string = hello.user;
  const quote = await remote.call<{ total: number }>('quoteFor', 250, 'gold');
  const total: number = quote.total;
  const anything = await remote.call('anything');
  const one = await remote.callWith<string>('greet', { name: 'ada' });
  const length: number = one.length;
  try {
    await remote.call('signedIn');
  } catch (error) {
    if (error instanceof RemoteError) {
      const code: string = error.code;
      const status: number = error.status;
      const ref: string | undefined = error.ref;
      void [code, status, ref];
    }
  }
  const sent: string = await fileParam(new Uint8Array(3));
  const answer: FileAnswer = await remote.call<FileAnswer>('portrait');
  const bytes: Uint8Array = fileBytes(answer);
  const blob: Blob = fileBlob(answer);
  // a call under a key, and several calls in one request
  const key: string = newKey();
  const order = await remote.callOnce<{ number: string }>(key, 'placeOrder', 'tea', 2);
  const number: string = order.number;
  const list: BatchCall[] = [['quoteFor', 250, 'gold'], ['priceLadder'], { call: 'placeOrder', params: ['tea', 2], once: key }];
  const outcomes: BatchResult[] = await remote.batch(list);
  const direct = await remote.batch([['quoteFor', 250, 'gold'], { call: 'priceLadder' }]);
  for (const outcome of outcomes.concat(direct)) {
    if (outcome.status === 'fulfilled') {
      void outcome.value;
    } else {
      const why: string = outcome.reason.code;
      void why;
    }
  }
  const settled: PromiseSettledResult<unknown>[] = outcomes;
  // a file sent as it is, told as it goes, and stopped
  const stop = new AbortController();
  const how: UploadOptions = { onProgress: (sent: number, total: number) => { void (sent / total); }, signal: stop.signal, once: key };
  const photo = await remote.upload<{ size: number }>('addPhoto', ['holiday', new Blob(['x'])], how);
  const size: number = photo.size;
  await remote.upload('addPhoto', [new Uint8Array(3)]);
  await remote.upload('addPhoto', ['x', new ArrayBuffer(3)], {});
  void size;
  void [user, total, anything, length, sent, bytes, blob, number, settled];
}

const again: Connection = connect('https://example.org/remote.lc', { retries: 2, retryWait: 250, retryCalls: ['quoteFor', 'priceLadder'] });
const named: Connection = connect('https://example.org/remote.lc', { retries: 1, retryCalls: 'quoteFor,priceLadder' });
void [again, named];

const same: typeof connect = whole.connect;
const version: number = protocol + whole.protocol;
const made: RemoteError = RemoteError('network', 'no answer', 0);
void [use, mode, same, version, made];

// @ts-expect-error a mode is 'cookie' or 'token'
connect('x', { mode: 'tokens' });
// @ts-expect-error a token is a text or null
remote.setToken(12);
// @ts-expect-error a link is a text
remote.linkUrl({ link: 'remote.lc?l=1' });
// @ts-expect-error an address is a text, not a promise of one
const linked: Promise<string> = remote.linkUrl('remote.lc?l=1');
void linked;
// @ts-expect-error the address is a text
connect(new URL('https://example.org/remote.lc'));
// @ts-expect-error a file is bytes, never a text
fileParam('some text');
// @ts-expect-error there is no such member
remote.signIn('ada', 'password');
// @ts-expect-error a key is a text
remote.callOnce(12, 'placeOrder');
// @ts-expect-error a batch is a list of calls
remote.batch('quoteFor');
// @ts-expect-error a call of a batch starts with its name
remote.batch([[250, 'gold']]);
// @ts-expect-error retries is a number
connect('x', { retries: 'twice' });
// @ts-expect-error an upload's parameters are a list
remote.upload('addPhoto', new Blob(['x']));
// @ts-expect-error onProgress is told numbers
remote.upload('addPhoto', [new Blob(['x'])], { onProgress: (sent: string) => sent });
// @ts-expect-error there is no such option
remote.upload('addPhoto', [new Blob(['x'])], { timeout: 10 });
// @ts-expect-error a fulfilled call has no reason
((outcome: BatchResult) => outcome.status === 'fulfilled' && outcome.reason)({ status: 'fulfilled', value: 1 });
