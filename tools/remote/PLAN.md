# Beyond Remote: implementation plan

Written 2026-12-10. The idea and the licence analysis are in the
project's files, `private-server-apps/private-logic-on-the-server.md`;
this is how it gets built and what must be true before any of it leaves
the experimental repository.

## The rule for this work

All of it stays on the branch `claude/project-thread-oueq2n` of
`beyond-experimental`, in a draft pull request marked **do not merge**.
It goes to the experimental repository's main branch, and later to
OXT-Beyond, only when seth says so after the gates in "Before it may
merge" below are met. Every phase is additive: no engine, IDE or
library behaviour changes for a stack or server page that does not use
the kit.

## Where things stand

| Phase | What | State |
| --- | --- | --- |
| 1 | Protocol, server library, the two clients, sample, try-out server, checks | **Built on the branch; checked on Linux with 0.2.9's engines** |
| 2a | Hardening: rate limits, web server settings with an Apache leg in the check, fuzzing, calls at the same moment | **Built on the branch; checked on Linux with 0.2.9's engines, bar the calls at the same moment (below)** |
| 2b | Hardening: token sign-in for apps, password helpers, audit file | **Built on the branch; checked on Linux with 0.2.9's engines** |
| 2c | A new session id at sign-in (may need an opt-in engine addition; ask first), counting per user, nginx run by the check, the fuzz under Valgrind | Not started |
| 3 | Stack clients on every platform: asynchronous calls, HTML5 and Android runs, a sample stack | Not started |
| 4 | Deployment tooling and the leak guard in the Standalone Builder | Not started |
| 5 | A server that stays running (no process per call) | Not started |
| 6 | Guide, dictionary entries, lesson; the lawyer's review; where the MIT client lives | Not started |
| 7 | Server-driven screens (research) | Not started; waits for the lawyer |

## Phase 1: the core (built)

- `server/beyond-remote-server.livecodescript`: `remoteApp`,
  `remoteExpose`, `remoteSetOption`, `remoteServe` for the page;
  `remoteSignIn`, `remoteSignOut`, `remoteUser`, `remoteFail`,
  `remoteResultShape` for application handlers. The promises it keeps
  are listed in README.md.
- `client/beyond-remote.js` (MIT): `connect`, `call`, `callWith`,
  `hello`, `RemoteError`.
- `client/beyond-remote-client.livecodescript`: `remoteConnect`,
  `remoteCall`, `remoteCallWith`, `remoteHello`, `remoteError`,
  `remoteErrorMessage`, `remoteErrorInfo`. Keeps the session cookie
  itself through libURL's answer headers.
- `sample/quote`: a price quote whose formula is only on the server, a
  sign-in and a signed-in call, with a plain web page as front end.
- `remote_kit.py`: `make` lays the sample deployment out, `serve` runs
  it on the loopback.
- Tests: `tools/ci/remote_check.py` (in the Linux build after the
  server check) and `tools/ci/tests/test_remote_kit.py`.

What was run, and where (the honesty note): on 2026-12-10, in a Linux
x86_64 container, `remote_check.py` passed all of its checks with the
**0.2.9 release's** server engine and standalone engine, with node 22
for the JavaScript client. Not yet run: the experimental branch's own
engines (the pull request's build does that), Apache or nginx in front
(the try-out server stands in), Windows and macOS, a real browser, the
web engine, Android.

What phase 2a added, and where it was run (2026-12-10, the same
container, Apache 2.4.58 installed): `remote_check.py --apache yes`
passed 219 of its 223 checks with the 0.2.9 release's engines. The four
that failed are the two "together" checks (eight calls of one session at
the same moment), on the try-out server and through Apache: with 0.2.9
the calls wait for each other until the web server gives up. That is the
fault OXT-Beyond's #720 fixed in the engine ("two requests of one
session at once no longer hang"), which 0.2.9 does not have and this
branch does; INFERRED, not observed, until the pull request's Linux
build runs the check with its own engine. If it fails there too, the
fault is here.

Phase 2b (the same day): tokens, the password helpers (PBKDF2 against
RFC 7914's vectors) and the audit file, with 24 checks by hand and six
through the xTalk client; 251 of 253 pass with 0.2.9's engines, the two
left being "together" on the try-out server. Those two checks passed in
one run of four and failed in three: with 0.2.9 the outcome depends on
which call gets to the session first, as a hang between two requests
would.

**Seen with this branch's own engines** (2026-12-10, run 48652617415, a
Linux-only dispatch of commit 124c7697, which is phase 2a): the "Beyond
Remote check" step passed 223 of 223 on linux-x86_64 and on linux-arm64,
the "together" checks among them on the try-out server and through
Apache, with node and the build's standalone engine for the clients. So
the hang with 0.2.9 was the engine's, as inferred. Phase 2b's checks
have run with 0.2.9's engines only.

**A finding outside the kit.** The Apache leg showed that the settings
OXT-Beyond Server's README gives (`Require all granted` on the folder of
the engine) let anybody read any file of the site through the engine's
own address: `/livecode-cgi/livecode-community-server/some/file` makes
the engine run `some/file` as a page, and a file that is no page is
printed as it is, whatever `FilesMatch`, `.htaccess` or password rules
the site has for it. The kit's `apache-site.conf` closes it with
`Require env REDIRECT_STATUS` (observed: 200 with the file before, 403
after, pages still served). The server zip's README and `server_check.py`
are not changed by this branch; that is a fix for OXT-Beyond itself, to
be decided by seth.

