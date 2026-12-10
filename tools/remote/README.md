# Beyond Remote (experimental)

Programs whose logic stays on the server. The application's script runs
on OXT-Beyond Server and is never given to anybody; the front end (a web
page, a stack, an app made with another tool) only calls the handlers the
server names, over HTTPS.

**Experimental.** This lives on a branch of the experimental repository
and is not in any release. Names, the protocol and the files' places may
all change. [PLAN.md](PLAN.md) says what is done, what is not, and what
must be tested before any of it goes to OXT-Beyond's main branch.

**Not legal advice.** The notes on licences below are an engineer's
reading of the GPL. PLAN.md lists what a lawyer should confirm.

## What it is

```
tools/remote/
  server/beyond-remote-server.livecodescript   the server library
  client/beyond-remote.js                      the client for web pages (MIT)
  client/beyond-remote-client.livecodescript   the client for stacks (GPL)
  sample/quote/                                a sample: site/ and private/
  webserver/                                   settings for Apache (run by the check) and nginx (a sketch)
  remote_kit.py                                lays a deployment out; serves one to try it
```

A deployment is two folders:

```
site/      what the web server serves (its document root)
  remote.lc            the one page clients call
  index.html, beyond-remote.js, ...
private/   what it must never serve
  your-app.livecodescript
  beyond-remote-server.livecodescript, jsoncodec.livecodescript
  state/               the library's counts and sessions
```

`remote.lc` is the whole public face of the application:

```
<?lc
set the errorMode to "stderr"
start using stack "../private/jsoncodec.livecodescript"
start using stack "../private/beyond-remote-server.livecodescript"

remoteApp "../private/quote-app.livecodescript"
remoteExpose "quoteFor,signIn"
remoteExpose "loyaltyQuote,signOut", "signedIn"
remoteServe
?>
```

The application script is an ordinary script-only stack. Its handlers
take parameters and return values; they never `put` to the page.

```
function quoteFor pQuantity, pFinish
   if pQuantity is not an integer then
      remoteFail "bad_quantity", "The quantity must be a whole number."
   end if
   ...
   return tQuote   -- text, a number, or an array
end quoteFor
```

A web page calls it with `beyond-remote.js`:

```js
const remote = BeyondRemote.connect('remote.lc');
const quote = await remote.call('quoteFor', 250, 'gold');
```

and a stack with the client library:

```
remoteConnect "https://example.org/remote.lc"
put remoteCall("quoteFor", 250, "gold") into tQuote
if remoteError() is not empty then answer remoteErrorMessage()
```

## Try the sample

With a server engine (the `livecode-community-server` of an OXT-Beyond
Server zip):

```sh
python3 tools/remote/remote_kit.py make --out ~/quote-kit
python3 tools/remote/remote_kit.py serve --kit ~/quote-kit --engine /path/to/livecode-community-server
```

and open the address it prints. The try-out server listens on this
computer only and is not a web server for the internet. For a real one,
set OXT-Beyond Server up as its README says and point the document root
at `site/`.

## What the server library promises

Each line has a check in `tools/ci/remote_check.py`.

- **Only named handlers can be called.** A request's handler name is
  looked up in the list `remoteExpose` made. Nothing a request sends
  reaches `do`, `value` or `send`.
- **A script error says nothing about the script.** The client gets
  "The server could not complete the call." and a reference; the error
  stack goes to the server's log (standard error, or the `logFile`
  option) under that reference. `remoteFail` is for errors the user is
  meant to read.
- **The application script must be out of the web server's reach.**
  When it is under the document root, `remoteServe` answers every call
  with an error and logs why.
- **Signed-in calls need a session and its token.** `remoteSignIn`
  marks the session; a handler exposed as `"signedIn"` then runs only
  with the session's cookie and the token the server gave (the
  `X-Beyond-CSRF` header, which both clients send by themselves).
  Sessions start in `the sessionStrictMode`, with an HttpOnly,
  SameSite=Lax cookie that is Secure over https.
- **Other sites' pages are refused** unless their origin is listed
  (`remoteSetOption "allowedOrigins", ...`).

