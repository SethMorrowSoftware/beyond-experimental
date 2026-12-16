# beyond_remote: the client for Python programs

Calls the handlers a Beyond Remote server exposes (OXT-Beyond's private
back ends) from a Python program: a script, a job, another server, a
notebook. One file, Python 3.8 or later and nothing outside its
standard library, under the MIT licence so that it can go into a
program under any licence. It speaks the protocol of the kit's
README ("The protocol"), as `beyond-remote.js` does in a page.

Copy `beyond_remote.py` beside your program, or anywhere on its path.

```python
import beyond_remote

remote = beyond_remote.connect('https://quotes.example.org/remote.lc')
quote = remote.call('quoteFor', 250, 'gold')
print(quote['total'])
```

## Calls and their errors

`call(name, p1, p2...)` returns what the handler returned: a JSON value
as Python reads one (a dict, a list, a str, a number, True, False or
None). `call_with(name, value)` sends one value as the parameters: a
dict for a handler that takes named fields, and a list as one
parameter.

A call that fails raises `beyond_remote.RemoteError`:

| Attribute | |
| --- | --- |
| `code` | what went wrong: `sign_in`, `no_such_call`, `bad_params`, `too_many`, a code of the application's own (`sold_out`), `network` when there was no answer, `redirect`, `bad_answer` |
| `message` | words for a person; `str(error)` is the same |
| `status` | the HTTP status, 0 when there was no answer |
| `ref` | for `internal` (a script error): the reference the server wrote in its log beside what happened |
| `retry_after` | seconds, when the server said to wait (`too_many`, `once_running`) |

```python
try:
    remote.call('placeOrder', basket)
except beyond_remote.RemoteError as error:
    if error.code == 'sold_out':
        print(error.message)
    else:
        raise
```

A setting or a parameter that cannot be sent (a key of the wrong form,
an upload with no file) raises `ValueError` or `TypeError` before
anything goes.

## Signing in

**Cookie mode** (the default) keeps the session cookie in the
connection, as a browser would, with the session's token. Give
`cookies=` a `http.cookiejar.CookieJar` to share one session between
connections, or a `MozillaCookieJar` to keep it between runs:

```python
jar = http.cookiejar.MozillaCookieJar('session.txt')
if os.path.exists('session.txt'):
    jar.load(ignore_discard=True)       # a session cookie has no end date of its own
remote = beyond_remote.connect(url, cookies=jar)
if remote.hello()['user'] == '':
    remote.call('signIn', name, password)
    jar.save(ignore_discard=True)
```

**Token mode** keeps no cookie: a sign-in's answer brings a token,
which the connection keeps and sends with each call. `token()` gives
it, to keep for the next run, and `token=` or `set_token()` gives it
back. `on_token` is told whenever it changes: the new one after a
sign-in, `None` once the server no longer knows it (after a sign-out,
or when it ran out). A token is the sign-in: keep it as you would a
password.

```python
remote = beyond_remote.connect(url, mode='token', token=saved, on_token=save_somewhere)
```

**A key for programs** (`brk_...`), which a user made on the server
("Keys for programs" in the kit's README), makes every call that
user's, with nobody signing in. Keep it out of the program's text: in
its settings or an environment variable.

```python
remote = beyond_remote.connect(url, key=os.environ['QUOTES_KEY'])
```

## Calls that must not happen twice

A call that got no answer may still have been carried out. A
connection made with `retries=` sends such a call again, under a key
that is the same each time, so that a handler the page names with
`remoteOnce` runs once however often it arrives (any other may run
again). `retry_wait` is the seconds before the first new try (doubled
after each), `retry_calls` the names of the calls that may be sent
again (all, when it is not given), and `timeout` the seconds before a
call is given up (30).

```python
remote = beyond_remote.connect(url, retries=3, retry_calls='placeOrder,quoteFor')
key = beyond_remote.new_key()          # one for what the user means to do
order = remote.call_once(key, 'placeOrder', basket)
```

`call_once(key, name, ...)` sends a key of the program's own: the same
key with the same call is answered as it was the first time, and a new
try after a refusal takes a new key.

## Several calls in one request

```python
quote, ladder, saved = remote.batch([('quoteFor', 250, 'gold'), ('priceLadder',), ('savedQuotes', 10)])
```

`batch` takes a list of `(name, p1, p2...)` or `{'call': name, 'params':
[...], 'once': key}` and returns, in the same order, each call's value
or the `RemoteError` it was refused with: test each with
`isinstance(value, beyond_remote.RemoteError)`. It raises only when the
request as a whole got no answer or was refused. After a call that
signs someone in or out the server runs none of the rest (`not_run`):
sign in by itself.

## Files

```python
with open('beach.jpg', 'rb') as f:
    remote.upload('addPhoto', ['holiday', f], on_progress=lambda sent, total: print(sent, total))
```

`upload(name, params)` sends one file among the parameters (bytes, a
bytearray, or a file opened in binary mode, from where it was read to)
as it is, not as text inside the call. `on_progress(sent, total)` is
told after each piece; what it raises stops the file where it is, and
`upload` raises it. `once=` is a key as `call_once` takes one. A server
from before uploads is sent the file the old way, inside the call.

`file_param(data)` is a file as the base64 text a handler of a server
from before uploads takes; `file_bytes(answer)` the bytes of a file a
handler gave back with `remoteFileAnswer` (`answer['name']`,
`answer['type']` beside them). `link_url(link)` is the address of a
link a handler made with `remoteFileLink`, beside the server's page and
never elsewhere: fetch it with anything, as a browser would.

## What it does not do

- It follows no redirect: a call's body and its headers, a token among
  them, would go to wherever it led. Connect to the address the server
  is at (`https://`, not an `http://` that sends you on).
- Threads may share a connection: each call is a request of its own,
  and a late answer never undoes a sign-in that came before it.
- `https://` checks the server's certificate. For a server of your own
  with a certificate of your own, give `context=` an `ssl.SSLContext`
  that trusts it.

The kit's check runs this client against a real server
(`tools/ci/remote-check/client-test.py`, by `remote_check.py`).
