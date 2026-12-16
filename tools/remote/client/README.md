# beyond-remote: the client for web pages

Calls the handlers a Beyond Remote server exposes (OXT-Beyond's private
back ends). One file with no dependencies, under the MIT licence so
that it can go into a page or an app under any licence.

| File | For |
| --- | --- |
| `beyond-remote.js` | a page that loads it with a `<script>` element (the global `BeyondRemote`), and `require()` |
| `beyond-remote.mjs` | `import`: the same code as an ES module, made from the file above |
| `beyond-remote.d.ts`, `beyond-remote.d.mts` | the TypeScript types of the two |
| `package.json` | what a bundler reads when this folder is a dependency |

## In a page

```html
<script src="beyond-remote.js"></script>
<script>
  const remote = BeyondRemote.connect('remote.lc');
  remote.call('quoteFor', 250, 'gold').then(function (quote) {
    document.querySelector('#total').textContent = quote.total;
  }).catch(function (error) {
    document.querySelector('#status').textContent = error.message;
  });
</script>
```

## As a module

Copy this folder into your project (or name it as a dependency by its
path) and import what you use:

```js
import { connect, RemoteError } from './beyond-remote/beyond-remote.mjs';

const remote = connect('/remote.lc');
try {
  const quote = await remote.call('quoteFor', 250, 'gold');
} catch (error) {
  if (error instanceof RemoteError && error.code === 'sign_in') showSignIn();
}
```

In TypeScript a call can say what it resolves with:

```ts
const quote = await remote.call<{ total: number }>('quoteFor', 250, 'gold');
```

## A call

`remote.call(name, p1, p2, ...)` sends the parameters in order (eight at
most) and resolves with what the handler returned. `remote.callWith(name,
value)` sends one value. `remote.hello()` resolves with `{ protocol,
user }`: who is signed in, or `""`.

A call that fails rejects with a `RemoteError`. Its `code` says what
went wrong, its `message` is a sentence fit to show a user, and its
`status` is the HTTP status (0 when there was no answer):

| `code` | What happened |
| --- | --- |
| `sign_in` | the handler is for signed-in users, and nobody is |
| `forbidden` | the user has not the role the handler asks for |
| `no_such_call` | the server exposes no handler of the name |
| `bad_params` | the parameters are not what the handler takes |
| `too_many` | too many calls or tries; try again later |
| `internal` | the server's script failed; `ref` is the reference in its log |
| `network` | no answer: the server could not be reached, or the call ran out of time |
| `redirect` | token mode: the address answers with a redirect |
| `bad_answer` | the answer is not a Beyond Remote server's |
| `once_mismatch`, `once_running`, `once_unfinished`, `once_done` | a call under a key: see below |
| `not_run` | one of several calls, behind one that signed someone in or out |
| anything else | a code of the application's own (`remoteFail`) |

A call waits 30 seconds for its answer (`timeout`, in milliseconds, in
the options of `connect`).

## Sending a call again, and calls that must not happen twice

A call that got no answer may have been carried out: the answer was
lost on the way back. By default it is not sent again. With `retries`
it is, after a pause that doubles each time:

```js
const remote = BeyondRemote.connect('/remote.lc', { retries: 2, retryWait: 500 });
```

Every call that may be sent again goes under a key, a random text the
connection makes and sends the same each time. A handler that the
server's page names with `remoteOnce` runs once for a key and gives
the later tries the first one's answer, so an order is not placed
twice. A handler it does not name runs each time it is called: where
that does harm, name the calls that may be sent again
(`retryCalls: ['quoteFor', 'priceLadder']`) and leave the others out.

A key of your own is for a try that outlives the connection's: the
user presses the button again, or the page was loaded anew.

```js
const key = BeyondRemote.newKey();                    // kept with the order until its answer is in
const receipt = await remote.callOnce(key, 'placeOrder', order);
```

| `code` | What happened |
| --- | --- |
| `once_mismatch` | the key came before, with another call or other parameters |
| `once_running` | the first call with the key is still being worked on (asked again while retries are left) |
| `once_unfinished` | the first call never answered: whether it was carried out is not known, and nothing is run again |
| `once_done` | the call was carried out and its answer was not kept (it signed someone in or out, or was very long) |

## Several calls in one request

```js
const [account, quotes] = await remote.batch([
  ['account'],
  ['savedQuotes', 10],
  { call: 'placeOrder', params: [order], once: key }
]);
if (account.status === 'fulfilled') show(account.value);
else say(account.reason.message);                     // a RemoteError
```

`batch` resolves with one entry for each call, in their order, as
`Promise.allSettled` gives them: `{ status: 'fulfilled', value }` or
`{ status: 'rejected', reason }`. The server runs the calls one after
another, each as it would run alone, and one that fails holds up none
of the others. `batch` rejects only when the request as a whole got no
answer or was refused: more calls than the server's page takes (ten
unless it says otherwise), or a server from before there were such
requests.