Known limits of phase 1, each taken up below:

- A call is one CGI process: about a process start per call, and
  nothing kept in memory between calls.
- The engine reads the whole request body before the library can refuse
  its length; the web server's own limit (`LimitRequestBody`,
  `client_max_body_size`, in the kit's settings) is the real one.
- The nginx settings have not been run by anything.
- The stack client is synchronous, and has run on the desktop engine
  only.
- Handlers take at most eight parameters.

## Phase 2: hardening

1. **Rate limits** (built): per address, for all calls (`rateLimit`,
   600 a minute until set) and tighter for chosen handlers
   (`remoteLimit "signIn", 5, 300`), answered 429 with `Retry-After`.
   The counts are files in `private/state/rate`, a byte longer for each
   call, named by a digest; never in a shared temporary folder. Still
   to do: counting per signed-in user as well as per address.
2. **Web server settings in the kit** (built for Apache, sketched for
   nginx): the `.lc` handler, the engine reachable through a page only,
   scripts and dot files denied, the body limit, `private/` never
   named. `remote_check.py --apache` runs its checks through an Apache
   set up with the kit's own file. Still to do: run the nginx file
   (nginx and fcgiwrap in the check), a Caddy front for HTTPS, and
   `X-Forwarded-Proto` taken only from a proxy that is named.
3. **Sign-in for apps that are not browsers** (built): a random token
   in the `X-Beyond-Token` header in place of the cookie, kept on the
   server as its SHA-256 with the user and when it runs out, so it can
   be ended at sign-out and nobody who reads the state folder learns
   one. (Not `Authorization`: Apache does not pass that header to a CGI
   program.) Still to do: renewal before a token runs out, and "sign
   out everywhere".
4. **Password helpers** (built): `remotePasswordHash` and
   `remotePasswordMatches`, salted PBKDF2-HMAC-SHA256 at 600000 rounds
   in script over the engine's `messageDigest` (about 1.7 seconds a
   password on the test machine, which is why a sign-in should carry a
   `remoteLimit`). Argon2 through SodiumXT, once the server zip carries
   it, would be better; the stored text names its scheme so that it
   can change.
5. **A new session id at sign-in**, when the engine can give one
   without losing the session (may need a small, opt-in engine
   addition; ask first).
6. **An audit line per request** (built): time, address, call, user,
   status, milliseconds, to the `auditFile`, off by default.
7. **The session cookie's name** (built): read from the engine.
8. **Fuzzing** (built): `remote_check.py --fuzz N` sends broken and
   deeply nested JSON, huge numbers, odd Unicode, long values and wrong
   headers from a seed. The engine must end every request normally and
   only a call of an exposed handler may be answered ok. Still to do:
   the same under Valgrind, as the server check's memcheck does.
9. **Calls at the same moment** (built, not yet seen passing): eight
   calls of one session at once must all be answered.

## Phase 3: stack clients everywhere

1. **Asynchronous calls**: `remoteCallAsync pName, pParams, pMessage,
   pTarget`, over `load URL`-style callbacks or curlxt where it is
   there, so a stack's window does not wait.
2. **HTML5**: run the stack client in a web standalone served from the
   kit's site (the browser keeps the cookie); a Playwright check like
   `web_check.py`'s. Find out what the web engine's `post` does with
   the httpHeaders and with error answers, and adapt.
3. **Android**: the same on the emulator job.
4. **A sample stack** for the quote application, script-only so that it
   can be read, shown beside the web page: three front ends, one
   private back end.
