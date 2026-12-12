---
group: deployment
---
# Private Back Ends

## Introduction

A standalone carries its scripts. Anyone who has the standalone has
them, and a password on a stack does not change that: OXT-Beyond is
free software under the GPL, and what you give out with its engine is
under the GPL too.

A script that runs on **your own server** is another matter. Nobody is
given a copy of it. Your users see a front end, a web page or a stack,
and the front end asks the server to run a handler and gets the answer
back: a price, a report, a yes or a no. How the answer was worked out
stays on the server.

**Beyond Remote** is the kit for building an application this way. It
is experimental: its names and its protocol may still change.

- The **back end** is a script-only stack of yours, run by OXT-Beyond
  Server behind a web server such as Apache or nginx.
- A **web page** calls it with `beyond-remote.js`, a small file under
  the MIT licence, so the page can be under any licence.
- A **stack** calls it with the Remote Client library, which the IDE
  loads and a standalone can include.

## What stays private, and what does not

- Everything in the deployment's `private` folder runs on your server
  and is given to nobody. The GPL places no condition on running a
  program, and using a program over a network is not being given a
  copy of it.
- A **stack** front end built into a standalone is given out with the
  engine and is under the GPL like any standalone, with its scripts.
  Only what it calls on the server stays private. Put nothing in it
  that you want kept.
- Do **not** send stacks or scripts from the server for a client's
  engine to run (`go stack URL`, `do` of downloaded text). That hands
  the script to the user.
- Giving someone else the server itself (the `private` folder with the
  engine, to run on their own machines) is giving out a copy. Ask a
  lawyer first.

This guide is not legal advice.

## The back end

The back end is an ordinary script: functions and commands. Mark it as
one that stays on the server with this line, on a line of its own:

    -- beyond-remote: server-only

The Standalone Builder refuses to build a standalone that would hold a
script with that line, as a stack file or among the Copy Files, and
names the file. A script without the line builds as it always has.

    script "QuoteApp"
    -- beyond-remote: server-only

    constant kMargin = 1.37

    function quoteFor pQuantity, pFinish
       if pQuantity is not an integer or pQuantity < 1 then
          remoteFail "bad_quantity", "The quantity must be a whole number."
       end if
       return qaPrice(pQuantity, pFinish)
    end quoteFor

    function signIn pName, pPassword
       if not myPasswordIsRight(pName, pPassword) then
          remoteFail "sign_in_failed", "That name and password do not match."
       end if
       remoteSignIn pName
       return pName
    end signIn

    private function qaPrice pQuantity, pFinish
       ...
    end qaPrice

What a handler returns goes back to the caller: a number, a text, or
an array. `remoteFail` ends the call with a code and a sentence for
the user. Any other error is written to the server's log with a
reference, and the caller is told only that the call could not be
completed, with that reference.

## The page that clients call

One small `.lc` page names the script and says which of its handlers
may be called. Nothing else in the script can be reached from outside.

    <?lc
    set the errorMode to "stderr"
    start using stack "../private/jsoncodec.livecodescript"
    start using stack "../private/beyond-remote-server.livecodescript"

    remoteApp "../private/quote-app.livecodescript"
    remoteExpose "quoteFor,signIn"
    remoteExpose "loyaltyQuote,signOut", "signedIn"
    remoteLimit "signIn", 5, 300
    remoteServe
    ?>

- `remoteExpose` with a list of names lets anyone call them. With
  `"signedIn"`, only a caller who has signed in.
- `remoteLimit` counts calls: here five tries at `signIn` in five
  minutes from one address. A call in which the back end signs the
  caller in (`remoteSignIn`) is not counted as a try. With `"user"`
  as a fourth parameter it counts for each signed-in user.
- `remoteSignIn`, `remoteSignOut` and `remoteUser()` are for the
  back end's own handlers, and `remoteSignOutEverywhere` ends every
  session and token of a user (after a password change, say). `remotePasswordHash` and
  `remotePasswordMatches` keep and check passwords without storing
  them.

## Deploy to Server

The kit is a folder: the server library, the web client, settings for
Apache and nginx, a Dockerfile, a sample, and a stack named
`ide/remote-deploy.livecodescript`. Open that stack in the IDE. It is
the **Deploy to Server** window.

It is a script-only stack, so File > Open Stack shows its script and
not its window. Open the window from the Message Box:

    go stack "/path/to/kit/ide/remote-deploy.livecodescript"

The kit's sample stack and the screen player open the same way.

1. Choose your application script. The window lists its handlers.
2. Click a handler to say who may call it: nobody, anyone, or
   signed-in users only. A new handler starts as "not callable".
3. Name the handler to limit as a sign-in, if there is one.
4. Choose an empty folder and press **Deploy**.

The folder then holds the deployment:

- `site/` is what the web server serves: the page that clients call
  and `beyond-remote.js`.
- `private/` is what it must never serve: your script, the libraries,
  and `state/`, where sessions and counts are kept. Give `state/` to
  the web server's user alone.
- `webserver/` has the settings for Apache and for nginx, and the
  Dockerfile.

The window refuses to deploy a script that lacks the server-only line,
and writes nothing when anything is wrong.

### Try it on this computer

**Try it here...** opens the Try Out window on the folder just written.
Choose the server engine (`livecode-community-server`, from the
OXT-Beyond Server zip for your computer) and press **Start**: the kit's
try-out server runs the deployment on a free port that only this
computer can reach. It needs Python 3. Then type a handler's name and
its parameters, separated by commas, and press **Call**: the answer, or
the error the server gave, shows below, and the log shows what the
server and the engine said. A handler you did not choose is refused,
as it would be on the server. **Stop**, or closing the window, ends
the server. **Open in browser** opens the site's page, when it has one.

