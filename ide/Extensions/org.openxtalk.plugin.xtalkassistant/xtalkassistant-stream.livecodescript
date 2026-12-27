script "org.openxtalk.plugin.xtalkassistant-stream"
-- OXT-Beyond: answers as they are written, for the xTalk Assistant.
--
-- The core (xtalkassistant-core.livecodescript) asks a provider through
-- libURL, which gives an answer when all of it has come: minutes in which
-- the window could show nothing. This library asks for the same answer as
-- a stream (server-sent events), tells the window what there is of it so
-- far, and gives the core the whole answer as the provider would have
-- sent it in one piece. So everything after it (xtaParseReply, the tools,
-- what goes back to the model) is the same either way.
--
-- It is only the Assistant's: the xTalk MCP Bridge carries the core and
-- not this. The core calls it when it is there and the settings ask for
-- it (xtaAsk). It uses the core's JSON handlers, so both have to be in
-- use.
--
-- Its layers, each with a part below:
--    "One request"      a POST over a socket of the engine's, with
--                       messages, so that the IDE goes on working
--    "The way there"    whether it may go straight to its server
--    "HTTP"             the head of the answer, and its body: in chunks,
--                       of a given length, or up to the connection's end
--    "Events"           server-sent events out of the body
--    "The answer"       a provider's events put together into the answer
--
-- What it cannot do it leaves to libURL, by saying the request was not
-- sent ("unsent"): an engine without sockets, a proxy, a connection that
-- could not be made or secured. libURL then gets through by settings of
-- its own, or says what is wrong as it always has. A request whose last
-- part was written is never sent again from here: the provider may have
-- begun to charge for it.
--
-- The headers of a request, with the key, are only ever in the local
-- variables of the handlers that write it: they are gone when the request
-- ends, however it ends. The script locals below have what came back.
--
-- Public handlers:
--    xtaStreamPost(pProvider, pUrl, pHeaders, pBody, pWait, pTell)
--                                          one request and its answer
--    xtaStreamCancel()                     ends the request that waits for
--                                          its answer, for Stop
--    xtaStreamParse(pProvider, pBytes, pPiece)
--                                          an answer's bytes as
--                                          xtaStreamPost reads them
--    xtaStreamRefuse pUrl, pModel, pWhat, xtaStreamRefused(pUrl, pModel)
--                                          what a server would not take
--    xtaStreamForget                       forgets that, and ends what is
--                                          under way: before this library
--                                          is taken out of use
--    xtaStreamProxySign(pText)             whether a computer's settings
--                                          name a proxy
--    xtaStreamOpened, xtaStreamWrote, xtaStreamGot, xtaStreamBeat
--                                          its messages to itself

-- The execution errors of a script that the user stopped as it ran
-- (Control-period, Command-period on a Mac), as in the build library
constant kAbortErrors = "98,160,171,240,251,324,470,488,538,604,624"
-- How long the connection may take to be made, and then to be secured,
-- before the request is left to libURL (which waits longer)
constant kConnectSeconds = 15
-- A connection that ended this soon, in milliseconds, before anything went
-- over it, is made again this often at most (xtsPost says why)
constant kQuickMilliseconds = 200
constant kConnectTries = 3
-- How much of a request is written at a time: the socket is closed at
-- once when the user presses Stop, and then what was handed over whole
-- would still go out
constant kBlockBytes = 65536
-- How much of an answer is read before the IDE gets its turn again, when
-- a lot of it has come at once
constant kPieceBytes = 32768
-- The window is told what there is so far this often at most, in
-- milliseconds, and less often when it takes long to show it
constant kTellMilliseconds = 150
-- An answer that has given its reason to stop is taken as whole when
-- nothing more came for this long (a server that does not end its stream)
constant kLastWordMilliseconds = 5000
-- How long a socket that is not open any more may still have messages to
-- come (xtsIsGone)
constant kGoneMilliseconds = 400
-- Whether the handler that waits for an answer is still there is looked
-- at this often
constant kBeatMilliseconds = 500
-- The longest head of an answer, and the longest line of a chunk's size,
-- that are believed
constant kHeadBytes = 262144
constant kSizeBytes = 4096
-- The name every socket of this library ends with, before its number:
-- "host:port|xtaStream12"
constant kSocketMark = "xtaStream"