5. **Make the client a built-in script library** (Standalone Settings'
   list, dictionary entry) only at this point, once its names are
   settled: adding a library touches the package layout, the gyp list
   and the dictionary gates, and its handler names become ones a legacy
   stack could meet. Check the names against the legacy corpus first.

## Phase 4: deployment and the leak guard

1. **"Server only" mark**: a custom property on a stack, or a
   `-- server only` first comment in a script-only stack file.
2. **The Standalone Builder refuses** to include a marked stack or
   file, or a stack that `start using`s one by path, in any client
   build, and says which file and why. Tests with a stack that tries.
   This is the feature that keeps code private in daily use; it must
   fail closed.
3. **Deploy to Server** in the IDE (and `remote_kit.py deploy` for the
   command line): gathers the marked scripts into `private/`, writes
   `remote.lc` from a list of exposed handlers the developer ticks,
   adds the web server settings and a Dockerfile, and checks the result
   as `remote_check.py` checks the sample (nothing in `site/` holds a
   line of a marked script).
4. **A check command** a developer runs against their live site:
   fetches every static file and the common wrong paths and reports
   anything that looks like their script.

## Phase 5: a server that stays running

CGI starts the engine for every call. For busy or stateful
applications:

- Measure first: calls per second and time per call for the sample
  under CGI, on a small VPS, so the need is a number.
- Option A: harden the `httpd` script library (request limits,
  timeouts, slow-client handling, header parsing audited) and run a
  headless engine behind Caddy or nginx. No engine change.
- Option B: FastCGI in the server engine. An engine change, opt-in,
  with the server check extended; ask before starting.
- Either way the server library gets a second entry (`remoteServeLoop`)
  with per-request state cleared between calls, and a check that one
  call's session and variables never show in the next.

## Phase 6: documents and review

1. A guide, "Private back ends and the GPL", in the guides and the
   lessons, with the checklist of what may be closed and what must be
   published. Published only after a lawyer has read it.
2. Dictionary entries for every public handler.
3. The questions for the lawyer (from the exploration write-up): scripts
   sent to an engine as data; a GPL client and a closed server as one
   work; on-premises sales and managed hosting; GPL clients in app
   stores; the MIT client's provenance; the guide's wording.
4. Where `beyond-remote.js` lives for release: the xTalk Suite (MIT
   already) is the proposal, with the kit taking a pinned copy, so that
   an MIT file is not published from a GPL repository's tree.
5. The externals page rule: if any part becomes an extension, it is
   published for HyperXTalk and LiveCode Community users too. The server
   library needs only `the sessionStrictMode` family, which those
   engines lack; say so plainly, and offer the public-call subset there
   if it is wanted.

## Phase 7: server-driven screens (research)

A generic, open player that draws what the server describes as data, so
that a developer distributes nothing at all. Not started until the
lawyer has answered the first question above. If it goes ahead: a
declarative screen description with no script in it, a player that is
the same for every application, and events sent back as calls.

## Before it may merge

To the experimental repository's main branch:

- [x] `remote_check.py` green in a Linux build of the branch, with that
      build's own engines (phase 2a: 2026-12-10, x86_64 and arm64).
      Again for phase 2b and whatever follows, before merging.
- [ ] The same on Windows and macOS (the check is plain Python; it
      needs a step in those two workflows).
- [x] An Apache leg (2026-12-10).
- [ ] An nginx leg.
- [x] Phase 2's rate limits and fuzzing (2026-12-10, with 0.2.9's
      engine).
- [x] The calls-at-the-same-moment checks seen passing with this
      branch's engine (2026-12-10).
- [ ] The sample tried by hand in Chrome, Firefox and Safari.
- [ ] A security review of the server library by someone who did not
      write it (`/security-review` at least; a person if one offers).
- [ ] seth has tried it on his own server and says so.

To OXT-Beyond (a release), all of the above and:

- [ ] Phases 3 and 4 (a private back end is not usable by most
      developers without the leak guard and deployment).
- [ ] The lawyer's read of the guide and of the six questions.
- [ ] The full legacy comparison CONTRIBUTING.md asks for, for anything
      that by then touches the IDE or the Standalone Builder.
- [ ] A period as "experimental" in a developer preview, with the forum
      asked to attack the sample.

## Next step

The check's step in the Windows and macOS builds, then phase 3 (stack
clients on every platform) and phase 4 (deployment and the leak guard).
A Linux-only dispatch of the branch runs the check with the branch's
own engines without touching the Mac queue.