## Calling from a stack

The Remote Client library is loaded in the IDE. For a standalone, tick
**Remote Client Library** and **JSON Codec Library** in the Inclusions pane of the
Standalone Application Settings.

    remoteConnect "https://example.org/app/remote.lc"

    put remoteCall("quoteFor", 250, "gold") into tQuote
    if remoteError() is not empty then
       answer remoteErrorMessage()
    end if

`remoteCall` waits for the answer. For a window that must stay alive
during a slow call, `remoteCallAsync` sends a message with the answer
instead:

    remoteCallAsync "quoteFor", "quoteCame", the long id of me, 250, "gold"

    on quoteCame pId, pValue, pError, pMessage
       if pError is not empty then
          put pMessage into field "status"
       else
          put pValue["total"] into field "total"
       end if
    end quoteCame

The library keeps the session, so a call to a sign-in handler signs
the stack in for the calls that follow. On a phone or a desktop,
`remoteConnect` with `"token"` as its second parameter uses a sign-in
token instead of a cookie; `remoteSignInToken()` gives it to keep
between runs, and `remoteSetSignInToken` gives it back.

Stacks open in one engine share one connection unless one names its
own: `remoteConnect tUrl, "token", "shop"` makes the connection "shop",
and `remoteUseConnection "shop"` chooses it again before that stack's
calls, so another stack calling another server does not take them.

`remoteSetTimeout 30` lets a call wait 30 seconds for a silent server
before it fails with the error `timeout`. `remoteSetRetries 2, 500,
"quoteFor"` sends a call that got no answer at all again, up to twice;
name only calls that do no harm when they run twice. Neither is set
unless you set it.

The same stack works as an HTML5 standalone, served from the same site
as the page it calls. The browser keeps the session there.

Each handler has an entry in the Dictionary, under **Remote Client
Library**.

## Calling from a web page

    <script src="beyond-remote.js"></script>
    <script>
    const remote = BeyondRemote.connect('remote.lc');
    remote.call('quoteFor', 250, 'gold').then(function (quote) {
      document.querySelector('#total').textContent = quote.total;
    }).catch(function (error) {
      document.querySelector('#status').textContent = error.message;
    });
    </script>

## An application with no front end of its own

The kit also has a **screen player**,
`client/beyond-remote-player.livecodescript`. It is one open stack,
the same for every application. Give it the address of a server's
page, and it asks the server for a screen, draws it, and sends what
the user entered back when a button is pressed. Your users then
receive nothing that is yours: the player is the whole front end.

A handler of the back end returns a screen as an array:

    function screenStart
       local tScreen
       put 1 into tScreen["screens"]
       put "Order" into tScreen["title"]
       put "field" into tScreen["controls"][1]["type"]
       put "quantity" into tScreen["controls"][1]["name"]
       put "Quantity" into tScreen["controls"][1]["label"]
       put "label" into tScreen["controls"][2]["type"]
       put "total" into tScreen["controls"][2]["name"]
       put "button" into tScreen["controls"][3]["type"]
       put "quote" into tScreen["controls"][3]["name"]
       put "Quote" into tScreen["controls"][3]["text"]
       put "screenQuote" into tScreen["controls"][3]["call"]
       return tScreen
    end screenStart

    function screenQuote pValues
       local tAnswer
       put 1 into tAnswer["screens"]
       put "Total:" && myPrice(pValues["quantity"]) into tAnswer["set"]["total"]
       return tAnswer
    end screenQuote

The kinds of control are heading, label, field, area, password,
checkbox, list and button, and in the player of this release also
radio (one of a few choices), table (columns and rows; the user can
choose a row) and image (a PNG, JPEG or GIF in base64). A pressed button
calls the handler it names with the values of the screen's fields,
lists, checkboxes, radio controls and tables, by name. The answer
either replaces the screen (`controls`), changes some of its controls
(`set`), or shows a line (`message`). An input control can have a
`hint` and an `error` under it, and an answer with `errors` (name: what
is wrong) puts errors under the controls named and keeps what the user
entered. An older player refuses a screen with the newer kinds whole.

What the server sends is data, never script, and the player runs
nothing it is sent. A screen with anything the player does not know is
refused whole. The sample `sample/screens` in the kit's source is a
whole application made this way.

## Checking a deployment

The kit's tool, `remote_kit.py`, needs Python 3 and nothing else.

    python3 remote_kit.py check --kit FOLDER

looks through a deployment on your computer: a script in the folder
the web server serves, a line of a private script copied into a file
that is given out, a file an editor left behind.

    python3 remote_kit.py serve --kit FOLDER --engine SERVER-ENGINE

serves it on your own computer, to try it before it goes anywhere.

    python3 remote_kit.py probe https://example.org/app/remote.lc

looks at the running deployment from outside, as anyone on the network
can: that the page answers as it should, and that no private file, no
script and no folder listing is handed out. It signs nobody in and
changes nothing. Run it after every change to the web server's
settings.

## What to keep in mind

- The server is yours to keep safe and up to date. What Beyond Remote
  checks is that the kit does not give your script away; it cannot
  check the machine it runs on.
- Every call starts the engine as a process of its own. That costs a
  few hundredths of a second a call: plenty for forms and business
  rules, too slow for a game's every frame.
- Treat every parameter as written by a stranger. A handler that may
  be called by anyone will be.
- The front end shows what the back end returns. Return the answer,
  not the data it was worked out from.