- **An address may call so often and no more.** 600 calls a minute
  until `remoteSetOption "rateLimit", "count/seconds"` says otherwise,
  and `remoteLimit "signIn", 5, 300` for a handler that must not be
  tried often. Past that the answer is 429 with `Retry-After`. Behind a
  proxy, name the header it puts the caller's address in
  (`clientAddressHeader`), or every caller counts as the proxy.

- **A password is never kept.** `remotePasswordHash` gives the text to
  keep in its place (salted PBKDF2-HMAC-SHA256, 600000 rounds), and
  `remotePasswordMatches` checks a password against it.
- **An app that is no browser signs in for a token.** A stack that
  connects with `remoteConnect tUrl, "token"` gets a token from the
  sign-in in place of the cookie and sends it with each call
  (`remoteSignInToken()` to keep it between runs,
  `remoteSetSignInToken` to give it back). The server keeps the
  token's digest and when it runs out (`tokenLifetime`, thirty days),
  never the token.
- **An audit file, when asked for** (`auditFile`): a line for every
  request with the time, the address, the call, the user, the status
  and how long it took.

The library keeps its counts, tokens and the session files in `private/state`,
which the web server's user must be able to write to and nobody else
(`chown www-data private/state`; `remote_kit.py make` creates it with
mode 700).

What it does **not** do yet: keep anything in memory between calls
(each call is a new process), or keep your users for you (that is your
application's database). PLAN.md has the list.

## The web server

`webserver/apache-site.conf` is the settings of a site for Apache 2.4,
and the check runs through an Apache set up with that very file.
`webserver/nginx-site.conf` is a sketch nothing has run yet. Three
things matter whatever the server:

- Its document root is `site/`. `private/` is beside it, never in it.
- **The engine must be reachable through a `.lc` page only.** Named by
  its own address (`/oxt-server-cgi/livecode-community-server/any/file`)
  the engine runs any file of the site as a page and prints one that is
  no page as it is. The Apache file refuses that with
  `Require env REDIRECT_STATUS`.
- HTTPS only, and a limit on the size of a request.

## The protocol

One `POST` to the page, `Content-Type: application/json`, with the
header `X-Beyond-Remote: 1`:

```json
{"v": 1, "call": "quoteFor", "params": [250, "gold"]}
```

`params` is an array of up to eight parameters, or any other JSON value
as the one parameter. The answer:

```json
{"v": 1, "ok": true, "result": {"total": 2374.24, "each": 9.5}}
{"v": 1, "ok": false, "error": {"status": 404, "code": "no_such_call", "message": "There is no such call."}}
```

with the HTTP status of the error (400, 401, 403, 404, 405, 413, 415,
422, 429, 500), or always 200 when the request has
`X-Beyond-Remote-Errors: body` (the stack client sends it, since not
every engine gives a script the body of an error answer). An answer that
a session had a part in also carries `"csrf"`, the token for the next
call. `remote.hello` is the one call the library answers itself: it
starts the session and says who is signed in.

A client that sends `X-Beyond-Remote-Auth: token` gets no cookie: its
sign-in's answer carries `"token"`, which it sends back as
`X-Beyond-Token` with later calls, and no `X-Beyond-CSRF` is needed.

## Licences: what stays private, what does not

- The **application script** and everything else in `private/` runs on
  your server and is given to nobody. The GPL places no condition on
  running a program, and "mere interaction with a user through a
  computer network, with no transfer of a copy, is not conveying"
  (section 0). OXT-Beyond is GPL version 3, not the Affero GPL.
- **`beyond-remote.js`** is under the MIT licence so that a web page of
  any licence can include it. It holds no engine code.
- A **stack** that calls the server, built into a standalone, is
  distributed with the engine and is under the GPL like any standalone,
  with its scripts. Only what it calls stays private.
- Do **not** send stacks or scripts from the server to an engine client
  to run (`go stack URL`, `do` of downloaded text): that hands the
  script to the user, and treat it as under the GPL.
- Giving someone else the server (an "on-premises" copy of `private/`
  with the engine) is distributing it. Ask a lawyer first.
