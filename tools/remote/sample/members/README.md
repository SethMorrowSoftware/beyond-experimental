# Members' Club: the Beyond Remote showcase

**Experimental.** Beyond Remote is in OXT-Beyond's experimental builds
only. Names and files may still change.

One small web application that shows what a private back end does, from
start to finish, in about ten minutes. Its rules, its price and its keys
are in a script that runs on OXT-Beyond Server and is never sent to the
browser. The page only calls the handlers the server names.

| What it shows | Where it is |
| --- | --- |
| Accounts: join, sign in, sign out; passwords kept as hashes; wrong ones counted | `signUp`, `signIn`, `signOut` |
| The first member becomes the admin | `signUp` |
| Two-step sign-in with any authenticator app, and recovery codes | `twoStepBegin`, `twoStepConfirm`, `twoStepOff`, `signIn` |
| An email address confirmed by a mailed code | `setEmail`, `confirmEmail` |
| A forgotten password, set again by a mailed code | `forgot`, `resetPassword` |
| Each member's own data, which no other member can reach | `notes`, `addNote`, `deleteNote` (`remoteMine`) |
| A rule the browser cannot change: 3 notes free, 100 for Pro | `addNote` |
| Roles: calls only a Pro member or an admin can make | `remote.lc`: `role:pro`, `role:admin` |
| Pro bought at Stripe Checkout; a signed webhook, not the browser, says it was paid | `upgrade`, `upgradeStatus`, `paymentEvent`, `payment-hook.lc` |
| Where you are signed in, and ending one sign-in | `mySignIns`, `endSignIn` |
| An admin view: the members (never their notes) and the sales | `members`, `sales`, `setDisabled` |

The files:

```
members/
  private/members-app.livecodescript   the application: every rule, about 600 lines with comments
  site/remote.lc                       the one page clients call: who may call what, and what each call takes
  site/payment-hook.lc                 the page Stripe calls when a payment happens
  site/index.html                      the web page a member sees, with "On the wire" beside it
```

## Run it on your computer