-- The socket of the request that waits for its answer (empty when none
-- does), how many sockets there were, and the pending message that looks
-- whether anyone still waits (xtaStreamBeat)
local sSocket, sSockets, sBeat
-- What its messages said, for the handler that waits: that there is
-- something to look at; that the connection was made; how many of its
-- writes are done; what came and is not read yet; that something came
-- since it last looked; how the connection ended ("closed", or the
-- engine's words); and that Stop ended it
local sNews, sOpened, sWrote, sCame, sHeard, sEnded, sStopped
-- What a server would not take, by address and model (xtaStreamRefuse)
local sRefused
-- Whether this computer's settings name a proxy, once looked at
local sProxySet

--------------------------------------------------------------------------------
-- One request

-- Posts pBody (text) to pUrl with the header lines pHeaders, and returns
-- when the answer has come, as the core's xtaHttp does: an array with
-- "status" (empty when no answer came), "body" (text: of a streamed
-- answer, the JSON it would have been unstreamed), "headers", "error"
-- (why there was no answer) and "stopped" (true when xtaStreamCancel
-- ended it). Also:
--    unsent     true when nothing of it was done, and libURL is to do it
--    streamed   true when the answer came as events
--    changed    true when the answer had something added to it that is not
--               known here: it is not to go back as Anthropic's "blocks"
--    written    the text of an answer that was stopped or broke off, as
--               far as it came, with "thinking", the summary of what the
--               model thought before it
--    lost       true when the connection ended before the answer did
-- pWait is how many seconds may pass without anything coming. pTell, when
-- given, is who is told what there is so far, a few times a second at
-- most: "message" is sent to "object" with an array, which has "text",
-- "thinking", "doing" ("thinking", "writing" or "tool") and "tool" (the
-- name of the tool whose call is being written).
function xtaStreamPost pProvider, pUrl, pHeaders, pBody, pWait, pTell
   local tAnswer, tError, tSent, tState, tStopped
   if sSocket is not empty and xtsWaiting() > 1 then
      -- (one answer at a time: the one that waits is left alone)
      put "The assistant is still waiting for the answer to another question. Try again when that one is done." into tAnswer["error"]
      return tAnswer
   end if
   -- What a request left whose handler was ended by an "exit to top"
   xtsClear
   put false into tSent
   try
      put xtsPost(pProvider, pUrl, pHeaders, pBody, pWait, pTell, tSent, tState) into tAnswer
      put empty into tError
   catch tError
      put empty into tAnswer
   end try
   if tError is not empty then
      -- (what was written so far is kept, as when the connection is lost.
      -- The keys that stop a script stop the wait for the answer, which is
      -- what Stop does)
      put item 1 of line 1 of tError is among the items of kAbortErrors into tStopped
      if tSent is not true and not tStopped then
         put true into tAnswer["unsent"]
      else if tStopped then
         put xtsAnswer(tState, "stopped") into tAnswer
      else
         xtsKeep tState, tAnswer
         put "The answer could not be read:" && line 1 of tError into tAnswer["error"]
      end if
   end if
   xtsClear
   return tAnswer
end xtaStreamPost

-- Ends the request that is waiting for its answer, for Stop: its
-- connection is closed at once, and xtaStreamPost returns, "stopped", with
-- what was written so far. True when there was one.
function xtaStreamCancel
   if sSocket is empty then
      return false
   end if
   put true into sStopped
   put true into sNews
   xtsHangUp
   return true
end xtaStreamCancel

-- Before this library is taken out of use
command xtaStreamForget
   get xtaStreamCancel()
   put empty into sRefused
   put empty into sProxySet
end xtaStreamForget

-- The request itself. xSent becomes true when its last part is about to
-- be written: from then on it is never sent again. xState is what was read
-- of the answer, for when an error ends this. (The waiting is done
-- here and not in xtaStreamPost, as the engine's list of the handlers
-- that are waiting leaves out the innermost: see xtsWaiting.)
private function xtsPost pProvider, pUrl, pHeaders, pBody, pWait, pTell, @xSent, @xState
   local tParts, tFirst, tWhole, tFrom, tLength, tBlocks, tPiece
   local tTries, tWhy, tNow, tThen, tSilent, tTold, tNext, tEnd, tGone
   put xtsUrlParts(pUrl) into tParts
   if tParts is empty or pBody is empty or the platform is "HTML5" or not xtsDirect(pUrl, tParts["host"]) then
      return xtsUnsent()
   end if
   if not (pWait is a number and pWait > 0) then
      put 600 into pWait
   end if
   put textEncode(pBody, "UTF-8") into pBody
   put the number of bytes of pBody into tLength
   put textEncode(xtsHead(tParts, pHeaders, tLength), "UTF-8") into tFirst
   put empty into pHeaders
   -- LiveCode writes nothing more to a secure connection once the server
   -- has sent something with no data in it (TLS 1.3 session tickets, right
   -- after the connection is secured), but it goes on with what it has
   -- begun. So there all of the request is one write, as it is libURL's.
   put (tParts["secure"] and not (the version contains "Beyond")) into tWhole
   if tWhole then
      put pBody after tFirst
      put empty into pBody
      put 0 into tLength
   end if

   -- The connection, and the first write. In LiveCode, and in OXT-Beyond up
   -- to 0.2.10, a socket that is opened right after another was closed can
   -- be told what was meant for that one, and ends at once. The one after it
   -- is not.
   put 0 into tTries
   repeat until xtsConnected(tParts, tFirst, tWhole, pWait, tWhy, xSent)
      add 1 to tTries
      if tWhy is "time" then
         exit repeat
      end if
      if tWhy is not "at once" or tTries > kConnectTries then
         return xtsUnsent()
      end if
      wait 20 milliseconds with messages
   end repeat
   put empty into tFirst

   -- The rest of it. A connection that ended before the engine said that
   -- all was written has not carried all of it, so libURL may ask. But one
   -- that is only slow might still do so.
   put 1 into tBlocks
   put 1 into tFrom
   repeat while tFrom <= tLength
      put byte tFrom to tFrom + kBlockBytes - 1 of pBody into tPiece
      add kBlockBytes to tFrom
      if tFrom > tLength then
         put empty into pBody
         put true into xSent
      end if
      write tPiece to socket sSocket with message "xtaStreamWrote"
      put empty into tPiece
      add 1 to tBlocks
      if not xtsAwait(tBlocks, pWait) then
         if sStopped is true or sEnded is not empty then
            return xtsUnsent()
         end if
         exit repeat
      end if
   end repeat

   -- The answer
   xtsBegin xState, pProvider
   if sWrote >= tBlocks then
      -- (nothing is read before all is written: LiveCode takes a certificate
      -- for another host when a read is waiting as the connection is being
      -- secured)
      read from socket sSocket with message "xtaStreamGot"
   else if sSocket is among the lines of the openSockets then
      put "time" into tEnd
   else
      -- (another script closed it: see below)
      put "closed" into tEnd
   end if
   put 0 into tSilent
   put 0 into tTold
   put 0 into tNext
   put the milliseconds into tThen
   repeat while tEnd is empty
      -- (said before anything is looked at, so that what comes meanwhile
      -- is looked at next)
      put false into sNews
      if sStopped is true then
         put "stopped" into tEnd
         exit repeat
      end if
      -- What came, a part at a time when it is a lot (the IDE stood still
      -- for a while, in a dialog of another script's)
      if sCame is not empty then
         if the number of bytes of sCame > kPieceBytes then
            put byte 1 to kPieceBytes of sCame into tPiece
            delete byte 1 to kPieceBytes of sCame
            put true into sNews
         else
            put sCame into tPiece
            put empty into sCame
         end if
         xtsFeed xState, tPiece
         put empty into tPiece
      end if
      if xState["done"] is true then
         put "done" into tEnd
         exit repeat
      end if
      if sCame is empty and sEnded is not empty then
         put "closed" into tEnd
         exit repeat
      end if

      -- How long nothing came. Counted in small steps, so that a computer
      -- that slept, or a clock that was set, does not end the request.
      put the milliseconds into tNow
      if sHeard is true then
         put false into sHeard
         put 0 into tSilent
      else
         add max(0, min(tNow - tThen, 2000)) to tSilent
      end if
      put tNow into tThen
      if tSilent >= pWait * 1000 then
         put "time" into tEnd
         exit repeat
      end if
      if xState["over"] is true and tSilent >= kLastWordMilliseconds then
         put "done" into tEnd
         exit repeat
      end if
      if tSilent >= 1000 and sCame is empty and xtsIsGone(tGone) then
         put "closed" into tEnd
         exit repeat
      end if

      if xState["news"] is true and pTell is an array and (tNow >= tNext or tNow < tTold) then
         put false into xState["news"]
         xtsTell pTell, xState
         put the milliseconds into tTold
         put tTold + max(kTellMilliseconds, 3 * (tTold - tNow)) into tNext
      end if

      if sCame is not empty then
         wait 0 milliseconds with messages
      else
         put the milliseconds + 500 into tNow
         if xState["news"] is true and pTell is an array then
            put min(tNow, max(tNext, the milliseconds)) into tNow
         end if
         wait until sNews is true or the milliseconds >= tNow with messages
      end if
   end repeat
   xtsHangUp
   return xtsAnswer(xState, tEnd)
end xtsPost

-- Opens a socket to the server that pParts is the address of and writes
-- pFirst to it: the head of the request, or all of it (pWhole). True when
-- the engine says that it was written, which for a secure connection it
-- only does when the server's certificate is good: it secures the
-- connection with the first write, and writes nothing when it refuses.
-- (It takes the name of the host it checks for from the socket's name, up
-- to the colon.) Otherwise xWhy is "at once" when the connection ended
-- right away, "time" when all of the request is with the engine and may
-- still go, or empty.
private function xtsConnected pParts, pFirst, pWhole, pWait, @xWhy, @xSent
   local tThen, tError
   put empty into xWhy
   if sStopped is true then
      return false
   end if
   xtsClear
   add 1 to sSockets
   put pParts["host"] & ":" & pParts["port"] & "|" & kSocketMark & sSockets into sSocket
   send "xtaStreamBeat" to me in kBeatMilliseconds milliseconds
   put the result into sBeat
   put the milliseconds into tThen
   if pParts["secure"] then
      open secure socket to sSocket with message "xtaStreamOpened" with verification
   else
      open socket to sSocket with message "xtaStreamOpened"
   end if
   put the result into tError
   if tError is not empty then
      return false
   end if
   if xtsAwait(0, min(kConnectSeconds, pWait)) then
      if pWhole then
         put true into xSent
      end if
      write pFirst to socket sSocket with message "xtaStreamWrote"
      put empty into pFirst
      if not pWhole then
         put min(kConnectSeconds, pWait) into pWait
      end if
      if xtsAwait(1, pWait) then
         return true
      end if
      if pWhole and sEnded is empty and sStopped is not true then
         put "time" into xWhy
         return false
      end if
   end if
   -- (a certificate that was refused is refused the next time too: the
   -- engine says "Error with certificate ...", or "application verification
   -- failure" when it is for another host)
   if sEnded is not empty and the milliseconds - tThen < kQuickMilliseconds and \
         not (sEnded contains "certificate") and not (sEnded contains "verification") then
      put "at once" into xWhy
   end if
   return false
end xtsConnected

-- Waits, for pSeconds at most, until the connection has been made
-- (pWrites is 0) or that many writes are done; false when it was not to
-- be: the time was up, the connection ended or Stop was pressed
private function xtsAwait pWrites, pSeconds
   local tUntil, tSilent, tThen, tNow, tGone
   put 0 into tSilent
   put the milliseconds into tThen
   repeat forever
      put false into sNews
      if sStopped is true then
         return false
      end if
      if (pWrites is 0 and sOpened is true) or (pWrites > 0 and sWrote >= pWrites) then
         return true
      end if
      if sEnded is not empty then
         return false
      end if
      put the milliseconds into tNow
      add max(0, min(tNow - tThen, 2000)) to tSilent
      put tNow into tThen
      if tSilent >= pSeconds * 1000 then
         return false
      end if
      if tSilent >= 1000 and xtsIsGone(tGone) then
         return false
      end if
      put tNow + 250 into tUntil
      wait until sNews is true or the milliseconds >= tUntil with messages
   end repeat
end xtsAwait

-- True when the socket was closed by another script ("resetAll" of
-- libURL's closes them all, and says so to nobody). A socket that the
-- server closed is not among the openSockets either, from the moment the
-- engine has read its last bytes, and the messages that bring those, and
-- say that it closed, are still to come: so it counts as gone only when it
-- has been for a while with none (xSince is since when; the caller keeps
-- it). Before, an answer that came whole after a second or more of
-- silence, from a server that closed the connection after it, was now and
-- then lost.
private function xtsIsGone @xSince
   local tNow
   if sSocket is among the lines of the openSockets then
      put empty into xSince
      return false
   end if
   put the milliseconds into tNow
   if xSince is empty or tNow < xSince then
      put tNow into xSince
   end if
   return tNow - xSince >= kGoneMilliseconds
end xtsIsGone

-- What xtaStreamPost returns when libURL is to do it; or, when Stop was
-- pressed meanwhile, that nothing more is to be done
private function xtsUnsent
   local tAnswer
   if sStopped is true then
      put true into tAnswer["stopped"]
      put "The request was stopped." into tAnswer["error"]
   else
      put true into tAnswer["unsent"]
   end if
   return tAnswer
end xtsUnsent

-- Closes the socket of the request, when it is still open
private command xtsHangUp
   if sSocket is not empty and sSocket is among the lines of the openSockets then
      close socket sSocket
   end if
end xtsHangUp

-- Leaves nothing of a request: its socket closed, and what it said
private command xtsClear
   xtsHangUp
   if sBeat is not empty then
      cancel sBeat
   end if
   put empty into sBeat
   put empty into sSocket
   put false into sNews
   put false into sOpened
   put 0 into sWrote
   put empty into sCame
   put false into sHeard
   put empty into sEnded
   put false into sStopped
end xtsClear

-- How many calls of xtaStreamPost are waiting. The engine lists the
-- handlers that called another and wait for it to return, so the one that
-- asks counts itself when it is xtaStreamPost.
private function xtsWaiting
   local tLine, tCount
   put 0 into tCount
   repeat for each line tLine in the executionContexts
      if item -2 of tLine is "xtaStreamPost" then
         add 1 to tCount
      end if
   end repeat
   return tCount
end xtsWaiting

-- While a request is under way: when nothing waits for it any more (an
-- "exit to top" ended the handler that did), its connection is closed.
on xtaStreamBeat
   put empty into sBeat
   if sSocket is empty then
      exit xtaStreamBeat
   end if
   if xtsWaiting() is 0 then
      xtsClear
      exit xtaStreamBeat
   end if
   send "xtaStreamBeat" to me in kBeatMilliseconds milliseconds
   put the result into sBeat
end xtaStreamBeat

-- The socket's messages. They only note what they say: the handler that
-- waits does the rest. One of an older socket says nothing here.
on xtaStreamOpened pSocket
   if pSocket is not sSocket then
      exit xtaStreamOpened
   end if
   put true into sOpened
   put true into sNews
end xtaStreamOpened

on xtaStreamWrote pSocket
   if pSocket is not sSocket then
      exit xtaStreamWrote
   end if
   add 1 to sWrote
   put true into sNews
end xtaStreamWrote

on xtaStreamGot pSocket, pBytes
   if pSocket is not sSocket or sStopped is true then
      exit xtaStreamGot
   end if
   put pBytes after sCame
   put true into sHeard
   put true into sNews
   read from socket pSocket with message "xtaStreamGot"
end xtaStreamGot

-- The engine's own three, which every library in use hears of every
-- socket: those of other scripts go on to them.
on socketError pSocket, pError
   if not xtsOurs(pSocket) then
      pass socketError
   end if
   if pSocket is sSocket and sEnded is empty then
      put "error" && pError into sEnded
      put true into sNews
   end if
end socketError

on socketClosed pSocket
   if not xtsOurs(pSocket) then
      pass socketClosed
   end if
   if pSocket is sSocket and sEnded is empty then
      put "closed" into sEnded
      put true into sNews
   end if
end socketClosed

-- (the engine says it each time its socketTimeoutInterval goes by, and
-- closes nothing: how long to wait is counted here)
on socketTimeout pSocket
   if not xtsOurs(pSocket) then
      pass socketTimeout
   end if
end socketTimeout

private function xtsOurs pSocket
   set the itemDelimiter to "|"
   return item 2 of pSocket begins with kSocketMark
end xtsOurs

-- Tells pTell what there is of the answer so far. An error there is not
-- the answer's.
private command xtsTell pTell, @xState
   local tSoFar, tMessage, tError
   put xtsShown(xState) into tSoFar["text"]
   put xState["thinking"] into tSoFar["thinking"]
   put xState["doing"] into tSoFar["doing"]
   put xState["tool"] into tSoFar["tool"]
   if tSoFar["doing"] is "writing" and tSoFar["text"] is empty then
      -- (thinking that a local model writes into its answer: xtsShown)
      put "thinking" into tSoFar["doing"]
   end if
   put pTell["message"] into tMessage
   try
      dispatch tMessage to pTell["object"] with tSoFar
   catch tError
   end try
end xtsTell

--------------------------------------------------------------------------------
-- What servers would not take
--
-- A server may refuse to stream ("stream"), or only to count the tokens of
-- a stream ("usage", OpenAI's stream_options). It is not asked for that
-- again for this model, until the assistant is turned off.

command xtaStreamRefuse pUrl, pModel, pWhat
   put pWhat into sRefused[pUrl & tab & pModel]
end xtaStreamRefuse

function xtaStreamRefused pUrl, pModel
   return sRefused[pUrl & tab & pModel]
end xtaStreamRefused

--------------------------------------------------------------------------------
-- The way there

-- The parts of pUrl: "secure", "host", "port", "path" and "name" (the
-- host as the Host header has it); empty for one that is not written
-- plainly (a user's name in it, an address in brackets), which is
-- libURL's to read
private function xtsUrlParts pUrl
   local tParts, tScheme, tHost, tPort, tPath
   if not matchText(word 1 to -1 of pUrl, "^(?i)(https?)://([a-z0-9._-]+)(:[0-9]+)?(/[^#[:space:]]*)?$", tScheme, tHost, tPort, tPath) then
      return empty
   end if
   delete char 1 of tPort
   put (tScheme is "https") into tParts["secure"]
   put tHost into tParts["host"]
   put tHost into tParts["name"]
   if tPort is empty then
      if tParts["secure"] then
         put 443 into tPort
      else
         put 80 into tPort
      end if
   else if not (tParts["secure"] and tPort is 443) and not (not tParts["secure"] and tPort is 80) then
      put ":" & tPort after tParts["name"]
   end if
   if tPort < 1 or tPort > 65535 then
      return empty
   end if
   put tPort into tParts["port"]
   if tPath is empty then
      put "/" into tPath
   end if
   put tPath into tParts["path"]
   return tParts
end xtsUrlParts

-- The head of the request, the lines libURL would write for it: the
-- header lines after its own, and theirs instead of its where both have
-- the same
private function xtsHead pParts, pHeaders, pLength
   local tBreak, tType, tRest, tLine
   put numToChar(13) & numToChar(10) into tBreak
   put "Content-Type: application/x-www-form-urlencoded" into tType
   repeat for each line tLine in pHeaders
      if tLine begins with "Content-Type:" then
         put tLine into tType
      else if tLine is not empty then
         put tLine & tBreak after tRest
      end if
   end repeat
   return "POST" && pParts["path"] && "HTTP/1.1" & tBreak & \
         "Host:" && pParts["name"] & tBreak & \
         "User-Agent: LiveCode (" & the platform & ")" & tBreak & \
         "Content-Length:" && pLength & tBreak & \
         tType & tBreak & tRest & tBreak
end xtsHead

-- Whether the request for pUrl goes straight to its server (pHost), as
-- libURL would send it: true when no proxy applies. libURL looks for one
-- when it is first used and keeps what it found to itself; its own list of
-- its variables says it. Before its first use, any sign of a proxy in this
-- computer's settings leaves the request to it, and it finds out.
private function xtsDirect pUrl, pHost
   local tKnown, tProxy, tError
   try
      if libURLURLBypassesProxy(pUrl) is true then
         return true
      end if
   catch tError
   end try
   if the httpProxy is not empty then
      return false
   end if
   try
      put ul_TraceLocals() into tKnown
   catch tError
      put empty into tKnown
   end try
   if xtsTraced(tKnown, "lvProxyInitialized") is not "true" then
      return not xtsProxySet()
   end if
   if xtsTraced(tKnown, "lvUsePACFileForProxy") is "true" then
      -- (a script says which: "DIRECT", or "PROXY host:port" and others)
      try
         put httpProxyForURL(pUrl, pHost) into tProxy
      catch tError
         put "PROXY" into tProxy
      end try
      return word 1 of tProxy is empty or word 1 of tProxy begins with "DIRECT"
   end if
   return xtsTraced(tKnown, "lvHTTPProxy") is empty
end xtsDirect

-- The value of the variable pName in what ul_TraceLocals of libURL's says:
-- each name on a line, and its value on the next
private function xtsTraced pText, pName
   local tAt
   put return before pText
   put offset(return & pName & return, pText) into tAt
   if tAt is 0 then
      return empty
   end if
   return line 1 of (char tAt + the number of chars of pName + 2 to -1 of pText)
end xtsTraced

-- Whether this computer's settings name a proxy, or a file that says
-- which, where libURL looks for one. Looked at once.
private function xtsProxySet
   local tError, tRoot, tKey, tValue, tType, tBytes
   if sProxySet is not empty then
      return sProxySet
   end if
   put true into sProxySet
   try
      switch the platform
         case "MacOS"
            put xtaStreamProxySign(shell("scutil --proxy")) into sProxySet
            break
         case "Win32"
            put false into tValue
            repeat for each item tRoot in "HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE"
               put tRoot & "\Software\Microsoft\Windows\CurrentVersion\Internet Settings\" into tKey
               if queryRegistry(tKey & "AutoConfigURL") is not empty then
                  put true into tValue
               end if
               put empty into tBytes
               get binaryDecode("I*", queryRegistry(tKey & "ProxyEnable"), tBytes)
               if tBytes is 1 then
                  put true into tValue
               end if
               -- ("Automatically detect settings", which is on in most
               -- Windows, finds something only in a network with a domain)
               put empty into tType
               put queryRegistry(tKey & "Connections\DefaultConnectionSettings", tType) into tBytes
               if tType is "binary" then
                  put empty into tType
                  get binaryDecode("c", byte 9 of tBytes, tType)
                  if tType is an integer and (tType bitAnd 8) is 8 and \
                        (queryRegistry("HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Services\Tcpip\Parameters\Domain") is not empty \
                        or the hostName contains ".") then
                     put true into tValue
                  end if
               end if
            end repeat
            put tValue into sProxySet
            break
         default
            -- (libURL looks nowhere on Linux)
            put false into sProxySet
            break
      end switch
   catch tError
   end try
   return sProxySet
end xtsProxySet

-- Whether pText, what the Mac's "scutil --proxy" says, names a proxy for
-- the web or a file that says which: what libURL reads of it
function xtaStreamProxySign pText
   local tLine, tName, tValue
   set the itemDelimiter to ":"
   repeat for each line tLine in pText
      put word 1 of item 1 of tLine into tName
      put word 1 to -1 of item 2 to -1 of tLine into tValue
      if (tName is "HTTPEnable" and tValue is 1) or (tName is "ProxyAutoConfigURLString" and tValue is not empty) then
         return true
      end if
   end repeat
   return false
end xtaStreamProxySign

--------------------------------------------------------------------------------
-- HTTP
--
-- What is known of an answer while it is being read is one array, xState,
-- which only the handlers of one request have. Of this layer:
--    part       "head", "body" or "whole"
--    buffer     bytes of the head, or of a chunk's size, that are not whole
--    status, headers
--    framing    how the body ends: "chunked", "length" or "close"
--    left       how many bytes of the body, or of a chunk, are to come
--    chunk      what is next in a chunked body: "size", "data", "after",
--               "trailer"
--    success    true when the status is 200 to 299
--    kind       what the body is: "events" or "plain", empty until its
--               first bytes say it (they are in "start" till then)
--    plain      the bytes of a plain body, and of any body that is not of
--               a success
--    broken     why the answer cannot be read any further
--    done       true when nothing more is to be read

private command xtsBegin @xState, pProvider
   put empty into xState
   put pProvider into xState["provider"]
   put "head" into xState["part"]
   put 0 into xState["blockCount"]
   put 0 into xState["callCount"]
end xtsBegin

-- Reads pBytes, the next bytes that came
private command xtsFeed @xState, pBytes
   repeat while xState["part"] is "head" and xState["done"] is not true
      put pBytes after xState["buffer"]
      put empty into pBytes
      if not xtsHeadWhole(xState, pBytes) then
         exit xtsFeed
      end if
   end repeat
   if xState["done"] is true or pBytes is empty then
      exit xtsFeed
   end if
   switch xState["framing"]
      case "chunked"
         xtsChunks xState, pBytes
         break
      case "length"
         if the number of bytes of pBytes > xState["left"] then
            put byte 1 to xState["left"] of pBytes into pBytes
         end if
         subtract the number of bytes of pBytes from xState["left"]
         xtsContent xState, pBytes
         if xState["left"] <= 0 then
            xtsWhole xState
         end if
         break
      default
         xtsContent xState, pBytes
         break
   end switch
end xtsFeed

-- Takes the head of the answer from the bytes in "buffer" when all of it
-- is there, and puts what came after it into xRest; false when there is
-- more to come. A head that only says to wait (100 to 199) is dropped,
-- and the next is read.
private function xtsHeadWhole @xState, @xRest
   local tAt, tOther, tEnd, tHead, tStatus, tValue
   put byteOffset(numToByte(10) & numToByte(13) & numToByte(10), xState["buffer"]) into tAt
   put byteOffset(numToByte(10) & numToByte(10), xState["buffer"]) into tOther
   put tAt + 2 into tEnd
   if tAt is 0 or (tOther > 0 and tOther < tAt) then
      put tOther into tAt
      put tOther + 1 into tEnd
   end if
   if tAt is 0 then
      -- (what does not begin as an HTTP answer never becomes one)
      if the number of bytes of xState["buffer"] > kHeadBytes or \
            not ("HTTP/" begins with byte 1 to 5 of xState["buffer"]) then
         xtsBroken xState
      end if
      return false
   end if
   put byte 1 to tAt - 1 of xState["buffer"] into tHead
   put byte tEnd + 1 to -1 of xState["buffer"] into xRest
   put empty into xState["buffer"]
   replace numToChar(13) with empty in tHead
   put word 2 of line 1 of tHead into tStatus
   if not (tHead begins with "HTTP/") or not matchText(tStatus, "^[1-9][0-9][0-9]$") then
      xtsBroken xState
      return false
   end if
   if tStatus < 200 then
      return true
   end if
   put tStatus into xState["status"]
   put (tStatus < 300) into xState["success"]
   put tHead into xState["headers"]
   put "body" into xState["part"]
   put xtsHeader(tHead, "Content-Encoding") into tValue
   if tValue is not among the items of ",identity" then
      -- (it was not asked for, and libURL reads none either)
      put "The server sent its answer compressed (" & char 1 to 20 of tValue & "), which the assistant cannot read. Turn compression off in the server, or in what stands between it and this computer." into xState["broken"]
      put true into xState["done"]
      return false
   end if
   put xtsHeader(tHead, "Content-Length") into tValue
   if xtsHeader(tHead, "Transfer-Encoding") contains "chunked" then
      put "chunked" into xState["framing"]
      put "size" into xState["chunk"]
   else if matchText(tValue, "^[0-9]{1,15}$") then
      put "length" into xState["framing"]
      put tValue into xState["left"]
   else
      put "close" into xState["framing"]
   end if
   if tStatus is 204 or tStatus is 304 or (xState["framing"] is "length" and tValue is 0) then
      xtsWhole xState
   end if
   return true
end xtsHeadWhole

-- The value of the header pName in pHead, or empty
private function xtsHeader pHead, pName
   local tLine
   repeat for each line tLine in pHead
      if tLine begins with (pName & ":") then
         return word 1 to -1 of (char (the number of chars of pName + 2) to -1 of tLine)
      end if
   end repeat
   return empty
end xtsHeader

-- Reads pBytes as the next bytes of a body in chunks: each is its size in
-- hexadecimal on a line, its bytes and a line's end; one of no bytes, and
-- maybe header lines, end the body.
private command xtsChunks @xState, pBytes
   local tAt, tLine, tSize, tTake
   repeat while pBytes is not empty and xState["done"] is not true
      if xState["chunk"] is "data" then
         put min(xState["left"], the number of bytes of pBytes) into tTake
         subtract tTake from xState["left"]
         if xState["left"] is 0 then
            put "after" into xState["chunk"]
         end if
         xtsContent xState, byte 1 to tTake of pBytes
         delete byte 1 to tTake of pBytes
         next repeat
      end if
      -- The other three are lines
      put byteOffset(numToByte(10), pBytes) into tAt
      if tAt is 0 then
         put pBytes after xState["buffer"]
         if the number of bytes of xState["buffer"] > kSizeBytes then
            xtsBroken xState
         end if
         exit xtsChunks
      end if
      put xState["buffer"] & byte 1 to tAt - 1 of pBytes into tLine
      put empty into xState["buffer"]
      delete byte 1 to tAt of pBytes
      replace numToChar(13) with empty in tLine
      switch xState["chunk"]
         case "size"
            if not matchText(tLine, "^[ \t]*0*([0-9A-Fa-f]{1,8})[ \t]*(;.*)?$", tSize) then
               xtsBroken xState
               exit xtsChunks
            end if
            put baseConvert(tSize, 16, 10) into xState["left"]
            if xState["left"] is 0 then
               put "trailer" into xState["chunk"]
            else
               put "data" into xState["chunk"]
            end if
            break
         case "after"
            if tLine is not empty then
               xtsBroken xState
               exit xtsChunks
            end if
            put "size" into xState["chunk"]
            break
         default
            if tLine is empty then
               xtsWhole xState
            end if
            break
      end switch
   end repeat
end xtsChunks

-- Reads pBytes as the next bytes of what the server sent as its answer.
-- Its first bytes say whether it is events: a server that does not stream
-- sends plain JSON, some call it a stream all the same, and some call a
-- stream something else. (An error's answer is kept as it came as well,
-- for when the events in it name no error.)
private command xtsContent @xState, pBytes
   local tStart
   if xState["success"] is not true then
      put pBytes after xState["plain"]
   end if
   if xState["kind"] is empty then
      put pBytes after xState["start"]
      put xState["start"] into tStart
      if byte 1 to 3 of tStart is numToByte(239) & numToByte(187) & numToByte(191) then
         -- (a byte-order mark: no event begins with one)
         delete byte 1 to 3 of tStart
      end if
      repeat while tStart is not empty and byteToNum(byte 1 of tStart) is among the items of "9,10,13,32"
         delete byte 1 of tStart
      end repeat
      if tStart is empty or tStart is numToByte(239) or tStart is numToByte(239) & numToByte(187) then
         exit xtsContent
      end if
      if byte 1 of tStart is ":" or matchText(tStart, "^(data|event|id|retry)[ \t]*:") or \
            (xState["success"] is true and matchText(tStart, "^error[ \t]*:")) then
         put "events" into xState["kind"]
      else if "event" begins with tStart or "data" begins with tStart or "id" begins with tStart or \
            "retry" begins with tStart or "error" begins with tStart then
         -- (the first line of an event, not all of its name yet)
         exit xtsContent
      else if xtsHeader(xState["headers"], "Content-Type") contains "event-stream" and byte 1 of tStart is not in "{[<" then
         put "events" into xState["kind"]
      else
         put "plain" into xState["kind"]
      end if
      put xState["start"] into pBytes
      if xState["kind"] is "events" then
         put tStart into pBytes
      end if
      put empty into xState["start"]
   end if
   if xState["kind"] is "events" then
      xtsLines xState, pBytes
   else if xState["success"] is true then
      put pBytes after xState["plain"]
   end if
end xtsContent

-- All of the body has come
private command xtsWhole @xState
   if xState["done"] is true then
      exit xtsWhole
   end if
   if xState["kind"] is empty then
      put "plain" into xState["kind"]
      if xState["success"] is true then
         put xState["start"] into xState["plain"]
      end if
      put empty into xState["start"]
   end if
   if xState["kind"] is "events" then
      xtsLastLine xState
   end if
   put "whole" into xState["part"]
   put true into xState["done"]
end xtsWhole

private command xtsBroken @xState
   put "The server sent something that could not be read." into xState["broken"]
   put true into xState["done"]
end xtsBroken

--------------------------------------------------------------------------------
-- Events
--
-- A stream of server-sent events is lines, which end in a line feed, a
-- carriage return or both; a blank line ends an event. Of this layer,
-- xState has "line" (bytes of a line that is not whole), "cr" (true when
-- the last byte that came was a carriage return, so that a line feed next
-- is the same line's end), and the event so far: "event" (its name),
-- "data" and "hasData". A character can be split between two reads, so an
-- event is only read as UTF-8 when it is whole.

private command xtsLines @xState, pBytes
   local tLine, tCount, tIndex, tWhole
   if xState["cr"] is true and byte 1 of pBytes is numToByte(10) then
      delete byte 1 of pBytes
   end if
   if pBytes is empty then
      put false into xState["cr"]
      exit xtsLines
   end if
   put (byte -1 of pBytes is numToByte(13)) into xState["cr"]
   replace numToChar(13) & numToChar(10) with numToChar(10) in pBytes
   replace numToChar(13) with numToChar(10) in pBytes
   if byteOffset(numToByte(10), pBytes) is 0 then
      put pBytes after xState["line"]
      exit xtsLines
   end if
   put (byte -1 of pBytes is numToByte(10)) into tWhole
   put xState["line"] before pBytes
   put empty into xState["line"]
   put the number of lines of pBytes into tCount
   put 0 into tIndex
   repeat for each line tLine in pBytes
      add 1 to tIndex
      if tIndex is tCount and not tWhole then
         put tLine into xState["line"]
         exit repeat
      end if
      xtsLine xState, tLine
      if xState["done"] is true then
         exit xtsLines
      end if
   end repeat
end xtsLines

-- One line of an event. "id" and "retry" are for asking again after a
-- lost connection, which these requests never do. (llama.cpp's server puts
-- an error in a field of its own, "error: {...}".)
private command xtsLine @xState, pLine
   local tAt, tName, tValue
   if pLine is empty then
      xtsEvent xState
      exit xtsLine
   end if
   put byteOffset(":", pLine) into tAt
   if tAt is 1 then
      -- (a comment, sent to keep the connection open)
      exit xtsLine
   end if
   if tAt is 0 then
      put pLine into tName
   else
      put byte 1 to tAt - 1 of pLine into tName
      put byte tAt + 1 to -1 of pLine into tValue
      if byte 1 of tValue is space then
         delete byte 1 of tValue
      end if
   end if
   switch word 1 of tName
      case "data"
         if xState["hasData"] is true then
            put numToChar(10) after xState["data"]
         end if
         put tValue after xState["data"]
         put true into xState["hasData"]
         break
      case "event"
         put tValue into xState["event"]
         break
      case "error"
         put "error" into xState["event"]
         put tValue into xState["data"]
         put true into xState["hasData"]
         break
   end switch
end xtsLine

-- The body ended: its last line may have no end, and its last event no
-- blank line after it. The event counts when it is whole.
private command xtsLastLine @xState
   local tLine, tDoc, tData, tError
   if xState["line"] is not empty then
      put xState["line"] into tLine
      put empty into xState["line"]
      xtsLine xState, tLine
   end if
   if xState["done"] is true or xState["hasData"] is not true then
      exit xtsLastLine
   end if
   put textDecode(xState["data"], "UTF-8") into tData
   if word 1 to -1 of tData is not "[DONE]" then
      try
         put xtaJsonParse(tData) into tDoc
      catch tError
         put empty into tDoc
      end try
      if tDoc is empty then
         exit xtsLastLine
      end if
   end if
   xtsEvent xState
end xtsLastLine

-- An event is whole: what it says goes to the answer
private command xtsEvent @xState
   local tName, tData, tDoc, tError
   put xState["event"] into tName
   put xState["data"] into tData
   put empty into xState["event"]
   put empty into xState["data"]
   if xState["hasData"] is not true then
      exit xtsEvent
   end if
   put false into xState["hasData"]
   put textDecode(tData, "UTF-8") into tData
   if word 1 to -1 of tData is empty then
      exit xtsEvent
   end if
   if word 1 to -1 of tData is "[DONE]" then
      put true into xState["over"]
      put true into xState["done"]
      exit xtsEvent
   end if
   try
      put xtaJsonParse(tData) into tDoc
   catch tError
      put empty into tDoc
   end try
   if tDoc is empty and tName is not "error" then
      -- A piece of the answer that cannot be read would be missing from
      -- it without a word. What is no JSON at all is no piece of it.
      if char 1 of word 1 of tData is "{" then
         xtsBroken xState
      end if
      exit xtsEvent
   end if
   if xtsProblem(xState, tName, tData, tDoc) then
      exit xtsEvent
   end if
   if xState["provider"] is "anthropic" then
      xtsTakeAnthropic xState, tName, tData, tDoc
   else
      xtsTakeOpenAI xState, tData, tDoc
   end if
end xtsEvent

--------------------------------------------------------------------------------
-- The answer
--
-- The pieces of an answer are put together as they stand in the
-- provider's JSON, without undoing their escapes and making them again: so
-- what goes back to the provider later (its thinking blocks, which it
-- signs) is what it sent. Of this layer, xState has:
--    text, thinking   what there is of them, for the window
--    doing, tool      what the model is doing now
--    news             true when any of these changed since it was told
--    over             true when the model gave its reason to stop, or the
--               server said that this was all: an answer without either is
--               one that broke off
--    problem, problemStatus   the error the provider sent instead of the
--               rest, as the body of an unstreamed error would have it
--    fields     the members of the answer, "usage" its counts: each with
--               "count", "names" (1 to count) and "raw" (their JSON, by
--               name)
--    blocks     Anthropic's content, 1 to "blockCount" (xtsNewBlock)
--    changed    true when something was added to it that is not known
--               here, so that it is not what the provider would have sent
--    calls      the tools OpenAI's models ask for, 1 to "callCount"

-- True when an event says the answer failed (tName "error", Anthropic's
-- "type", or an "error" member as on OpenAI's API), which it then keeps
private function xtsProblem @xState, pName, pData, pDoc
   local tNode, tKind
   put xtaJsonMember(pDoc, "error") into tNode
   put xtaJsonType(tNode) into tKind
   if tKind is not "object" and xtaJsonText(tNode) is among the items of ",false" then
      if pName is not "error" and xtaJsonText(xtaJsonMember(pDoc, "type")) is not "error" then
         return false
      end if
      -- (the event itself is the error)
      if xtaJsonType(pDoc) is "object" then
         put "{" & quote & "error" & quote & ":" & pData & "}" into pData
      else
         put xtaJsonText(pDoc) into tNode
         if tNode is empty then
            put word 1 to -1 of pData into tNode
         end if
         put "{" & quote & "error" & quote & ":" & xtaJsonString(tNode) & "}" into pData
      end if
      put xtaJsonMember(xtaJsonParse(pData), "error") into tNode
   end if
   put pData into xState["problem"]
   put xtsProblemStatus(tNode) into xState["problemStatus"]
   put true into xState["done"]
   return true
end xtsProblem

-- The HTTP status the error pNode would have had, had it come before the
-- answer began: by its own number, or by the providers' names for it. One
-- that says neither is an error the request is not made again for (200).
private function xtsProblemStatus pNode
   local tName, tValue
   repeat for each item tName in "code,status,status_code"
      put xtaJsonText(xtaJsonMember(pNode, tName)) into tValue
      if tValue is an integer and tValue >= 400 and tValue <= 599 then
         return tValue
      end if
   end repeat
   repeat for each item tName in "type,code,status"
      put xtaJsonText(xtaJsonMember(pNode, tName)) into tValue
      switch tValue
         case "invalid_request_error"
            return 400
         case "authentication_error"
         case "invalid_api_key"
            return 401
         case "billing_error"
            return 402
         case "permission_error"
            return 403
         case "not_found_error"
         case "model_not_found"
            return 404
         case "request_too_large"
            return 413
         case "rate_limit_error"
         case "rate_limit_exceeded"
         case "insufficient_quota"
            return 429
         case "api_error"
         case "server_error"
         case "internal_server_error"
            return 500
         case "timeout_error"
            return 504
         case "overloaded_error"
         case "overloaded"
            return 529
      end switch
   end repeat
   return 200
end xtsProblemStatus

-- The text between the quotes of the string pNode of pJson, as it stands
-- there; empty for anything else
private function xtsInner pJson, pNode
   if xtaJsonType(pNode) is not "string" then
      return empty
   end if
   return codeunit (pNode["from"] + 1) to (pNode["to"] - 1) of pJson
end xtsInner

-- The same text with its escapes undone
private function xtsUnescaped pInner
   if pInner is empty then
      return empty
   end if
   return xtaJsonText(xtaJsonParse(quote & pInner & quote))
end xtsUnescaped

-- The members of the object pNode of pJson into xState[pInto], but for
-- those named in pBut; one that is null leaves what there was
private command xtsFields @xState, pInto, pJson, pNode, pBut
   local tIndex, tName, tValue
   repeat with tIndex = 1 to xtaJsonCount(pNode)
      put pNode["names"][tIndex] into tName
      if tName is among the items of pBut then
         next repeat
      end if
      put xtaJsonMember(pNode, tName) into tValue
      if tName is not among the keys of xState[pInto]["raw"] then
         add 1 to xState[pInto]["count"]
         put tName into xState[pInto]["names"][xState[pInto]["count"]]
      else if xtaJsonType(tValue) is "null" then
         next repeat
      end if
      put xtaJsonRaw(pJson, tValue) into xState[pInto]["raw"][tName]
   end repeat
end xtsFields

-- Those members as the inside of a JSON object, with a comma after each
private function xtsFieldsJson @xState, pFrom
   local tIndex, tName, tJson
   repeat with tIndex = 1 to xState[pFrom]["count"]
      put xState[pFrom]["names"][tIndex] into tName
      put xtaJsonString(tName) & ":" & xState[pFrom]["raw"][tName] & comma after tJson
   end repeat
   return tJson
end xtsFieldsJson

-- What the model is doing now, for the window
private command xtsDoing @xState, pDoing, pTool
   if xState["doing"] is pDoing and xState["tool"] is pTool then
      exit xtsDoing
   end if
   put pDoing into xState["doing"]
   put pTool into xState["tool"]
   put true into xState["news"]
end xtsDoing

-- An event of Anthropic's. The kinds of events it adds to are ignored, as
-- it asks; so is a "ping".
private command xtsTakeAnthropic @xState, pName, pData, pDoc
   local tType, tNode, tIndex, tSlot
   put xtaJsonText(xtaJsonMember(pDoc, "type")) into tType
   if tType is empty then
      put pName into tType
   end if
   put xtaJsonText(xtaJsonMember(pDoc, "index")) into tIndex
   switch tType
      case "message_start"
         put xtaJsonMember(pDoc, "message") into tNode
         xtsFields xState, "fields", pData, tNode, "content,usage"
         xtsFields xState, "usage", pData, xtaJsonMember(tNode, "usage")
         put xtaJsonMember(tNode, "content") into tNode
         repeat with tIndex = 1 to xtaJsonCount(tNode)
            xtsNewBlock xState, tIndex - 1, pData, xtaJsonItem(tNode, tIndex)
         end repeat
         break
      case "content_block_start"
         xtsNewBlock xState, tIndex, pData, xtaJsonMember(pDoc, "content_block")
         break
      case "content_block_delta"
         xtsBlockDelta xState, tIndex, pData, xtaJsonMember(pDoc, "delta")
         break
      case "message_delta"
         put xtaJsonMember(pDoc, "delta") into tNode
         xtsFields xState, "fields", pData, tNode
         xtsFields xState, "usage", pData, xtaJsonMember(pDoc, "usage")
         -- (what else such an event has is the message's too)
         xtsFields xState, "fields", pData, pDoc, "type,delta,usage"
         if xtaJsonText(xtaJsonMember(tNode, "stop_reason")) is not empty then
            put true into xState["over"]
         end if
         break
      case "message_stop"
         put true into xState["over"]
         put true into xState["done"]
         break
   end switch
end xtsTakeAnthropic

-- A block of Anthropic's content begins: pNode of pJson, which is number
-- pIndex. Each has "type", "count" and "names" (its members, in order),
-- "strings" (those that are strings, as they stand in the JSON, which the
-- events after it add to), "raw" (the others), "input" (the JSON of a
-- tool's input, as the inside of a string) and "cited".
private command xtsNewBlock @xState, pIndex, pJson, pNode
   local tSlot, tMember, tName, tValue, tType
   add 1 to xState["blockCount"]
   put xState["blockCount"] into tSlot
   put tSlot into xState["at"][pIndex]
   put 0 into xState["blocks"][tSlot]["count"]
   repeat with tMember = 1 to xtaJsonCount(pNode)
      put pNode["names"][tMember] into tName
      put xtaJsonMember(pNode, tName) into tValue
      if xtaJsonType(tValue) is "string" then
         xtsBlockString xState, tSlot, tName, xtsInner(pJson, tValue)
      else
         add 1 to xState["blocks"][tSlot]["count"]
         put tName into xState["blocks"][tSlot]["names"][xState["blocks"][tSlot]["count"]]
         put xtaJsonRaw(pJson, tValue) into xState["blocks"][tSlot]["raw"][tName]
      end if
   end repeat
   put xtaJsonText(xtaJsonMember(pNode, "type")) into tType
   put tType into xState["blocks"][tSlot]["type"]
   if tType is "text" then
      xtsMoreText xState, xtaJsonText(xtaJsonMember(pNode, "text"))
   else if tType is "thinking" then
      xtsDoing xState, "thinking"
      xtsMoreThinking xState, tSlot, xtaJsonText(xtaJsonMember(pNode, "thinking"))
   else if tType is "redacted_thinking" then
      xtsDoing xState, "thinking"
   else if tType ends with "tool_use" then
      xtsDoing xState, "tool", xtaJsonText(xtaJsonMember(pNode, "name"))
   end if
end xtsNewBlock

-- pInner after what the string pName of block pSlot has, or instead of it
private command xtsBlockString @xState, pSlot, pName, pInner, pInstead
   if pName is not among the keys of xState["blocks"][pSlot]["strings"] then
      add 1 to xState["blocks"][pSlot]["count"]
      put pName into xState["blocks"][pSlot]["names"][xState["blocks"][pSlot]["count"]]
      put empty into xState["blocks"][pSlot]["strings"][pName]
   end if
   if pInstead is true then
      put pInner into xState["blocks"][pSlot]["strings"][pName]
   else
      put pInner after xState["blocks"][pSlot]["strings"][pName]
   end if
end xtsBlockString

-- More of a block: pNode of pJson, for the block that is number pIndex
private command xtsBlockDelta @xState, pIndex, pJson, pNode
   local tSlot, tType, tBegin
   put xtaJsonText(xtaJsonMember(pNode, "type")) into tType
   put xState["at"][pIndex] into tSlot
   if tSlot is empty then
      -- (a server that does not say that a block begins)
      if tType is not "text_delta" and tType is not "thinking_delta" then
         put true into xState["changed"]
         exit xtsBlockDelta
      end if
      set the itemDelimiter to "_"
      put "{" & quote & "type" & quote & ":" & xtaJsonString(item 1 of tType) & "}" into tBegin
      xtsNewBlock xState, pIndex, tBegin, xtaJsonParse(tBegin)
      put xState["at"][pIndex] into tSlot
   end if
   switch tType
      case "text_delta"
         xtsBlockString xState, tSlot, "text", xtsInner(pJson, xtaJsonMember(pNode, "text"))
         xtsMoreText xState, xtaJsonText(xtaJsonMember(pNode, "text"))
         break
      case "thinking_delta"
         xtsBlockString xState, tSlot, "thinking", xtsInner(pJson, xtaJsonMember(pNode, "thinking"))
         xtsMoreThinking xState, tSlot, xtaJsonText(xtaJsonMember(pNode, "thinking"))
         break
      case "signature_delta"
         xtsBlockString xState, tSlot, "signature", xtsInner(pJson, xtaJsonMember(pNode, "signature")), true
         break
      case "input_json_delta"
         put xtsInner(pJson, xtaJsonMember(pNode, "partial_json")) after xState["blocks"][tSlot]["input"]
         break
      case "citations_delta"
         if xState["blocks"][tSlot]["cited"] is not empty then
            put comma after xState["blocks"][tSlot]["cited"]
         end if
         put xtaJsonRaw(pJson, xtaJsonMember(pNode, "citation")) after xState["blocks"][tSlot]["cited"]
         break
      default
         -- What this adds is not known, so the block is not as it was
         put true into xState["changed"]
         break
   end switch
end xtsBlockDelta

-- More of the answer's text, for the window
private command xtsMoreText @xState, pText
   if pText is empty then
      exit xtsMoreText
   end if
   put pText after xState["text"]
   put true into xState["news"]
   xtsDoing xState, "writing"
end xtsMoreText

-- More of the summary of the model's thinking; the parts of it (pPart) are
-- a line each, as xtaParseReply has them
private command xtsMoreThinking @xState, pPart, pText
   if pText is empty then
      exit xtsMoreThinking
   end if
   if xState["thinking"] is not empty and xState["thinkingPart"] is not pPart then
      put return after xState["thinking"]
   end if
   put pPart into xState["thinkingPart"]
   put pText after xState["thinking"]
   put true into xState["news"]
end xtsMoreThinking

-- An event of OpenAI's Chat Completions API, a "chunk" of the answer. The
-- servers that speak it differ in what they send, as with an unstreamed
-- answer (xtaParseReply), and this takes what they do.
private command xtsTakeOpenAI @xState, pData, pDoc
   local tNode, tChoice, tDelta, tIndex, tPart, tName, tKind
   xtsFields xState, "fields", pData, pDoc, "choices,usage,object,error"
   put xtaJsonMember(pDoc, "usage") into tNode
   if xtaJsonType(tNode) is not "object" then
      -- (Groq's own place for it)
      put xtaJsonGet(pDoc, "x_groq/usage") into tNode
   end if
   if xtaJsonType(tNode) is "object" then
      -- (some send the count so far with every piece: the last one counts)
      put xtaJsonRaw(pData, tNode) into xState["counts"]
   end if
   put xtaJsonMember(pDoc, "choices") into tNode
   repeat with tIndex = 1 to xtaJsonCount(tNode)
      put xtaJsonItem(tNode, tIndex) into tChoice
      -- (one answer is asked for: another one is not this one's)
      if xtaJsonText(xtaJsonMember(tChoice, "index")) is not among the items of ",0" then
         next repeat
      end if
      put xtaJsonMember(tChoice, "delta") into tDelta
      if xtaJsonType(tDelta) is not "object" and (xState["messages"] is true or (xState["text"] is empty and xState["callCount"] is 0)) then
         -- (a server that sends the answer as one piece, or all of its
         -- pieces under this name; one that sent them as it should and then
         -- says the whole answer again is not to be read twice)
         put xtaJsonMember(tChoice, "message") into tDelta
         if xtaJsonType(tDelta) is "object" then
            put true into xState["messages"]
         end if
      end if
      repeat for each item tName in "reasoning_content,reasoning,refusal"
         put xtaJsonMember(tDelta, tName) into tPart
         if xtaJsonType(tPart) is not "string" then
            next repeat
         end if
         put xtsInner(pData, tPart) after xState["strings"][tName]
         if tName is "refusal" or xtaJsonText(tPart) is empty then
            next repeat
         end if
         -- (some send the same thinking under both names)
         if xState["thinkingName"] is empty then
            put tName into xState["thinkingName"]
         end if
         if xState["thinkingName"] is tName then
            xtsDoing xState, "thinking"
            xtsMoreThinking xState, tName, xtaJsonText(tPart)
         end if
      end repeat
      put xtaJsonMember(tDelta, "content") into tPart
      put xtaJsonType(tPart) into tKind
      if tKind is "string" then
         xtsContentPiece xState, pData, tPart
      else if tKind is "array" then
         xtsContentParts xState, pData, tPart
      end if
      put xtaJsonMember(tDelta, "tool_calls") into tPart
      xtsCallPieces xState, pData, tPart
      put xtaJsonMember(tChoice, "finish_reason") into tPart
      if xtaJsonText(tPart) is not empty then
         put xtaJsonRaw(pData, tPart) into xState["finish"]
         put true into xState["over"]
      end if
   end repeat
end xtsTakeOpenAI

private command xtsContentPiece @xState, pData, pNode
   put xtsInner(pData, pNode) after xState["strings"]["content"]
   xtsMoreText xState, xtaJsonText(pNode)
end xtsContentPiece

-- The content as a list of parts: those that are text, as xtaParseReply
-- takes them
private command xtsContentParts @xState, pData, pNode
   local tIndex, tPart
   repeat with tIndex = 1 to xtaJsonCount(pNode)
      put xtaJsonItem(pNode, tIndex) into tPart
      if xtaJsonType(tPart) is "string" then
         xtsContentPiece xState, pData, tPart
      else if xtaJsonText(xtaJsonMember(tPart, "type")) is among the items of ",text,output_text" then
         xtsContentPiece xState, pData, xtaJsonMember(tPart, "text")
      else
         xtsDoing xState, "thinking"
      end if
   end repeat
end xtsContentParts

-- Pieces of the calls to tools (pNode, a list): each has its call's
-- number, the first of a call its id and its name, and all of them some of
-- its arguments. Of a call, "calls" has "id", "type" and "name" (as they
-- stand in the JSON, without quotes), "arguments" (the same), and
-- "object", the arguments of a server that sends them as an object.
private command xtsCallPieces @xState, pData, pNode
   local tIndex, tPart, tNumber, tId, tName, tSlot, tKey, tNode
   repeat with tIndex = 1 to xtaJsonCount(pNode)
      put xtaJsonItem(pNode, tIndex) into tPart
      put xtaJsonText(xtaJsonMember(tPart, "index")) into tNumber
      put xtsInner(pData, xtaJsonMember(tPart, "id")) into tId
      put xtsInner(pData, xtaJsonGet(tPart, "function/name")) into tName
      put empty into tSlot
      if tNumber is not empty then
         put xState["callAt"][tNumber] into tSlot
      else
         -- (no number: by its id, and what has none goes with the last)
         repeat with tKey = 1 to xState["callCount"]
            if tId is not empty and xState["calls"][tKey]["id"] is tId then
               put tKey into tSlot
            end if
         end repeat
         if tSlot is empty and tName is empty and xState["callCount"] > 0 then
            put xState["callCount"] into tSlot
         end if
      end if
      -- (a server that gives every call the same number: another id with a
      -- name is another call)
      if tSlot is not empty and tName is not empty and tId is not empty and \
            xState["calls"][tSlot]["id"] is not empty and xState["calls"][tSlot]["id"] is not tId then
         put empty into tSlot
      end if
      -- (nor with an id: one that begins its arguments when the call before
      -- it has all of its own is another call)
      put xtaJsonGet(tPart, "function/arguments") into tNode
      if tSlot is not empty and tName is not empty and tId is empty and xtsBeginsObject(tNode) and xtsCallIsWhole(xState, tSlot) then
         put empty into tSlot
      end if
      if tSlot is empty then
         add 1 to xState["callCount"]
         put xState["callCount"] into tSlot
      end if
      if tNumber is not empty then
         put tSlot into xState["callAt"][tNumber]
      end if
      if tId is not empty and xState["calls"][tSlot]["id"] is empty then
         put tId into xState["calls"][tSlot]["id"]
      end if
      if tName is not empty then
         -- (whole in the first piece; some repeat it, some send it in pieces)
         if xState["calls"][tSlot]["name"] is empty or tName begins with xState["calls"][tSlot]["name"] then
            put tName into xState["calls"][tSlot]["name"]
         else if xState["calls"][tSlot]["arguments"] is empty then
            put tName after xState["calls"][tSlot]["name"]
         end if
      end if
      if xtaJsonType(tNode) is "string" then
         put xtsInner(pData, tNode) after xState["calls"][tSlot]["arguments"]
      else if xtaJsonType(tNode) is "object" then
         put xtaJsonRaw(pData, tNode) into xState["calls"][tSlot]["object"]
      end if
      xtsDoing xState, "tool", xtsUnescaped(xState["calls"][tSlot]["name"])
   end repeat
end xtsCallPieces

-- Whether pNode, some of a call's arguments, is the beginning of an object
-- or all of it
private function xtsBeginsObject pNode
   return xtaJsonType(pNode) is "object" or (xtaJsonType(pNode) is "string" and word 1 to -1 of xtaJsonText(pNode) begins with "{")
end xtsBeginsObject

-- Whether the call pSlot has all of its arguments, as far as they say
private function xtsCallIsWhole @xState, pSlot
   local tNode, tError
   if xState["calls"][pSlot]["object"] is not empty then
      return true
   end if
   if xState["calls"][pSlot]["arguments"] is empty then
      return false
   end if
   try
      put xtaJsonParse(xtsUnescaped(xState["calls"][pSlot]["arguments"])) into tNode
   catch tError
      return false
   end try
   return xtaJsonType(tNode) is "object"
end xtsCallIsWhole

-- The answer's text so far, as it is shown: what xtaParseReply would make
-- of it. The thinking a local model writes into its answer is left out,
-- also while its opening tag is not whole; and a refusal is what was said
-- when nothing else was.
private function xtsShown @xState
   local tText, tWord
   if xState["provider"] is not "openai" then
      return xState["text"]
   end if
   put xState["text"] into tText
   if the number of codeunits of tText < 40 then
      put word 1 to -1 of tText into tWord
      if tWord is not empty and "<think>" begins with tWord then
         return empty
      end if
   end if
   put xtaWithoutThinking(tText) into tText
   if word 1 to -1 of tText is empty and xState["strings"]["refusal"] is not empty then
      return xtsUnescaped(xState["strings"]["refusal"])
   end if
   return tText
end xtsShown

-- What xtaStreamPost returns for an answer that ended with pEnd: "done"
-- (as far as the server is concerned), "closed" (the connection ended),
-- "time" (nothing came for too long) or "stopped"
private function xtsAnswer @xState, pEnd
   local tAnswer, tBody, tError
   put (xState["kind"] is "events") into tAnswer["streamed"]
   put (xState["changed"] is true) into tAnswer["changed"]
   put xState["headers"] into tAnswer["headers"]
   if pEnd is "closed" and xState["framing"] is "close" and xState["done"] is not true then
      -- (such a body ends with the connection)
      xtsWhole xState
   end if
   if pEnd is not "stopped" and pEnd is not "time" and xState["broken"] is empty then
      if xState["problem"] is not empty then
         xtsKeep xState, tAnswer
         put xState["problem"] into tAnswer["body"]
         put xState["status"] into tAnswer["status"]
         if xState["success"] is true then
            put xState["problemStatus"] into tAnswer["status"]
         end if
         return tAnswer
      end if
      if xState["kind"] is "events" and xState["success"] is true and xState["over"] is true then
         if xState["provider"] is "anthropic" then
            put xtsWholeAnthropic(xState) into tBody
         else
            put xtsWholeOpenAI(xState) into tBody
         end if
         if tBody is not empty then
            put 200 into tAnswer["status"]
            put tBody into tAnswer["body"]
            return tAnswer
         end if
      else if xState["part"] is "whole" and (xState["kind"] is "plain" or xState["success"] is not true) then
         if xState["status"] >= 300 and xState["status"] <= 399 and xtsHeader(xState["headers"], "Location") is not empty then
            -- As the core says it of a request libURL made: it goes to no
            -- other address
            put "The server sent the request on to another address," && word 1 of xtsHeader(xState["headers"], "Location") & \
                  ". The API key is not sent on to another address: if that address is right, change the base URL in the settings to match it." into tAnswer["error"]
            return tAnswer
         end if
         put xState["status"] into tAnswer["status"]
         if xState["success"] is true then
            -- (libURL says 200 for every success)
            put 200 into tAnswer["status"]
         end if
         try
            put textDecode(xState["plain"], "UTF-8") into tAnswer["body"]
         catch tError
            put xState["plain"] into tAnswer["body"]
         end try
         return tAnswer
      end if
   end if

   -- There is no whole answer
   xtsKeep xState, tAnswer
   switch
      case pEnd is "stopped"
         put true into tAnswer["stopped"]
         put "The request was stopped." into tAnswer["error"]
         break
      case pEnd is "time"
         put "The server did not answer in time." into tAnswer["error"]
         break
      case xState["broken"] is not empty
         put xState["broken"] into tAnswer["error"]
         break
      case xState["headers"] is empty
         put "The server closed the connection without an answer." into tAnswer["error"]
         break
      default
         put true into tAnswer["lost"]
         put "The connection to the server was lost before the answer was complete." into tAnswer["error"]
         break
   end switch
   return tAnswer
end xtsAnswer

-- What there is of an answer that is not whole. (Its text is read once
-- more as a whole: a character that JSON writes as two escapes can be
-- split between two pieces, and was then not read as itself.)
private command xtsKeep @xState, @xAnswer
   local tText, tSlot, tError
   if xState["kind"] is not "events" then
      exit xtsKeep
   end if
   try
      if xState["provider"] is "anthropic" then
         repeat with tSlot = 1 to xState["blockCount"]
            if xState["blocks"][tSlot]["type"] is "text" then
               put xtsUnescaped(xState["blocks"][tSlot]["strings"]["text"]) after tText
            end if
         end repeat
      else
         put xtsUnescaped(xState["strings"]["content"]) into tText
      end if
      put tText into xState["text"]
   catch tError
   end try
   put xtsShown(xState) into xAnswer["written"]
   put xState["thinking"] into xAnswer["thinking"]
end xtsKeep

-- Anthropic's answer as it would have sent it in one piece; empty, with
-- "broken" saying why, when it asks for a tool with an input that is not
-- whole. (One that was cut off at its length limit may, and the window
-- carries none of its calls out.)
private function xtsWholeAnthropic @xState
   local tSlot, tBlocks, tInput, tNode, tStop, tIndex, tName, tJson, tError
   put xState["fields"]["raw"]["stop_reason"] into tStop
   replace quote with empty in tStop
   repeat with tSlot = 1 to xState["blockCount"]
      put xtsUnescaped(xState["blocks"][tSlot]["input"]) into tInput
      if word 1 to -1 of tInput is not empty then
         try
            put xtaJsonParse(tInput) into tNode
         catch tError
            put empty into tNode
         end try
         if xtaJsonType(tNode) is not "object" then
            if not (tStop is among the words of "max_tokens refusal model_context_window_exceeded") then
               xtsBroken xState
               return empty
            end if
            put "{}" into tInput
         end if
      else
         put empty into tInput
      end if
      put empty into tJson
      if xState["blocks"][tSlot]["cited"] is not empty and "citations" is not among the keys of xState["blocks"][tSlot]["raw"] then
         add 1 to xState["blocks"][tSlot]["count"]
         put "citations" into xState["blocks"][tSlot]["names"][xState["blocks"][tSlot]["count"]]
      end if
      repeat with tIndex = 1 to xState["blocks"][tSlot]["count"]
         put xState["blocks"][tSlot]["names"][tIndex] into tName
         if tJson is not empty then
            put comma after tJson
         end if
         put xtaJsonString(tName) & ":" after tJson
         if tName is among the keys of xState["blocks"][tSlot]["strings"] then
            put quote & xState["blocks"][tSlot]["strings"][tName] & quote after tJson
         else if tName is "input" and tInput is not empty then
            put tInput after tJson
         else if tName is "citations" and xState["blocks"][tSlot]["cited"] is not empty then
            put "[" & xState["blocks"][tSlot]["cited"] & "]" after tJson
         else
            put xState["blocks"][tSlot]["raw"][tName] after tJson
         end if
      end repeat
      if tBlocks is not empty then
         put comma after tBlocks
      end if
      put "{" & tJson & "}" after tBlocks
   end repeat
   put xtsFieldsJson(xState, "usage") into tJson
   delete the last char of tJson
   return "{" & xtsFieldsJson(xState, "fields") & quote & "content" & quote & ":[" & tBlocks & "]," & \
         quote & "usage" & quote & ":{" & tJson & "}}"
end xtsWholeAnthropic

-- An answer on OpenAI's API as the server would have sent it in one piece
private function xtsWholeOpenAI @xState
   local tMessage, tName, tCalls, tSlot, tFinish, tCounts
   put quote & "role" & quote & ":" & quote & "assistant" & quote into tMessage
   repeat for each item tName in "content,reasoning_content,reasoning,refusal"
      if tName is among the keys of xState["strings"] then
         put comma & quote & tName & quote & ":" & quote & xState["strings"][tName] & quote after tMessage
      else if tName is "content" then
         put comma & quote & tName & quote & ":null" after tMessage
      end if
   end repeat
   repeat with tSlot = 1 to xState["callCount"]
      if tCalls is not empty then
         put comma after tCalls
      end if
      put "{" & quote & "id" & quote & ":" & quote & xState["calls"][tSlot]["id"] & quote & comma & \
            quote & "type" & quote & ":" & quote & "function" & quote & comma & \
            quote & "function" & quote & ":{" & quote & "name" & quote & ":" & quote & xState["calls"][tSlot]["name"] & quote & comma & \
            quote & "arguments" & quote & ":" after tCalls
      if xState["calls"][tSlot]["object"] is not empty and xState["calls"][tSlot]["arguments"] is empty then
         put xState["calls"][tSlot]["object"] after tCalls
      else if xState["calls"][tSlot]["arguments"] is empty then
         -- (a call with no arguments, of a server that says so by silence)
         put quote & "{}" & quote after tCalls
      else
         put quote & xState["calls"][tSlot]["arguments"] & quote after tCalls
      end if
      put "}}" after tCalls
   end repeat
   if tCalls is not empty then
      put comma & quote & "tool_calls" & quote & ":[" & tCalls & "]" after tMessage
   end if
   put xState["finish"] into tFinish
   if tFinish is empty then
      put "null" into tFinish
   end if
   if xState["counts"] is not empty then
      put comma & quote & "usage" & quote & ":" & xState["counts"] into tCounts
   end if
   return "{" & xtsFieldsJson(xState, "fields") & quote & "object" & quote & ":" & quote & "chat.completion" & quote & comma & \
         quote & "choices" & quote & ":[{" & quote & "index" & quote & ":0," & quote & "message" & quote & ":{" & tMessage & "}," & \
         quote & "finish_reason" & quote & ":" & tFinish & "}]" & tCounts & "}"
end xtsWholeOpenAI

-- What xtaStreamPost would make of pBytes, all that a server sent, when
-- they come in pieces of pPiece bytes and the connection then ends. For
-- the tests, which cut an answer in every place with it.
function xtaStreamParse pProvider, pBytes, pPiece
   local tState, tFrom, tLength
   xtsBegin tState, pProvider
   put the number of bytes of pBytes into tLength
   if not (pPiece is an integer and pPiece > 0) then
      put max(1, tLength) into pPiece
   end if
   put 1 into tFrom
   repeat while tFrom <= tLength and tState["done"] is not true
      xtsFeed tState, byte tFrom to tFrom + pPiece - 1 of pBytes
      add pPiece to tFrom
   end repeat
   if tState["done"] is true then
      return xtsAnswer(tState, "done")
   end if
   return xtsAnswer(tState, "closed")
end xtaStreamParse
