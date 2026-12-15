// Beyond Remote: the types of the web client as a module uses them.
// Compiled and never run (tools/ci/remote_check.py, when tsc is there):
// every line must be taken, and each line under @ts-expect-error refused.
import { connect, RemoteError, fileParam, fileBytes, fileBlob, protocol } from '../../../remote/client/beyond-remote.mjs';
import type { Connection, ConnectOptions, FileAnswer, Hello, Mode } from '../../../remote/client/beyond-remote.mjs';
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
  void [user, total, anything, length, sent, bytes, blob];
}

const same: typeof connect = whole.connect;
const version: number = protocol + whole.protocol;
const made: RemoteError = RemoteError('network', 'no answer', 0);
void [use, mode, same, version, made];

// @ts-expect-error a mode is 'cookie' or 'token'
connect('x', { mode: 'tokens' });
// @ts-expect-error a token is a text or null
remote.setToken(12);
// @ts-expect-error the address is a text
connect(new URL('https://example.org/remote.lc'));
// @ts-expect-error a file is bytes, never a text
fileParam('some text');
// @ts-expect-error there is no such member
remote.signIn('ada', 'password');
