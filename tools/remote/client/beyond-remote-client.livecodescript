script "BeyondRemoteClient"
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
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- Beyond Remote, the client half for stacks (EXPERIMENTAL;
-- tools/remote/README.md). A stack uses this stack and the JSON Codec
-- library, names the server's page once, and calls its handlers:
--
--    start using stack "beyond-remote-client.livecodescript"
--    remoteConnect "https://example.org/remote.lc"
--    put remoteCall("quoteFor", 250, "gold") into tQuote
--    if remoteError() is not empty then answer remoteErrorMessage()
--
-- A stack built with the engine is under the engine's licence, the GPL,
-- with the scripts it holds. What stays private is the script on the
-- server, which this library only ever asks.
--
-- It changes nothing until a stack calls it: it handles no message, and
-- the httpHeaders are put back as they were after every call.

constant kProtocol = 1
constant kMaxParams = 8

local sUrl        -- the server's page
local sToken      -- the session's token, from the last answer that had one
local sCookies    -- [name] = value: the cookies the server set (where the
                  -- engine does not keep them itself)
local sError      -- [code], [message], [status], [ref] of the last call
local sMode       -- "cookie" or "token": how the server knows who is signed in
local sSignIn     -- in token mode, the token of the last sign-in

-- Names the server's page. Forgets the session of the page named before.
-- pMode says how a sign-in is kept: "cookie" (the default), as a web
-- browser keeps one, or "token", where the server's answer to a sign-in
-- holds a token that this library sends with every call after it. Use
-- "token" in a desktop or mobile app; a web standalone should stay with
-- the browser's cookie, which a script cannot read.
command remoteConnect pUrl, pMode
   if pMode is empty then put "cookie" into pMode
   if pMode is not among the items of "cookie,token" then
      throw "remoteConnect: the mode is cookie or token, not" && pMode
   end if
   put pUrl into sUrl
   put pMode into sMode
   put empty into sToken
   put empty into sCookies
   put empty into sSignIn
   put empty into sError
end remoteConnect

-- In token mode: the token of the sign-in, to keep between runs of the
-- app (somewhere other users of the device cannot read it), and the way
-- to give it back to the library at the next start.
function remoteSignInToken
   return sSignIn
end remoteSignInToken

command remoteSetSignInToken pToken
   put pToken into sSignIn
end remoteSetSignInToken

-- Calls pName on the server with the parameters given, eight at most, and
-- returns its value: text, a number, true or false, or an array. When the
-- call fails it returns empty and remoteError() is the reason.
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
   return brcInvoke(pName, tJSON)
end remoteCall

-- Calls pName with one parameter, written as JSON with the shape given
-- (of the JSON Codec library) when there is one: for a value whose JSON
-- must not be guessed.
function remoteCallWith pName, pValue, pShape
   return brcInvoke(pName, "[" & jsonEncode(pValue, pShape) & "]")
end remoteCallWith

-- Asks the server who is signed in: an array with "user" (empty for
-- nobody) and "protocol".
function remoteHello
   return brcSend("remote.hello", empty)
end remoteHello

-- The code of what went wrong with the last call, or empty: "network",
-- "sign_in", "no_such_call", "internal", a code of the application's...
function remoteError
   return sError["code"]
end remoteError

-- What to tell the user about it.
function remoteErrorMessage
   return sError["message"]
end remoteErrorMessage

-- All of it: "code", "message", "status" and, for an error of the
-- server's own, the "ref" it wrote in its log.
function remoteErrorInfo
   return sError
end remoteErrorInfo

----------------------------------------------------------------------

private command brcSetError pCode, pMessage, pStatus, pRef
   put empty into sError
   put pCode into sError["code"]
   put pMessage into sError["message"]
   put pStatus into sError["status"]
   if pRef is not empty then put pRef into sError["ref"]
end brcSetError

-- A call the server refuses for its token (none yet, or an old one) is
-- sent once more with a new token.
private function brcInvoke pName, pParamsJSON
   local tValue
   put brcSend(pName, pParamsJSON) into tValue
   if sError["code"] is "csrf" then
      get brcSend("remote.hello", empty)
      if sError["code"] is empty then
         put brcSend(pName, pParamsJSON) into tValue
      end if
   end if
   return tValue
end brcInvoke

private function brcSend pName, pParamsJSON
   local tBody, tHeaders, tOldHeaders, tAnswer, tResult, tData, tShape, tName, tCookie

   put empty into sError
   if sUrl is empty then
      brcSetError "not_connected", "remoteConnect has not named a server.", 0
      return empty
   end if

   put "{" & quote & "v" & quote & ":" & kProtocol & "," & quote & "call" & quote & ":" & jsonEncode(pName, "string") into tBody
   if pParamsJSON is not empty then
      put "," & quote & "params" & quote & ":" & pParamsJSON after tBody
   end if
   put "}" after tBody

   put "Content-Type: application/json" & return & \
         "X-Beyond-Remote:" && kProtocol & return & \
         "X-Beyond-Remote-Errors: body" into tHeaders
   if sMode is "token" then
      put return & "X-Beyond-Remote-Auth: token" after tHeaders
      if sSignIn is not empty then
         put return & "X-Beyond-Token:" && sSignIn after tHeaders
      end if
   else if sToken is not empty then
      put return & "X-Beyond-CSRF:" && sToken after tHeaders
   end if
   -- a browser keeps the cookies of a web standalone itself
   if sMode is not "token" and the platform is not "HTML5" and sCookies is an array then
      repeat for each key tName in sCookies
         if tCookie is not empty then put "; " after tCookie
         put tName & "=" & sCookies[tName] after tCookie
      end repeat
      put return & "Cookie:" && tCookie after tHeaders
   end if

   put the httpHeaders into tOldHeaders
   set the httpHeaders to tHeaders
   post textEncode(tBody, "UTF-8") to url sUrl
   put it into tAnswer
   put the result into tResult
   set the httpHeaders to tOldHeaders

   if sMode is not "token" and the platform is not "HTML5" then
      brcKeepCookies
   end if

   try
      put jsonDecodeWithShape(textDecode(tAnswer, "UTF-8"), tShape) into tData
   catch tError
      put empty into tData
   end try
   if tData is not an array or tData["v"] is not kProtocol then
      if tAnswer is empty and tResult is not empty then
         brcSetError "network", tResult, 0
      else
         brcSetError "bad_answer", "The server did not answer as a Beyond Remote server.", 0
      end if
      return empty
   end if
   if tData["csrf"] is not empty then
      put tData["csrf"] into sToken
   end if
   if sMode is "token" and tData["token"] is not empty then
      put tData["token"] into sSignIn
   end if
   if tData["ok"] is not true then
      brcSetError tData["error"]["code"], tData["error"]["message"], tData["error"]["status"], tData["error"]["ref"]
      if sError["code"] is empty then put "failed" into sError["code"]
      return empty
   end if
   return tData["result"]
end brcSend

-- Keeps the cookies the server's answer set, for the next call. libURL
-- gives the answer's headers; an engine without it keeps no session.
private command brcKeepCookies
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
      put item 2 to -1 of tPair into sCookies[tName]
   end repeat
end brcKeepCookies