After a call that signs someone in or out, the calls behind it are not
run (`not_run`): send a sign-in by itself. With `retries`, a request
that got no answer is sent again when every call in it may be.

## Signing in: a cookie, or a token

**By default the browser keeps the sign-in**, as a session cookie no
script can read. That is the right way for a page that the server's own
site serves, and nothing needs to be set for it.

**Token mode** is for where a cookie does not serve: a page of another
site (browsers keep fewer and fewer cookies for those), a browser
extension, a worker, node. A sign-in then gives a token, which the
connection keeps and sends with each call, and no cookie is sent or
kept:

```js
const remote = BeyondRemote.connect('https://api.example.org/remote.lc', {
  mode: 'token',
  token: sessionStorage.getItem('signIn'),            // one kept from before, or null
  onToken: function (token) {                         // the new one, or null once it is over
    if (token) sessionStorage.setItem('signIn', token);
    else sessionStorage.removeItem('signIn');
  }
});
await remote.call('signIn', name, password);          // the server's answer brings the token
```

`remote.token()` is the token now, and `remote.setToken(token)` gives
one back or, with `null`, forgets it. A page of another site must be
listed by the server (`remoteSetOption "allowedOrigins", ...`).

- **A token is the sign-in.** Whatever script can read it is signed in
  as its user, so keep it where you would keep a password, and prefer
  the cookie on a page of the server's own site.
- **It is never sent on.** In token mode a call to an address that
  answers with a redirect fails with the code `redirect`: connect to
  the address itself.
- **A token the server no longer knows is forgotten**: after a call
  answered `sign_in`, `onToken` is called with `null`.
- **It lasts thirty days** unless the server says otherwise
  (`tokenLifetime`, `tokenRenew`).

## Files

`BeyondRemote.fileParam(file)` resolves with the parameter to send for
a `File`, a `Blob`, an `ArrayBuffer` or a `Uint8Array`.
`BeyondRemote.fileBytes(answer)` and `BeyondRemote.fileBlob(answer)`
read a file a handler gave back with `remoteFileAnswer`. Show a picture
as a picture and offer anything else as a download; never put a file
into the page as HTML.

`remote.upload(name, params, options)` calls a handler with a file
among its parameters (a `File`, a `Blob`, an `ArrayBuffer` or a
`Uint8Array`, one of them), which goes as it is after the call and not
as base64 text inside it: a third fewer bytes, less work for the server,
and word of how far it has come. `options.onProgress(sent, total)` is
told as it goes in a browser (in cookie mode, through `XMLHttpRequest`)
and once, when it has gone, elsewhere; `options.signal` stops it (the
code is then `aborted`); `options.once` is a key as `callOnce` takes
one. A server from before uploads is sent the file inside the call;
there a signal stops it only until the call is sent.

```js
const photo = await remote.upload('addPhoto', ['holiday', input.files[0]], {
  onProgress: (sent, total) => { bar.value = sent / total; }
});
```

`remote.linkUrl(link)` gives the address of a link to a file, which a
handler made with `remoteFileLink` and a call brought: for the `src` of
an `<img>` or a `<video>` and the `href` of a download, where a call
cannot go. The address is the link beside the server's own; a text that
is no such link throws a `TypeError`, so what a server answers is never
made into an address of somewhere else. Whoever has the address has the
file until the link runs out.

```js
image.src = remote.linkUrl(await remote.call('portraitLink'));
```

## Screens the server describes: beyond-screens.js

`beyond-screens.js` beside this file is the screen player for a web
page: it draws the screens a server describes (tools/remote/README.md,
"Screens the server describes") and sends back what the user entered,
under the stack player's rules. It needs this client and nothing else;
`beyond-screens.css` is its look, which a page may leave out.

```html
<link rel="stylesheet" href="beyond-screens.css">
<div id="app"></div>
<script src="beyond-remote.js"></script>
<script src="beyond-screens.js"></script>
<script>
  const player = BeyondScreens.play(document.getElementById('app'),
                                    BeyondRemote.connect('remote.lc'), 'screenStart');
</script>
```

`play(element, remote, start, options)` asks the handler `start` for
the first screen and draws it inside `element`. `options.title` is
`'heading'` (the screen's title over it, the default), `'document'`
(the page's title) or `'none'`; `options.onShow(player)` is called after
each answer. The player it gives back has `ask(call, values)`,
`show(screen)`, `press(name)`, `value(name)`, `values()`, `controls()`,
`problem(screen)`, `status()` and `close()`.
`BeyondScreens.problem(screen)` is empty for a screen it shows, and
says why for one it refuses.

No text of the server's becomes HTML, a script, a style or an address:
keep it so. It sets only the attributes written out in it, and a test
holds it to that list.

## Changing it

`beyond-remote.mjs` is made from `beyond-remote.js`
(`python3 tools/remote/remote_kit.py module`), and a test holds the two
together. Keep the file free of anything of OXT-Beyond's engine, web
engine or IDE: it is MIT so that it can go anywhere.