You need Python 3, the Beyond Remote kit (in the Experimental IDE's
`Toolset/remote-kit` folder, as `OXT-Beyond-<version>-remote-kit.zip` in
each nightly's Assets, or `tools/remote` in a checkout), the
OXT-Beyond Server zip for your computer, unzipped, and the curl
extension, which the club asks Stripe with from the server (the folder
`org.openxtalk.library.curl` in an OXT-Beyond install's `Extensions`).
In the kit's folder (in a checkout, `tools/remote`, where the club is
`sample/members`):

```sh
python3 remote_kit.py deploy --app members --out ~/club \
    --with /path/to/OXT-Beyond/Extensions/org.openxtalk.library.curl
python3 remote_kit.py serve --kit ~/club --engine /path/to/oxt-beyond-server
```

Open `http://127.0.0.1:8088/`. Everything works except buying Pro, which
says it is not set up yet. Letters are not sent: each one is added to
`~/club/private/letters.txt`, where you read the codes.

### With payments, and no Stripe account

The kit has a stand-in for Stripe that makes checkouts and sends signed
webhooks as Stripe's documentation describes them. It takes no card and
moves no money. Stop `serve`, give the club two secrets of your own (any
text will do for the stand-in), serve it again, and start the stand-in
in a second terminal:

```sh
python3 remote_kit.py secret --kit ~/club --name payments-key
python3 remote_kit.py secret --kit ~/club --name payments-hook
python3 remote_kit.py serve --kit ~/club --engine /path/to/oxt-beyond-server
# in another terminal:
python3 remote_kit.py provider --kit ~/club --hook http://127.0.0.1:8088/payment-hook.lc
```

`provider` prints a `site:` line and a `provider:` line. Put both in
`~/club/private/members-settings.txt` and reload the page: Go Pro is now
a button.

## A tour, for showing it to someone

Keep **On the wire** in view: every call, its answer, and a sentence on
what the server did.

1. **Join.** Make an account. You are the admin, because you were first:
   the badge says so, and the Admin card appears. Nothing in the page
   decided that.
2. **Notes.** Add three. The fourth is refused: "A free member keeps 3
   notes." The number is in the server's script. Open the browser's
   developer tools and send `addNote` yourself: the answer is the same.
3. **Try to cheat.** Press "Ask for Pro statistics" and "Call a handler
   that is not exposed". The first is answered 403 before any of the
   club's script runs; the second, "no such call". Then try
   `/members-app.livecodescript` or `/../private/letters.txt` in the
   address bar: neither is served.
4. **Go Pro.** Press it. You land on the payment page (the stand-in, or
   Stripe's). Pay. You come back, and within a second or two you are Pro:
   the badge, a hundred notes, and Pro statistics. What made you Pro is
   the signed request the provider sent to `payment-hook.lc`. A request
   the page sends, or one with a wrong signature, is refused.
5. **Two-step sign-in.** Under "Keep your account safe", set it up with
   any authenticator app (type the key, or open the link on a phone),
   and turn it on with its code. You get ten recovery codes, once. Sign
   out and in again: the password alone is not enough now.
6. **A forgotten password.** Give an address and confirm it with the
   code from `letters.txt`. Sign out, use "Forgot password", and set a
   new one with the next code. Every other sign-in ends.
7. **Join as someone else** in a private window. They see none of the
   admin's notes, cannot list the members, and are not Pro. Back in the
   first window, the admin sees them in the list, with how many notes
   they keep but not what the notes say, and can shut them out: they are
   signed out at once.
8. **View the page's source.** It has the names of the calls and nothing
   of the rules, the price or the key.

## Put it online

- **A server.** Point the web server's document root at `site/`, never
  at the deployment's folder; the kit writes the Apache, nginx, Caddy
  and IIS settings. "The web server" in the kit's README.md says how,
  `remote_kit.py shared` is for a shared host, and `remote_kit.py probe
  https://your.site/remote.lc` looks at the result from outside.
- **Mail.** In `site/remote.lc`, take out the `mailFile` line and put an
  address of your own domain in `mailFrom`. The server's own mailer
  sends the letters; "Mail" in the README says how to send through a
  mail server instead.
- **Stripe, in test mode first.** Put your test key (`sk_test_...`) in
  `payments-key`. In Stripe's dashboard, add a webhook endpoint at the
  address of `payment-hook.lc` for the events
  `checkout.session.completed`, `checkout.session.async_payment_succeeded`,
  `checkout.session.async_payment_failed` and `checkout.session.expired`,
  and put the signing secret it shows (`whsec_...`) in `payments-hook`.
  In `members-settings.txt`, keep `site:` (your page's address), leave
  out `provider:`, and set `currency:` and `price:` (in cents) if you
  want other than 5.00 EUR. Even without the webhook reaching your
  computer, a member who comes back is made Pro: the page asks the
  server, and the server asks Stripe.

**What has been run, and what has not.** The club has been run on the
OXT-Beyond Server engine of the experimental nightly of 2026-12-16 on
Linux, against the kit's stand-in for Stripe: the kit's check
(`tools/ci/remote_check.py`, "members") makes its calls as the page
does, and the page was driven in Chromium through joining, the note
limit, paying, two-step sign-in and the admin view. It has **not** been
run against Stripe itself. Like the shop sample it is written from
Stripe's documentation of December 2026: try it in Stripe's test mode
before it takes real money.

## Where to go from here

The club uses about a third of what the server library does. The kit's
README.md and the IDE's guide "Private Back Ends" cover the rest: files
and uploads, a database, jobs by the clock, a queue, teams, signing in
with Google, Microsoft, GitHub or Apple, keys for programs, backups and
the admin screens. The other samples beside this one each show one of
those in more depth: `shop` (payments), `notes`, `stock` (a database),
`quiz`, `scores`, `keyproxy` and `contact`.
