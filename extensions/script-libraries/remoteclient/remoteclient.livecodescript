script "com.livecode.library.remoteclient"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

The stack is named com.livecode.library.remoteclient, though LiveCode Ltd
did not write it, because the build names every script library's package
com.livecode.library.<file name> (extensions/extensions.gyp, and the tools
that read it), and the package must be named as its stack is.  */

-- Beyond Remote, the client half for stacks (EXPERIMENTAL;
-- tools/remote/README.md). A stack uses this library and the JSON Codec
-- library (in the IDE both are loaded; the Standalone Builder includes
-- both in a stack that calls remoteConnect; the kit's copy,
-- client/beyond-remote-client.livecodescript, is this file), names the
-- server's page once, and calls its handlers:
--
--    remoteConnect "https://example.org/remote.lc"
--    put remoteCall("quoteFor", 250, "gold") into tQuote
--    if remoteError() is not empty then answer remoteErrorMessage()
--
-- A stack built with the engine is under the engine's licence, the GPL,
-- with the scripts it holds. What stays private is the script on the
-- server, which this library only ever asks.
--
-- It changes nothing until a stack calls it: it handles no message but
-- its own (brcPump, which sends the calls of remoteCallAsync) and the
-- two a script library is loaded and unloaded with, when sent to it; and
-- the httpHeaders are put back as they were after every call.

-- As a script library of a standalone (a line of its startup script
-- that loads it by name, as the Standalone Builder writes for the
-- libraries it includes): put into use when the standalone starts.
on extensionInitialize
   if the target is not me then
      pass extensionInitialize
   end if
   insert the script of me into back

   if the environment contains "development" then
      set the _ideoverride of me to true
   end if
end extensionInitialize

on extensionFinalize
   if the target is not me then
      pass extensionFinalize
   end if
   remove the script of me from back
end extensionFinalize

/**

Title: Remote Client Library

Summary: Calls the handlers of an application script that stays on a server (Beyond Remote).

Author: OXT-Beyond contributors

Type: library

Version: 0.1.0

Description:

This library is the stack's half of Beyond Remote (experimental): a way to
write a program whose logic stays on a server you run, with a stack as its
front end. The server has OXT-Beyond Server, a page that names which
handlers of your application script may be called, and that script, which
is given to nobody. The stack names the page once with <remoteConnect> and
calls the handlers by name with <remoteCall>; their values come back as
text, numbers, true or false, or arrays.

    remoteConnect "https://example.org/remote.lc"
    put remoteCall("quoteFor", 250, "gold") into tQuote
    if remoteError() is not empty then answer remoteErrorMessage()

<remoteCall> waits for the answer. <remoteCallAsync> does not: it sends a
message with the answer when it is in, so that a window stays alive while a
slow call runs. When a call fails, <remoteError> is a short code,
<remoteErrorMessage> what to tell the user, and <remoteErrorInfo> all of it.

A call that must not happen twice (an order, a payment) is sent under a
key with <remoteCallOnce>: a handler the server's page names with
`remoteOnce` runs once for a key, however often the call arrives.
<remoteSetRetries> sends a call again when it got no answer, under such a
key. <remoteBatchAdd> and <remoteBatchSend> send several calls in one
request.

A server that has users signs them in through a handler of your script.
In a desktop or mobile app, connect with the mode "token": the answer to
the sign-in then holds a token that the library sends with every later
call, and <remoteSignInToken> and <remoteSetSignInToken> let the app keep
it between runs. In a web standalone leave the mode out: the browser keeps
the session's cookie, which no script can read.

The library uses the JSON Codec library, which a standalone must include
too. It changes nothing for a stack that does not call it.

**What stays private.** A stack built into a standalone is given out with
the engine, under the engine's licence (the GPL version 3), scripts
included. What stays private is the application script on the server: the
stack only ever asks it. Never have the server send script for the stack
to run.

Tags: Networking
*/

constant kProtocol = 1
constant kMaxParams = 8
-- how much of an answer that is no server's remoteErrorInfo keeps
constant kAnswerKept = 2000
constant kOptionKeys = "timeout,retries,retryWait,retryCalls"

