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
| anything else | a code of the application's own (`remoteFail`) |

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

## Changing it

`beyond-remote.mjs` is made from `beyond-remote.js`
(`python3 tools/remote/remote_kit.py module`), and a test holds the two
together. Keep the file free of anything of OXT-Beyond's engine, web
engine or IDE: it is MIT so that it can go anywhere.