-- Each connection's state, by its name (empty for the default one, the
-- only one a stack that never names a connection has):
--    [url]     the server's page
--    [token]   the session's token, from the last answer that had one
--    [cookies] [name] = value: the cookies the server set (where the
--              engine does not keep them itself)
--    [mode]    "cookie" or "token": how the server knows who is signed in
--    [signIn]  in token mode, the token of the last sign-in
--    [timeout] seconds the server may be silent before a call gives up
--              (empty: the engine's socketTimeoutInterval)
--    [retries], [retryWait], [retryCalls]: how often, how many
--              milliseconds apart and for which calls a call that got no
--              answer is sent again (no retries: none)
local sConn
local sCurrent    -- the name of the connection calls go to (empty: the default)
local sError      -- [code], [message], [status], [ref], [answer] of the last call
local sBusy       -- true while a call is on its way
local sQueue      -- [id] = [call], [params], [message], [target], [conn], [key]:
                  -- the calls of remoteCallAsync that wait their turn
local sQueueOrder -- their ids, one a line, the next one first
local sLastId     -- the id of the last one queued
local sPumping    -- true while a message to send the next one is pending
local sBatch      -- [connection][1..n] = [call], [params], [key]: the calls
                  -- remoteBatchAdd has gathered for the next remoteBatchSend
                  -- of that connection

-- Names the server's page. Forgets the session of the page named before.
-- pMode says how a sign-in is kept: "cookie" (the default), as a web
-- browser keeps one, or "token", where the server's answer to a sign-in
-- holds a token that this library sends with every call after it. Use
-- "token" in a desktop or mobile app; a web standalone should stay with
-- the browser's cookie, which a script cannot read.
/**
Summary: Names the server's page that later calls go to.

Syntax: remoteConnect <pUrl> [, <pMode> [, <pName>]]

Parameters:
pUrl: The address of the server's page, such as
`https://example.org/remote.lc`.

pMode (enum): How a sign-in is kept.
- "cookie": as a web browser keeps one. The default.
- "token": the answer to a sign-in holds a token, which the library sends
with every later call. For a desktop or mobile app.

pName: The name of a connection of the calling stack's own, up to 64
letters, digits, dots, hyphens and underscores. Empty, the default, for
the connection every stack shares.

Description:
<remoteConnect> names the page of a Beyond Remote server and forgets the
session of the page named before. Nothing is sent until the first call.
A mode that is neither "cookie" nor "token" is an error.

Use https for anything but a server on the same computer: over http a
password and every answer can be read on the way.

**Connections of their own.** Every stack that calls <remoteConnect>
with two parameters or fewer shares one connection, the default one:
the last <remoteConnect> names the server for all of them. A stack that
must keep its own server and its own session, beside others that call
other servers in the same engine, names a connection with pName. That
connection is made, or made again, and becomes the one calls go to,
until <remoteUseConnection> chooses another. A call of <remoteCallAsync>
goes to the connection that was in use when it was made.

    remoteConnect "https://example.org/shop/remote.lc", "token", "shop"
    -- ... later, before the calls of this stack:
    remoteUseConnection "shop"

A name is up to 64 letters, digits, dots, hyphens and underscores.

Related: remoteCall (function), remoteHello (function),
remoteUseConnection (command), remoteConnection (function)
*/
command remoteConnect pUrl, pMode, pName
   local tId, tOptions, tKey
   if pMode is empty then put "cookie" into pMode
   if pMode is not among the items of "cookie,token" then
      throw "remoteConnect: the mode is cookie or token, not" && pMode
   end if
   -- (an address is one line: a line break in it would put lines of the
   -- caller's choosing among the request's own)
   if matchText(pUrl, "[\x00-\x1f\x7f]") then
      throw "remoteConnect: the address has a line break or a control character in it"
   end if
   if pName is not empty and not brcConnectionName(pName) then
      throw "remoteConnect: a connection's name is up to 64 letters, digits, dots, hyphens and underscores"
   end if
   -- (its options, a timeout and retries, are not of the session: kept)
   put empty into tOptions
   repeat for each item tKey in kOptionKeys
      if sConn[pName][tKey] is not empty then put sConn[pName][tKey] into tOptions[tKey]
   end repeat
   delete variable sConn[pName]
   if tOptions is an array then put tOptions into sConn[pName]
   put pUrl into sConn[pName]["url"]
   put pMode into sConn[pName]["mode"]
   -- the calls queued for this connection are taken back (all of them
   -- while no connection has a name, as before there were names)
   repeat for each line tId in sQueueOrder
      if sQueue[tId]["conn"] is pName then
         delete variable sQueue[tId]
      end if
   end repeat
   put empty into sQueueOrder
   repeat for each line tId in brcQueueIds()
      put tId & return after sQueueOrder
   end repeat
   -- (and so are the calls gathered for one request: they were for the
   -- server it had)
   delete variable sBatch[pName]
   put pName into sCurrent
   put empty into sError
end remoteConnect

/**
Summary: Chooses the connection that later calls go to.

Syntax: remoteUseConnection [<pName>]

Parameters:
pName: The name a <remoteConnect> gave the connection, or empty for the
default one.

Description:
<remoteUseConnection> makes later calls of <remoteCall>, <remoteCallWith>,
<remoteCallAsync> and <remoteHello>, and <remoteSignInToken> and
<remoteSetSignInToken>, speak to the connection named. Each connection
keeps its own server, session and sign-in. A name no <remoteConnect> has
made is an error. A stack that shares the engine with other stacks that
call servers chooses its own connection before its calls.

Related: remoteConnect (command), remoteConnection (function),
remoteConnections (function)
*/
command remoteUseConnection pName
   if pName is not empty and not (pName is among the keys of sConn) then
      throw "remoteUseConnection: there is no connection named" && pName
   end if
   put pName into sCurrent
end remoteUseConnection

/**
Summary: Returns the name of the connection that calls go to.

Syntax: remoteConnection()

Returns: The name, or empty for the default connection.

Related: remoteUseConnection (command), remoteConnections (function)
*/
function remoteConnection
   return sCurrent
end remoteConnection

/**
Summary: Returns the names of the connections that have one.

Syntax: remoteConnections()

Returns: The names given to <remoteConnect>, one a line, in no order.
The default connection has no name and is not listed.

Related: remoteConnect (command), remoteDisconnect (command)
*/
function remoteConnections
   local tNames, tName
   repeat for each key tName in sConn
      if tName is not empty then put tName & return after tNames
   end repeat
   return line 1 to -1 of tNames
end remoteConnections

/**
Summary: Forgets a connection that has a name.

Syntax: remoteDisconnect <pName>

Parameters:
pName: The name a <remoteConnect> gave the connection.

Description:
The connection's session and sign-in are forgotten, and its calls of
<remoteCallAsync> that have not been sent are taken back. When it was the
connection in use, calls go to the default one after it. A name that is
no connection's does nothing.

Related: remoteConnect (command), remoteConnections (function)
*/
command remoteDisconnect pName
   local tId
   if pName is empty or not (pName is among the keys of sConn) then exit remoteDisconnect
   delete variable sConn[pName]
   delete variable sBatch[pName]
   repeat for each line tId in sQueueOrder
      if sQueue[tId]["conn"] is pName then delete variable sQueue[tId]
   end repeat
   put empty into sQueueOrder
   repeat for each line tId in brcQueueIds()
      put tId & return after sQueueOrder
   end repeat
   if sCurrent is pName then put empty into sCurrent
end remoteDisconnect

/**
Summary: Sets how long a call waits for a silent server.

Syntax: remoteSetTimeout [<pSeconds>]

Parameters:
pSeconds: How many seconds the server may send nothing before a call
gives up, from 1 to 3600; empty for the engine's own limit (the
socketTimeoutInterval, ten seconds unless a script set it).

Description:
<remoteSetTimeout> sets the limit for the calls of the connection in
use (see <remoteUseConnection>); each connection keeps its own, and
<remoteConnect> leaves it as it was. A call that gives up returns empty
and <remoteError> is "timeout". The engine's socketTimeoutInterval is set
only while a call of this connection waits, and is put back after it. In
a web standalone the browser keeps its own limits and this one does not
apply.

    remoteSetTimeout 30 -- a report the server takes long to make

Related: remoteTimeout (function), remoteSetRetries (command)
*/
command remoteSetTimeout pSeconds
   if pSeconds is not empty and (pSeconds is not a number or pSeconds < 1 or pSeconds > 3600) then
      throw "remoteSetTimeout: the seconds are a number from 1 to 3600, or empty"
   end if
   put pSeconds into sConn[sCurrent]["timeout"]
end remoteSetTimeout

/**
Summary: Returns the seconds a call of the connection in use waits for a silent server.

Syntax: remoteTimeout()

Returns: The seconds <remoteSetTimeout> set, or empty for the engine's
own limit.

Related: remoteSetTimeout (command)
*/
function remoteTimeout
   return sConn[sCurrent]["timeout"]
end remoteTimeout

/**
Summary: Sends a call again when it got no answer.

Syntax: remoteSetRetries <pCount> [, <pWait> [, <pCalls>]]

Parameters:
pCount: How many more times a call is sent when the server could not be
reached or did not answer in time, from 0 (the default: never) to 10.

pWait: The milliseconds to wait before each new try, from 0 to 60000;
500 when empty. The wait is doubled after each try.

pCalls: The names of the calls that may be sent again, separated by
commas; empty for every call.

Description:
<remoteSetRetries> sets the retries of the connection in use (see
<remoteUseConnection>); each connection keeps its own, and
<remoteConnect> leaves them as they were. Only a call that got no answer
at all is sent again: one the server answered, with an error or not, is
not, and neither is one whose connection was made again while it waited.

A call that did not reach the server in time may still have been carried
out by it. Every call that may be sent again therefore goes under a key,
the same each time it is sent, and a handler that the server's page names
with `remoteOnce` is run once for a key: the call sent again is answered
with what the first one was. Any other handler runs again. Name in pCalls
only calls of the one kind or the other: those the page names so, and
those that do no harm when they run twice, such as those that only look
something up:

    remoteSetRetries 2, 500, "quoteFor,priceLadder,placeOrder"

A call the server says it is still working on (the first try, which this
side gave up waiting for) is asked for again in the same way.

Related: remoteRetries (function), remoteSetTimeout (command),
remoteCallOnce (function)
*/
command remoteSetRetries pCount, pWait, pCalls
   local tCall
   if pCount is empty then put 0 into pCount
   if pCount is not an integer or pCount < 0 or pCount > 10 then
      throw "remoteSetRetries: the count is a whole number from 0 to 10"
   end if
   if pWait is empty then put 500 into pWait
   if pWait is not an integer or pWait < 0 or pWait > 60000 then
      throw "remoteSetRetries: the wait is a whole number of milliseconds from 0 to 60000"
   end if
   repeat for each item tCall in pCalls
      if not matchText(word 1 to -1 of tCall, "^[A-Za-z][A-Za-z0-9_.]{0,63}\z") then
         throw "remoteSetRetries: the calls are names of handlers, separated by commas"
      end if
   end repeat
   put pCount into sConn[sCurrent]["retries"]
   put pWait into sConn[sCurrent]["retryWait"]
   put empty into sConn[sCurrent]["retryCalls"]
   repeat for each item tCall in pCalls
      put word 1 to -1 of tCall & comma after sConn[sCurrent]["retryCalls"]
   end repeat
   delete char -1 of sConn[sCurrent]["retryCalls"]
end remoteSetRetries

/**
Summary: Returns how many times a call of the connection in use is sent again when it got no answer.

Syntax: remoteRetries()

Returns: The count <remoteSetRetries> set: 0 when calls are never sent
again.

Related: remoteSetRetries (command)
*/
function remoteRetries
   if sConn[sCurrent]["retries"] is empty then return 0
   return sConn[sCurrent]["retries"]
end remoteRetries

-- In token mode: the token of the sign-in, to keep between runs of the
-- app (somewhere other users of the device cannot read it), and the way
-- to give it back to the library at the next start.
/**
Summary: Returns the token of the last sign-in, to keep between runs of an app.

Syntax: remoteSignInToken()

Returns: The token, or empty when nobody is signed in or the mode is not
"token".

Description:
In the mode "token" (see <remoteConnect>) the server's answer to a sign-in
holds a token that stands for the signed-in user. <remoteSignInToken>
returns it, so that an app can keep it and give it back at its next start
with <remoteSetSignInToken>. Whoever holds the token is that user to the
server: keep it where other users of the device cannot read it.

Related: remoteSetSignInToken (command), remoteConnect (command)
*/
function remoteSignInToken
   return sConn[sCurrent]["signIn"]
end remoteSignInToken

/**
Summary: Gives the library a sign-in token kept from an earlier run.

Syntax: remoteSetSignInToken <pToken>

Parameters:
pToken: A token that <remoteSignInToken> returned, or empty to forget the
one held.

Description:
After <remoteConnect> with the mode "token", <remoteSetSignInToken> makes
later calls carry the token, so the user need not sign in again. A token
the server no longer knows (it ran out, or the user signed out) makes a
signed-in call fail with the error "sign_in".

Related: remoteSignInToken (function), remoteConnect (command)
*/
command remoteSetSignInToken pToken
   -- (it goes out as a header's value; a kept token that is not one is
   -- no token)
   if pToken is not empty and not brcPlainToken(pToken) then put empty into pToken
   put pToken into sConn[sCurrent]["signIn"]
end remoteSetSignInToken

-- Calls pName on the server with the parameters given, eight at most, and
-- returns its value: text, a number, true or false, or an array. When the
-- call fails it returns empty and remoteError() is the reason.
/**
Summary: Calls a handler of the server's application script and returns its value.

Syntax: remoteCall(<pName> [, <pParam1> ...])

Parameters:
pName: The name of the handler, as the server's page exposes it.

pParam1: A parameter for the handler: text, a number, true or false, or an
array. Up to eight parameters can follow the name.

Returns: What the handler returned: text, a number, true or false, or an
array. Empty when the call failed.

Description:
<remoteCall> sends the call to the page named with <remoteConnect>, waits
for the answer and returns the handler's value. While it waits, the stack
still gets messages.

When the call fails, <remoteCall> returns empty and <remoteError> is a
code for the reason: "network" (the server was not reached), "sign_in"
(the handler is for signed-in users), "no_such_call" (the page exposes no
such handler), "internal" (the handler stopped with an error, of which the
client is told only a reference), "too_many" (the server's limit on
calls), "busy" (another call has not been answered yet), or a code the
application's own script gave. Check <remoteError> after every call.
A call under a key (<remoteCallOnce>, <remoteSetRetries>) can also fail
as "once_mismatch", "once_running", "once_unfinished" or "once_done".

Only a handler the server's page names can be called, and nothing of the
server's script comes back but what the handler returns.

Related: remoteCallAsync (command), remoteCallWith (function),
remoteError (function), remoteErrorMessage (function)
*/
function remoteCall pName
   local tJSON, tIndex
   if the paramCount - 1 > kMaxParams then
      brcSetError "bad_request", "A call takes at most" && kMaxParams && "parameters.", 0
      return empty
   end if
   put "[" into tJSON
   repeat with tIndex = 2 to the paramCount
      if tIndex > 2 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   return brcInvoke(pName, tJSON, sCurrent)
end remoteCall

-- A key for remoteCallOnce: 32 letters and digits nobody can guess.
/**
Summary: Makes a key for a call that must be carried out once.

Syntax: remoteNewKey()

Returns: A key of 32 letters and digits that nobody can guess, for
<remoteCallOnce>. Empty in an engine that cannot make random numbers (one
older than OXT-Beyond, in an application built without its security
library).

Description:
Make one key for one thing the user means to do (this order, this
payment), and keep it with that thing for as long as its call may be sent
again: while its window is open, or in the document it belongs to.

Related: remoteCallOnce (function), remoteCallOnceAsync (command)
*/
function remoteNewKey
   return brcRandomKey()
end remoteNewKey

-- Calls pName under the key pKey: a handler the server's page names
-- with remoteOnce runs once for a key.
/**
Summary: Calls a handler under a key, so that the server carries the call out once.

Syntax: remoteCallOnce(<pKey>, <pName> [, <pParam1> ...])

Parameters:
pKey: The key: 16 to 128 letters, digits, hyphens and underscores.
<remoteNewKey> makes one.

pName: The name of the handler, as the server's page exposes it.

pParam1: A parameter for the handler. Up to eight can follow the name.

Returns: What the handler returned, as <remoteCall> returns it. Empty
when the call failed.

Description:
<remoteCallOnce> is <remoteCall> with a key. A handler that the server's
page names with `remoteOnce` is run for the first call that arrives with a
key, and its answer is kept: the same call sent again with that key, by
<remoteSetRetries> or by the stack itself (a button pressed twice, a
window opened again after the connection dropped), is answered with what
the first one was, and nothing is carried out twice. A refusal by the
application's script is kept and given again like any answer: a new try
after one takes a new key.

    put remoteNewKey() into sOrderKey   -- once, when the order form opens
    ...
    put remoteCallOnce(sOrderKey, "placeOrder", tBasket) into tOrder

<remoteError> can then also be "once_mismatch" (the key came before with
another call or other parameters), "once_running" (the first call is still
being worked on), "once_unfinished" (the first call never answered, and
whether it was carried out is not known) or "once_done" (it was carried
out, and its answer was not kept). A key that is not one is the error
"bad_request", and nothing is sent. For a handler the page does not name
with `remoteOnce`, the key changes nothing.

Related: remoteNewKey (function), remoteCall (function),
remoteSetRetries (command), remoteCallOnceAsync (command)
*/
function remoteCallOnce pKey, pName
   local tJSON, tIndex
   if not brcCallKey(pKey) then
      brcSetError "bad_request", "A call's key is 16 to 128 letters, digits, hyphens and underscores.", 0
      return empty
   end if
   if the paramCount - 2 > kMaxParams then
      brcSetError "bad_request", "A call takes at most" && kMaxParams && "parameters.", 0
      return empty
   end if
   put "[" into tJSON
   repeat with tIndex = 3 to the paramCount
      if tIndex > 3 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   return brcInvoke(pName, tJSON, sCurrent, pKey)
end remoteCallOnce

-- Calls pName without making the script wait for the answer: for a
-- window that must stay alive while a slow call runs. The parameters of
-- the call, eight at most, follow pTarget. When the answer is in, pMessage
-- is sent to pTarget (a control, card or stack) with four parameters:
--
--    on quoteArrived pId, pValue, pErrorCode, pErrorMessage
--
-- pErrorCode is empty when the call worked, and within the message
-- remoteError() and its companions speak of this call. The result of
-- remoteCallAsync is the id the message will carry. Calls are sent one
-- at a time, in the order they were made, the first after the handler
-- that made it has ended.
/**
Summary: Calls a handler on the server and sends a message with the answer, without waiting.

Syntax: remoteCallAsync <pName>, <pMessage>, <pTarget> [, <pParam1> ...]

Parameters:
pName: The name of the handler, as the server's page exposes it.

pMessage: The message to send when the answer is in.

pTarget: The control, card or stack to send it to (a long id is best).

pParam1: A parameter for the handler. Up to eight can follow the target.

The result: The id of the call, which the message will carry.

Description:
<remoteCallAsync> queues the call and returns at once. Calls are sent one
at a time, in the order they were made, the first after the handler that
made it has ended. When a call's answer is in, pMessage is sent to
pTarget with four parameters:

    on quoteArrived pId, pValue, pErrorCode, pErrorMessage

pErrorCode is empty when the call worked. Within the message
<remoteError> and its companions speak of that call. <remotePending> says
how many calls are waiting, and <remoteCancel> takes one back.

A missing message name or a target that does not exist is an error.

Related: remoteCall (function), remoteCancel (function),
remotePending (function)
*/
command remoteCallAsync pName, pMessage, pTarget
   local tJSON, tIndex, tId
   if pMessage is empty or word 2 of pMessage is not empty then
      throw "remoteCallAsync: the second parameter is the name of the message to send"
   end if
   if pTarget is empty or not exists(pTarget) then
      throw "remoteCallAsync: the third parameter is the object to send the message to"
   end if
   if the paramCount - 3 > kMaxParams then
      throw "remoteCallAsync: a call takes at most" && kMaxParams && "parameters"
   end if
   put "[" into tJSON
   repeat with tIndex = 4 to the paramCount
      if tIndex > 4 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   add 1 to sLastId
   put sLastId into tId
   put pName into sQueue[tId]["call"]
   put tJSON into sQueue[tId]["params"]
   put pMessage into sQueue[tId]["message"]
   put the long id of pTarget into sQueue[tId]["target"]
   put sCurrent into sQueue[tId]["conn"]
   put tId & return after sQueueOrder
   brcPumpSoon
   return tId
end remoteCallAsync

-- remoteCallAsync under a key (see remoteCallOnce).
/**
Summary: Calls a handler under a key without waiting, so that the server carries the call out once.

Syntax: remoteCallOnceAsync <pKey>, <pName>, <pMessage>, <pTarget> [, <pParam1> ...]

Parameters:
pKey: The key: 16 to 128 letters, digits, hyphens and underscores.
<remoteNewKey> makes one.

pName: The name of the handler, as the server's page exposes it.

pMessage: The message to send when the answer is in.

pTarget: The control, card or stack to send it to (a long id is best).

pParam1: A parameter for the handler. Up to eight can follow the target.

The result: The id of the call, which the message will carry.

Description:
<remoteCallOnceAsync> is <remoteCallAsync> with a key, as <remoteCallOnce>
is <remoteCall> with one. A key that is not one is an error.

Related: remoteCallOnce (function), remoteCallAsync (command),
remoteNewKey (function)
*/
command remoteCallOnceAsync pKey, pName, pMessage, pTarget
   local tJSON, tIndex, tId
   if not brcCallKey(pKey) then
      throw "remoteCallOnceAsync: the first parameter is a key of 16 to 128 letters, digits, hyphens and underscores"
   end if
   if pMessage is empty or word 2 of pMessage is not empty then
      throw "remoteCallOnceAsync: the third parameter is the name of the message to send"
   end if
   if pTarget is empty or not exists(pTarget) then
      throw "remoteCallOnceAsync: the fourth parameter is the object to send the message to"
   end if
   if the paramCount - 4 > kMaxParams then
      throw "remoteCallOnceAsync: a call takes at most" && kMaxParams && "parameters"
   end if
   put "[" into tJSON
   repeat with tIndex = 5 to the paramCount
      if tIndex > 5 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   add 1 to sLastId
   put sLastId into tId
   put pName into sQueue[tId]["call"]
   put tJSON into sQueue[tId]["params"]
   put pMessage into sQueue[tId]["message"]
   put the long id of pTarget into sQueue[tId]["target"]
   put sCurrent into sQueue[tId]["conn"]
   put pKey into sQueue[tId]["key"]
   put tId & return after sQueueOrder
   brcPumpSoon
   return tId
end remoteCallOnceAsync

-- Takes back a call of remoteCallAsync that has not been sent yet: its
-- message will not come. True when it was still waiting.
/**
Summary: Takes back a call of remoteCallAsync that has not been sent yet.

Syntax: remoteCancel(<pId>)

Parameters:
pId: The id that <remoteCallAsync> gave as its result.

Returns: True when the call was still waiting and is now taken back, so
that its message will not come; false when it was sent already or there is
no such call.

Related: remoteCallAsync (command), remotePending (function)
*/
function remoteCancel pId
   local tLine
   if sQueue[pId] is not an array then return false
   delete variable sQueue[pId]
   set the wholeMatches to true
   put lineOffset(pId, sQueueOrder) into tLine
   if tLine > 0 then delete line tLine of sQueueOrder
   return true
end remoteCancel

-- How many calls of remoteCallAsync have not been answered yet.
/**
Summary: Returns how many calls of remoteCallAsync have not been answered yet.

Syntax: remotePending()

Returns: The number of calls waiting or on their way.

Related: remoteCallAsync (command), remoteCancel (function)
*/
function remotePending
   local tCount
   put the number of lines of sQueueOrder into tCount
   if sPumping is "sending" then add 1 to tCount
   return tCount
end remotePending

-- Calls pName with one parameter, written as JSON with the shape given
-- (of the JSON Codec library) when there is one: for a value whose JSON
-- must not be guessed.
/**
Summary: Calls a handler with one parameter whose JSON is written from a shape.

Syntax: remoteCallWith(<pName>, <pValue> [, <pShape>])

Parameters:
pName: The name of the handler, as the server's page exposes it.

pValue: The one parameter of the call.

pShape: A shape of the JSON Codec library for pValue (see
<jsonEncode>), for a value whose JSON must not be guessed: an empty list,
an array keyed 1 to N that is a dictionary, a number that is text.

Returns: What the handler returned, as <remoteCall> returns it.

Related: remoteCall (function), jsonEncode (function)
*/
function remoteCallWith pName, pValue, pShape
   return brcInvoke(pName, "[" & jsonEncode(pValue, pShape) & "]", sCurrent)
end remoteCallWith

-- Several calls in one request: remoteBatchAdd gathers them, and
-- remoteBatchSend sends what was gathered and returns an answer for each.
/**
Summary: Adds a call to the calls that remoteBatchSend will send in one request.

Syntax: remoteBatchAdd <pName> [, <pParam1> ...]

Parameters:
pName: The name of the handler, as the server's page exposes it.

pParam1: A parameter for the handler. Up to eight can follow the name.

The result: The place of the call among those gathered, from 1: where its
answer will be in what <remoteBatchSend> returns.

Description:
<remoteBatchAdd> sends nothing. It adds a call to a list that
<remoteBatchSend> sends as one request, for a stack that would otherwise
make several calls in a row: a window that opens and needs five things
from the server asks once and waits once.

    remoteBatchAdd "quoteFor", 250, "gold"
    remoteBatchAdd "priceLadder"
    put remoteBatchSend() into tAnswers
    if remoteError() is empty and tAnswers[1]["ok"] then put tAnswers[1]["value"] into tQuote

More than eight parameters is an error. <remoteBatchClear> empties the
list without sending it. The list is of the connection in use (see
<remoteUseConnection>): each connection gathers its own, and
<remoteConnect> empties it.

Related: remoteBatchSend (function), remoteBatchAddOnce (command),
remoteBatchClear (command)
*/
command remoteBatchAdd pName
   local tJSON, tIndex, tPlace
   if the paramCount - 1 > kMaxParams then
      throw "remoteBatchAdd: a call takes at most" && kMaxParams && "parameters"
   end if
   put "[" into tJSON
   repeat with tIndex = 2 to the paramCount
      if tIndex > 2 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   put the number of elements of sBatch[sCurrent] + 1 into tPlace
   put pName into sBatch[sCurrent][tPlace]["call"]
   put tJSON into sBatch[sCurrent][tPlace]["params"]
   return tPlace
end remoteBatchAdd

/**
Summary: Adds a call under a key to the calls that remoteBatchSend will send in one request.

Syntax: remoteBatchAddOnce <pKey>, <pName> [, <pParam1> ...]

Parameters:
pKey: The key: 16 to 128 letters, digits, hyphens and underscores.
<remoteNewKey> makes one.

pName: The name of the handler, as the server's page exposes it.

pParam1: A parameter for the handler. Up to eight can follow the name.

The result: The place of the call among those gathered, from 1.

Description:
<remoteBatchAddOnce> is <remoteBatchAdd> with a key for its call, as
<remoteCallOnce> is <remoteCall> with one. A key that is not one, or more
than eight parameters, is an error.

Related: remoteBatchAdd (command), remoteBatchSend (function),
remoteCallOnce (function)
*/
command remoteBatchAddOnce pKey, pName
   local tJSON, tIndex, tPlace
   if not brcCallKey(pKey) then
      throw "remoteBatchAddOnce: the first parameter is a key of 16 to 128 letters, digits, hyphens and underscores"
   end if
   if the paramCount - 2 > kMaxParams then
      throw "remoteBatchAddOnce: a call takes at most" && kMaxParams && "parameters"
   end if
   put "[" into tJSON
   repeat with tIndex = 3 to the paramCount
      if tIndex > 3 then put "," after tJSON
      put jsonEncode(param(tIndex)) after tJSON
   end repeat
   put "]" after tJSON
   put the number of elements of sBatch[sCurrent] + 1 into tPlace
   put pName into sBatch[sCurrent][tPlace]["call"]
   put tJSON into sBatch[sCurrent][tPlace]["params"]
   put pKey into sBatch[sCurrent][tPlace]["key"]
   return tPlace
end remoteBatchAddOnce

/**
Summary: Empties the list of calls that remoteBatchAdd has gathered, without sending them.

Syntax: remoteBatchClear

Description:
<remoteBatchClear> empties the list of the connection in use. Nothing is
sent.

Related: remoteBatchAdd (command), remoteBatchSend (function)
*/
command remoteBatchClear
   delete variable sBatch[sCurrent]
end remoteBatchClear

/**
Summary: Sends the calls that remoteBatchAdd has gathered in one request, and returns an answer for each.

Syntax: remoteBatchSend()

Returns: An array with an element for each call, numbered from 1 in the
order the calls were added. Each is an array: "ok" is true when the call
worked, and "value" is then what its handler returned; otherwise "ok" is
false and "code", "message", "status" and (for a server error) "ref" say
what went wrong, as <remoteError> and its companions do for one call.
Empty when the request as a whole failed.

Description:
<remoteBatchSend> sends the gathered calls to the connection in use as one
request, waits for the answer, and empties the list. The server runs the
calls one after another, in their order, each as it would run alone: a
call that is refused or fails holds up none of the others.

<remoteError> speaks of the request as a whole. It is empty when the
server answered, whatever became of each call, and a code such as
"network" or "bad_request" when it did not, or refused the request (more
calls than the server's page takes, ten unless it says otherwise; a server
from before there were such requests). It is "bad_request" too, with
nothing sent, when no call was added.

After a call that signs someone in or out, the server runs none of the
calls behind it: their "code" is "not_run". Send a sign-in by itself.

With <remoteSetRetries>, a request that got no answer is sent again when
every call in it may be, each call under a key of its own.

Related: remoteBatchAdd (command), remoteBatchAddOnce (command),
remoteCall (function), remoteError (function)
*/
function remoteBatchSend
   local tCalls, tConn, tCount, tIndex, tLeft, tWait, tUrl, tPlaces, tAnswers, tSaidHello, tAgain, tCode
   if sBusy is true then
      return brcBusy()
   end if
   put sBatch[sCurrent] into tCalls
   delete variable sBatch[sCurrent]
   put sCurrent into tConn
   put the number of elements of tCalls into tCount
   if tCount is 0 then
      brcSetError "bad_request", "remoteBatchAdd has added no call.", 0
      return empty
   end if
   -- may the request be sent again? Then every call goes under a key
   put sConn[tConn]["retries"] into tLeft
   if tLeft is empty then put 0 into tLeft
   repeat with tIndex = 1 to tCount
      if not brcMayRetry(tCalls[tIndex]["call"], tConn) then put 0 into tLeft
      put tIndex & return after tPlaces
   end repeat
   if tLeft > 0 then
      repeat with tIndex = 1 to tCount
         if tCalls[tIndex]["key"] is empty then put brcRandomKey() into tCalls[tIndex]["key"]
      end repeat
   end if
   put sConn[tConn]["retryWait"] into tWait
   put sConn[tConn]["url"] into tUrl
   put false into tSaidHello
   repeat forever
      brcBatchAsk tCalls, tPlaces, tConn, tAnswers
      put sError["code"] into tCode
      if tCode is not empty then
         -- the request as a whole: sent again where it got no answer
         if tCode is not among the items of "network,timeout" or tLeft < 1 then return empty
         subtract 1 from tLeft
         put true into sBusy
         wait tWait milliseconds with messages
         put false into sBusy
         if sConn[tConn]["url"] is not tUrl then return empty
         put tWait * 2 into tWait
         next repeat
      end if
      -- the calls refused for the session's token: once more with a
      -- new one, as one call is
      put brcBatchPlaces(tAnswers, tPlaces, "csrf") into tAgain
      if tAgain is not empty and not tSaidHello then
         put true into tSaidHello
         get brcSend("remote.hello", empty, tConn)
         if sError["code"] is not empty then return empty
         put tAgain into tPlaces
         next repeat
      end if
      -- the calls the server is still working on, from a try this side
      -- gave up: asked for again by themselves
      put brcBatchPlaces(tAnswers, tPlaces, "once_running") into tAgain
      if tAgain is empty or tLeft < 1 then exit repeat
      subtract 1 from tLeft
      put true into sBusy
      wait tWait milliseconds with messages
      put false into sBusy
      if sConn[tConn]["url"] is not tUrl then exit repeat
      put tWait * 2 into tWait
      put tAgain into tPlaces
   end repeat
   put empty into sError
   return tAnswers
end remoteBatchSend

-- Asks the server who is signed in: an array with "user" (empty for
-- nobody) and "protocol".
/**
Summary: Asks the server who is signed in.

Syntax: remoteHello()

Returns: An array with "user" (what the server's script signed the user
in as, or empty for nobody) and "protocol" (1). Empty when the server was
not reached, with <remoteError> saying why.

Description:
<remoteHello> is answered by the server's library itself, whatever the
application. Use it when a stack opens to find out whether the session, or
the token given with <remoteSetSignInToken>, still stands.

Related: remoteConnect (command), remoteError (function)
*/
function remoteHello
   return brcSend("remote.hello", empty, sCurrent)
end remoteHello

-- The code of what went wrong with the last call, or empty: "network",
-- "sign_in", "no_such_call", "internal", "busy" (another call has not
-- been answered yet), a code of the application's...
/**
Summary: Returns the code of what went wrong with the last call, or empty.

Syntax: remoteError()

Returns: Empty when the last call worked; otherwise a short code such as
"network", "timeout", "sign_in", "no_such_call", "internal", "too_many",
"busy", or
one the application's own script gave.

Related: remoteErrorMessage (function), remoteErrorInfo (function),
remoteCall (function)
*/
function remoteError
   return sError["code"]
end remoteError

-- What to tell the user about it.
/**
Summary: Returns what to tell the user about the last call's error.

Syntax: remoteErrorMessage()

Returns: A sentence for the user, or empty when the last call worked. For
an error of the server's own it says only that the call could not be
completed: the details are in the server's log.

Related: remoteError (function), remoteErrorInfo (function)
*/
function remoteErrorMessage
   return sError["message"]
end remoteErrorMessage

-- All of it: "code", "message", "status" and, for an error of the
-- server's own, the "ref" it wrote in its log; for an answer that is no
-- Beyond Remote server's, the "answer" that came.
/**
Summary: Returns everything known about the last call's error.

Syntax: remoteErrorInfo()

Returns: An array with "code", "message", "status" (the HTTP status the
server gave) and, for an error of the server's own, "ref": the reference
under which the server wrote the error in its log. For "bad_answer" it has
"answer": what came instead of a Beyond Remote server's answer, as it was
(its first 2000 characters), such as the web server's own page for an
error. Empty when the last call worked.

Description:
Use the "answer" while you set a server up: put
remoteErrorInfo()["answer"] shows what the server sent. It is not for the
user, whose words are in remoteErrorMessage. On Android and in a web page
the engine gives a script no page that comes with an HTTP error: that
error is "network" there, and its "status" says which it was, such as 403.

Related: remoteError (function), remoteErrorMessage (function)
*/
function remoteErrorInfo
   return sError
end remoteErrorInfo

----------------------------------------------------------------------

-- Files. A file travels as base64 text inside a call, so nothing about
-- a call changes: the server's script declares the parameter a file
-- (remoteParams) and receives the bytes, and it answers with a file
-- through remoteFileAnswer. A file of some size is better sent as it
-- is, after its call (remoteUpload).
/**
Summary: Returns what to send as a call's parameter for a file's bytes.

Syntax: remoteFileParam(<pData>)

Parameters:
pData: The bytes of the file, for example url ("binfile:" & tPath).

Returns: The bytes as base64 text on one line, which is what a parameter
the server's script declared a file expects.

Example:
get remoteCall("savePicture", remoteFileParam(url ("binfile:" & tPath)))

Related: remoteFileData (function), remoteCall (function)
*/
function remoteFileParam pData
   local tText
   put base64Encode(pData) into tText
   replace return with empty in tText
   replace numToChar(13) with empty in tText
   return tText
end remoteFileParam

/**
Summary: Returns the bytes of a file a call gave back.

Syntax: remoteFileData(<pAnswer>)

Parameters:
pAnswer: What remoteCall returned for a handler that answers with a file
(the server's remoteFileAnswer): an array with "base64", "name", "type" and
"size".

Returns: The file's bytes, or empty when pAnswer is not such a file. The
name and the type are the server's words: choose where a file is saved
yourself.

Example:
put remoteCall("myPicture") into tAnswer
put remoteFileData(tAnswer) into url ("binfile:" & tPath)

Related: remoteFileParam (function), remoteCall (function)
*/
function remoteFileData pAnswer
   if pAnswer is not an array then return empty
   if pAnswer["beyondRemoteFile"] is not true then return empty
   if pAnswer["base64"] is an array then return empty
   return base64Decode(pAnswer["base64"])
end remoteFileData

-- Calls pName with a file among its parameters, the one at pPlace,
-- which goes as it is after the call and not as base64 text inside it.
/**
Summary: Calls a handler with a file among its parameters, and sends the file as it is.

Syntax: remoteUpload(<pPlace>, <pName> [, <pParam1> ...])

Parameters:
pPlace: Which of the handler's parameters is the file: 1 for the first
after the name.

pName: The name of the handler, as the server's page exposes it.

pParam1: A parameter for the handler. The one at pPlace is the file's
bytes, for example url ("binfile:" & tPath). Up to eight can follow the
name.

Returns: What the handler returned, as <remoteCall> returns it. Empty
when the call failed.

Description:
<remoteUpload> is <remoteCall> for a call that takes a file. The file goes
as it is, after the call, and not as base64 text inside it as
<remoteFileParam> writes one: a third fewer bytes on the way and much less
work for the server, which shows from a few hundred kilobytes on.

    put remoteUpload(2, "addPhoto", "holiday", url ("binfile:" & tPath)) into tPhoto

The server's page must describe that parameter as a file (`remoteParams`),
which says how large it may be and of what kinds, and its
`maxRequestBytes` must have room for it. The handler is given the bytes,
as it is with <remoteFileParam>.

A server from before there were uploads is sent the file the old way, and
nothing changes for the script. The first upload on a connection asks the
server which way it takes.

<remoteError> is as after <remoteCall>. It is "bad_request", with nothing
sent, when pPlace names no parameter that was given or the one it names
is an array.

Related: remoteFileParam (function), remoteCall (function),
remoteFileData (function)
*/
function remoteUpload pPlace, pName
   local tJSON, tIndex, tData, tDirect
   if the paramCount - 2 > kMaxParams then
      brcSetError "bad_request", "A call takes at most" && kMaxParams && "parameters.", 0
      return empty
   end if
   if pPlace is an array or not matchText(pPlace, "^[1-9]\z") or pPlace > the paramCount - 2 then
      brcSetError "bad_request", "Which parameter is the file? remoteUpload takes its place first, 1 for the first after the name.", 0
      return empty
   end if
   put param(pPlace + 2) into tData
   if tData is an array then
      brcSetError "bad_request", "A file is its bytes, not an array.", 0
      return empty
   end if
   put brcTakesUploads(sCurrent) into tDirect
   if tDirect is empty then return empty
   put "[" into tJSON
   repeat with tIndex = 3 to the paramCount
      if tIndex > 3 then put "," after tJSON
      if tIndex is not pPlace + 2 then
         put jsonEncode(param(tIndex)) after tJSON
      else if tDirect then
         put "null" after tJSON
      else
         -- (a server from before uploads: as text inside the call)
         put jsonEncode(remoteFileParam(tData), "string") after tJSON
      end if
   end repeat
   put "]" after tJSON
   if tDirect then
      return brcInvoke(pName, tJSON, sCurrent, empty, pPlace, tData)
   end if
   return brcInvoke(pName, tJSON, sCurrent)
end remoteUpload

/**
Summary: Returns the address of a link to a file that a call brought.

Syntax: remoteLinkUrl(<pLink>)

Parameters:
pLink: What remoteCall returned for a handler that made a link to a file
(the server's remoteFileLink): the name of the server's page and a signed
text.

Returns: The whole address of the link, on the server the current
connection speaks to, or empty when pLink is no such link or no server
was named. A text that is not a link as the server makes one is never
made into an address, so what a server answers cannot lead elsewhere.

Description:
A link is for where a call cannot go: the filename of an image or a
player, a browser's address, a download fetched as a url. Whoever has
the address has the file until the link runs out, with no sign-in: keep
it out of logs and off the screen, and ask for a new one when it is
needed again.

Example:
put remoteLinkUrl(remoteCall("portraitLink")) into tAddress
if tAddress is not empty then put url tAddress into image "Portrait"

Related: remoteFileData (function), remoteCall (function),
remoteConnect (command)
*/
function remoteLinkUrl pLink
   local tUrl
   if pLink is an array then return empty
   if not matchText(pLink, "^[A-Za-z0-9][A-Za-z0-9._-]{0,99}\?l=[A-Za-z0-9._-]{1,700}\z") then return empty
   put sConn[sCurrent]["url"] into tUrl
   if tUrl is empty then return empty
   -- (the page's own address, without what follows a "?" or a "#")
   set the itemDelimiter to "#"
   put item 1 of tUrl into tUrl
   set the itemDelimiter to "?"
   put item 1 of tUrl into tUrl
   set the itemDelimiter to "/"
   if the number of items of tUrl > 3 then
      -- "https://example.org/app/remote.lc": the link takes the page's place
      put pLink into item -1 of tUrl
      return tUrl
   end if
   return tUrl & "/" & pLink
end remoteLinkUrl

----------------------------------------------------------------------

private command brcSetError pCode, pMessage, pStatus, pRef
   put empty into sError
   put pCode into sError["code"]
   put pMessage into sError["message"]
   put pStatus into sError["status"]
   if pRef is not empty then put pRef into sError["ref"]
end brcSetError

-- A call the server refuses for its token (none yet, or an old one) is
-- sent once more with a new token. A call that may be sent again
-- (remoteSetRetries) goes under a key, pKey or one made here, the same
-- each time: the server then runs a handler its page names with
-- remoteOnce once.
private function brcInvoke pName, pParamsJSON, pConn, pKey, pPlace, pFile
   local tValue, tTry, tUrl, tWait, tRetries
   put sConn[pConn]["url"] into tUrl
   put sConn[pConn]["retryWait"] into tWait
   put 0 into tRetries
   if brcMayRetry(pName, pConn) then put sConn[pConn]["retries"] into tRetries
   if tRetries > 0 and pKey is empty then put brcRandomKey() into pKey
   put brcSendTwice(pName, pParamsJSON, pConn, pKey, pPlace, pFile) into tValue
   -- a call that got no answer, sent again where remoteSetRetries asks;
   -- and one the server says it is still working on (the first try)
   repeat with tTry = 1 to tRetries
      if sError["code"] is not among the items of "network,timeout,once_running" then exit repeat
      -- (calls made meanwhile are told "busy", as while one is on its way)
      put true into sBusy
      wait tWait milliseconds with messages
      put false into sBusy
      if sConn[pConn]["url"] is not tUrl then exit repeat
      put tWait * 2 into tWait
      put brcSendTwice(pName, pParamsJSON, pConn, pKey, pPlace, pFile) into tValue
   end repeat
   return tValue
end brcInvoke

private function brcSendTwice pName, pParamsJSON, pConn, pKey, pPlace, pFile
   local tValue
   put brcSend(pName, pParamsJSON, pConn, pKey, pPlace, pFile) into tValue
   if sError["code"] is "csrf" then
      get brcSend("remote.hello", empty, pConn)
      if sError["code"] is empty then
         put brcSend(pName, pParamsJSON, pConn, pKey, pPlace, pFile) into tValue
      end if
   end if
   return tValue
end brcSendTwice

-- True when remoteSetRetries lets the call pName of pConn be sent again.
private function brcMayRetry pName, pConn
   if sConn[pConn]["retries"] is empty or sConn[pConn]["retries"] < 1 then return false
   if sConn[pConn]["retryCalls"] is empty then return true
   return pName is among the items of sConn[pConn]["retryCalls"]
end brcMayRetry

-- A key nobody can guess, of the system's random numbers: 32 letters
-- and digits. Empty where the engine cannot make them (randomBytes
-- needed the security library before OXT-Beyond, and threw without
-- it): a call that is sent again then goes without a key, as every
-- call did before there were keys.
private function brcRandomKey
   local tBytes, tHex, tError
   try
      put randomBytes(16) into tBytes
   catch tError
      return empty
   end try
   if the number of bytes in tBytes is not 16 then return empty
   get binaryDecode("H*", tBytes, tHex)
   return tHex
end brcRandomKey

-- True for a key a call can go under.
private function brcCallKey pKey
   if pKey is an array then return false
   return matchText(pKey, "^[A-Za-z0-9_-]{16,128}\z")
end brcCallKey

-- One call as it is written in a request: its name, its parameters and
-- its key, where it has them; and for an upload, which parameter the
-- file after the call is.
private function brcCallJSON pName, pParamsJSON, pKey, pPlace
   local tJSON
   put quote & "call" & quote & ":" & jsonEncode(pName, "string") into tJSON
   if pParamsJSON is not empty then
      put "," & quote & "params" & quote & ":" & pParamsJSON after tJSON
   end if
   if pKey is not empty then
      put "," & quote & "once" & quote & ":" & jsonEncode(pKey, "string") after tJSON
   end if
   if pPlace is not empty then
      put "," & quote & "file" & quote & ":" & (pPlace + 0) after tJSON
   end if
   return tJSON
end brcCallJSON

-- Whether the server of pConn takes uploads (a file after its call, as
-- it is): true or false, asked once for a connection with a hello sent
-- the way an upload is and no file after it. A server that has uploads
-- answers it as any hello, and with the session's token, so that a
-- large file is not sent to be refused for want of one; a server from
-- before answers that it takes JSON alone. Empty, with the error set,
-- when the server could not be asked.
private function brcTakesUploads pConn
   local tData, tUrl
   if sConn[pConn]["uploads"] is not empty then return sConn[pConn]["uploads"]
   put sConn[pConn]["url"] into tUrl
   put brcPost("{" & quote & "v" & quote & ":" & kProtocol & "," & brcCallJSON("remote.hello", "[null]", empty, 1) & "}", pConn, true, empty) into tData
   if tData is not an array then return empty
   if tData["ok"] is true then
      put true into tData
   else if tData["error"]["code"] is "content_type" then
      put false into tData
   else
      brcSetError tData["error"]["code"], tData["error"]["message"], tData["error"]["status"], tData["error"]["ref"]
      if sError["code"] is empty then put "failed" into sError["code"]
      return empty
   end if
   if sConn[pConn]["url"] is tUrl then put tData into sConn[pConn]["uploads"]
   return tData
end brcTakesUploads

-- Sends the calls of pCalls at the places pPlaces (a line each) as one
-- request and files the answer to each in xAnswers, at its call's
-- place. sError is empty when the server answered the request.
private command brcBatchAsk pCalls, pPlaces, pConn, @xAnswers
   local tBody, tPlace, tData, tCount, tIndex, tOne, tAnswer
   put "{" & quote & "v" & quote & ":" & kProtocol & "," & quote & "calls" & quote & ":[" into tBody
   repeat for each line tPlace in pPlaces
      if tCount > 0 then put "," after tBody
      add 1 to tCount
      put "{" & brcCallJSON(pCalls[tPlace]["call"], pCalls[tPlace]["params"], pCalls[tPlace]["key"]) & "}" after tBody
   end repeat
   put "]}" after tBody
   put brcPost(tBody, pConn) into tData
   if tData is not an array then exit brcBatchAsk
   if tData["ok"] is not true then
      brcSetError tData["error"]["code"], tData["error"]["message"], tData["error"]["status"], tData["error"]["ref"]
      if sError["code"] is empty then put "failed" into sError["code"]
      exit brcBatchAsk
   end if
   if tData["results"] is not an array or the number of elements of tData["results"] is not tCount then
      brcSetError "bad_answer", "The server did not answer as a Beyond Remote server.", 0
      exit brcBatchAsk
   end if
   put 0 into tIndex
   repeat for each line tPlace in pPlaces
      add 1 to tIndex
      put tData["results"][tIndex] into tOne
      put empty into tAnswer
      if tOne["ok"] is true then
         put true into tAnswer["ok"]
         put tOne["result"] into tAnswer["value"]
      else
         put false into tAnswer["ok"]
         put tOne["error"]["code"] into tAnswer["code"]
         if tAnswer["code"] is empty then put "failed" into tAnswer["code"]
         put tOne["error"]["message"] into tAnswer["message"]
         put tOne["error"]["status"] into tAnswer["status"]
         if tOne["error"]["ref"] is not empty then put tOne["error"]["ref"] into tAnswer["ref"]
      end if
      put tAnswer into xAnswers[tPlace]
   end repeat
end brcBatchAsk

-- The places among pPlaces whose answer failed with the code pCode.
private function brcBatchPlaces pAnswers, pPlaces, pCode
   local tPlace, tFound
   repeat for each line tPlace in pPlaces
      if pAnswers[tPlace]["ok"] is false and pAnswers[tPlace]["code"] is pCode then
         put tPlace & return after tFound
      end if
   end repeat
   return tFound
end brcBatchPlaces

-- Sends a call on the connection pConn (its name, empty for the
-- default), and keeps what the answer gave in that connection's state,
-- whichever is in use by the time the answer comes.
private function brcSend pName, pParamsJSON, pConn, pKey, pPlace, pFile
   local tData, tJSON
   put "{" & quote & "v" & quote & ":" & kProtocol & "," & brcCallJSON(pName, pParamsJSON, pKey, pPlace) & "}" into tJSON
   put brcPost(tJSON, pConn, pPlace is not empty, pFile) into tData
   if tData is not an array then return empty
   if tData["ok"] is not true then
      brcSetError tData["error"]["code"], tData["error"]["message"], tData["error"]["status"], tData["error"]["ref"]
      if sError["code"] is empty then put "failed" into sError["code"]
      return empty
   end if
   return tData["result"]
end brcSend

-- Sends the request pBody on the connection pConn and returns the
-- server's answer as it wrote it, an array; empty, with the error set,
-- when there was none. What the answer gave to keep (the session's
-- token, a sign-in token, cookies) is kept. For an upload (pUpload is
-- true) the request is the call's length in bytes, a line's end, the
-- call, and the bytes of pFile.
private function brcPost pBody, pConn, pUpload, pFile
   local tBody, tHeaders, tOldHeaders, tAnswer, tResult, tData, tShape, tName, tCookie, tError, tStatus, tHTTPStatus
   local tUrl, tMode, tToken, tSignIn, tCookies, tKeep, tTimeout, tOldTimeout, tFollowed

   -- a call made while another waits for its answer (a button pressed
   -- twice, a timer): libURL would refuse it, and the first call's error
   -- must stay the first call's
   if sBusy is true then
      return brcBusy()
   end if
   put empty into sError
   put sConn[pConn]["url"] into tUrl
   put sConn[pConn]["mode"] into tMode
   put sConn[pConn]["token"] into tToken
   put sConn[pConn]["signIn"] into tSignIn
   put sConn[pConn]["cookies"] into tCookies
   put sConn[pConn]["timeout"] into tTimeout
   if tUrl is empty then
      brcSetError "not_connected", "remoteConnect has not named a server.", 0
      return empty
   end if

   put textEncode(pBody, "UTF-8") into tBody
   if pUpload is true then
      -- (bytes after bytes: nothing of the file is read as text)
      put textEncode((the number of bytes in tBody) & numToChar(10), "UTF-8") before tBody
      put pFile after tBody
      put "Content-Type: application/octet-stream" into tHeaders
   else
      put "Content-Type: application/json" into tHeaders
   end if
   put return & "X-Beyond-Remote:" && kProtocol & return & \
         "X-Beyond-Remote-Errors: body" after tHeaders
   if tMode is "token" then
      put return & "X-Beyond-Remote-Auth: token" after tHeaders
      if tSignIn is not empty then
         put return & "X-Beyond-Token:" && tSignIn after tHeaders
      end if
   else if tToken is not empty then
      put return & "X-Beyond-CSRF:" && tToken after tHeaders
   end if
   -- a browser keeps the cookies of a web standalone itself
   if tMode is not "token" and the platform is not "HTML5" and tCookies is an array then
      repeat for each key tName in tCookies
         if tCookie is not empty then put "; " after tCookie
         put tName & "=" & tCookies[tName] after tCookie
      end repeat
      put return & "Cookie:" && tCookie after tHeaders
   end if

   put the httpHeaders into tOldHeaders
   set the httpHeaders to tHeaders
   -- (the browser of a web standalone keeps its own limits)
   if tTimeout is not empty and the platform is "HTML5" then put empty into tTimeout
   if tTimeout is not empty then
      put the socketTimeoutInterval into tOldTimeout
      set the socketTimeoutInterval to round(tTimeout * 1000)
   end if
   -- a call never goes on to where a redirect leads: the sign-in token
   -- and the session's cookie would go with it
   put brcStopRedirects() into tFollowed
   put true into sBusy
   try
      post tBody to url tUrl
      put it into tAnswer
      put the result into tResult
   catch tError
      put empty into tAnswer
      put tError into tResult
   end try
   put false into sBusy
   brcRestoreRedirects tFollowed
   if tTimeout is not empty then set the socketTimeoutInterval to tOldTimeout
   set the httpHeaders to tOldHeaders
   -- a call refused as "busy" while this one waited left its error
   put empty into sError

   -- (a connection forgotten or made again while this call waited keeps
   -- nothing of its answer)
   put sConn[pConn]["url"] is tUrl into tKeep
   if tMode is not "token" and the platform is not "HTML5" and tKeep then
      brcKeepCookies pConn
   end if

   try
      put jsonDecodeWithShape(textDecode(tAnswer, "UTF-8"), tShape) into tData
   catch tError
      put empty into tData
   end try
   if tData is not an array or tData["v"] is not kProtocol then
      -- the HTTP status, 0 when none came: a result that is not empty names
      -- it ("error 403 Forbidden"; on Android and in a web page, whose
      -- engines give a script none of that page, "403 Forbidden")
      if tResult is empty then
         put 200 into tHTTPStatus
      else if not matchText(line 1 of tResult, "^(?:error )?([1-5][0-9][0-9])\b", tHTTPStatus) then
         put 0 into tHTTPStatus
      end if
      if matchText(line 1 of tResult, "^error (30[12378])\b", tStatus) then
         -- (not sent again as a call that got no answer is: the same
         -- address answers the same)
         brcSetError "redirect", "The server's address answers with a redirect. Connect to the address it leads to.", tStatus
      else if tAnswer is empty and tTimeout is not empty and tResult contains "timeout" then
         brcSetError "timeout", "The server did not answer in time.", 0
      else if tAnswer is empty and tResult is not empty then
         -- (the engine's own words, "error" or "error socket is not
         -- open", say little to a user: they go after plain ones. "error"
         -- alone (Windows: "error select error"; macOS: "error Error 32 on
         -- socket") says nothing: no server
         -- took the connection, or the one that did closed it with no
         -- answer)
         put word 1 to -1 of line 1 of tResult into tResult
         if tResult is among the items of "error,error select error,error socket is not open" \
               or matchText(tResult, "^error Error [0-9]+ on socket\z") then put "no answer from" && brcServerName(tUrl) into tResult
         brcSetError "network", "The server could not be reached (" & tResult & ").", tHTTPStatus
      else
         -- (what came instead says why: the web server's own page, or that
         -- of a service in front of it. It is kept for whoever sets the
         -- server up, beside the words for the user)
         brcSetError "bad_answer", "The server did not answer as a Beyond Remote server.", tHTTPStatus
         put char 1 to kAnswerKept of textDecode(byte 1 to 4 * kAnswerKept of tAnswer, "UTF-8") into sError["answer"]
      end if
      return empty
   end if
   -- (each goes out again as a header's value: one that is not plain
   -- letters, digits and marks, a line break in it say, is not taken)
   if tKeep and tData["csrf"] is not empty and brcPlainToken(tData["csrf"]) then
      put tData["csrf"] into sConn[pConn]["token"]
   end if
   if tKeep and tMode is "token" and tData["token"] is not empty and brcPlainToken(tData["token"]) then
      put tData["token"] into sConn[pConn]["signIn"]
   end if
   return tData
end brcPost

-- The server an address names, with its port when it says one, and
-- without a name and password written before it.
private function brcServerName pUrl
   set the itemDelimiter to "/"
   put item 3 of pUrl into pUrl
   set the itemDelimiter to "?"
   put item 1 of pUrl into pUrl
   set the itemDelimiter to "@"
   put item -1 of pUrl into pUrl
   if pUrl is empty then return "the server"
   return pUrl
end brcServerName

-- libURL follows some redirects by itself, and sends the request's
-- headers on: for a call those hold the sign-in token or the session's
-- cookie. Following is turned off while a call is on its way and put
-- back after, where libURL can say what it was (OXT-Beyond's can:
-- libUrlFollowsHttpRedirects). Where it cannot, or where the engine
-- does not go through libURL at all (a phone, a browser), nothing is
-- changed; a browser never shows a page's script where it was led.
-- Returns what to put back: true, or empty for nothing.
private function brcStopRedirects
   local tFollowed, tError
   if the platform is "HTML5" then return empty
   try
      put libUrlFollowsHttpRedirects() into tFollowed
      if tFollowed is not true then return empty
      libUrlFollowHttpRedirects false
   catch tError
      return empty
   end try
   return true
end brcStopRedirects

private command brcRestoreRedirects pFollowed
   local tError
   if pFollowed is not true then exit brcRestoreRedirects
   try
      libUrlFollowHttpRedirects true
   catch tError
   end try
end brcRestoreRedirects

-- True for a name a connection may have.
private function brcConnectionName pName
   if pName is an array then return false
   return matchText(pName, "^[A-Za-z0-9._-]{1,64}\z")
end brcConnectionName

-- The ids of the calls still queued, in their order.
private function brcQueueIds
   local tIds, tId
   repeat for each key tId in sQueue
      put tId & return after tIds
   end repeat
   sort lines of tIds numeric
   return line 1 to -1 of tIds
end brcQueueIds

-- True for a token that can go out as the value of a header.
private function brcPlainToken pToken
   if pToken is an array then return false
   return matchText(pToken, "^[A-Za-z0-9._~+/=-]{1,512}\z")
end brcPlainToken

-- The answer to a call made while another is on its way: remoteError()
-- is "busy" until the call that is running ends, which then sets it.
private function brcBusy
   brcSetError "busy", "Another call is waiting for its answer.", 0
   return empty
end brcBusy

private command brcPumpSoon
   if sPumping is not empty then exit brcPumpSoon
   put "pending" into sPumping
   send "brcPump" to me in 0 milliseconds
end brcPumpSoon

-- Sends the next waiting call and tells its target the answer. One call
-- a message, so the engine handles what the user did in between.
on brcPump
   local tId, tCall, tValue, tCode, tMessage, tError
   put empty into sPumping
   if sQueueOrder is empty then exit brcPump
   if sBusy is true then
      -- a call of remoteCall is running (this message came while it
      -- waited): after it
      put "pending" into sPumping
      send "brcPump" to me in 50 milliseconds
      exit brcPump
   end if
   put line 1 of sQueueOrder into tId
   delete line 1 of sQueueOrder
   put sQueue[tId] into tCall
   delete variable sQueue[tId]
   put "sending" into sPumping
   put brcInvoke(tCall["call"], tCall["params"], tCall["conn"], tCall["key"]) into tValue
   put empty into sPumping
   put sError["code"] into tCode
   put sError["message"] into tMessage
   if sQueueOrder is not empty then brcPumpSoon
   if exists(tCall["target"]) then
      try
         dispatch tCall["message"] to tCall["target"] with tId, tValue, tCode, tMessage
      catch tError
         -- the target's own error: the calls behind this one still go
      end try
   end if
end brcPump

-- Keeps the cookies the server's answer set, for the next call. libURL
-- gives the answer's headers; an engine without it keeps no session.
private command brcKeepCookies pConn
   local tHeaders, tLine, tPair, tName
   try
      put libURLLastRHHeaders() into tHeaders
   catch tError
      exit brcKeepCookies
   end try
   repeat for each line tLine in tHeaders
      if not (tLine begins with "Set-Cookie:") then next repeat
      delete char 1 to 11 of tLine
      set the itemDelimiter to ";"
      put word 1 to -1 of item 1 of tLine into tPair
      set the itemDelimiter to "="
      put item 1 of tPair into tName
      if tName is empty then next repeat
      put item 2 to -1 of tPair into sConn[pConn]["cookies"][tName]
   end repeat
end brcKeepCookies
