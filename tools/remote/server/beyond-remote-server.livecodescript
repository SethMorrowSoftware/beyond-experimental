script "BeyondRemoteServer"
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

-- Beyond Remote, the server half (EXPERIMENTAL; tools/remote/README.md).
--
-- A page of OXT-Beyond Server uses this stack, says which handlers of an
-- application script a client may call, and calls remoteServe:
--
--    start using stack "../private/beyond-remote-server.livecodescript"
--    remoteApp "../private/quote-app.livecodescript"
--    remoteExpose "quoteFor"
--    remoteExpose "myOrders,saveOrder", "signedIn"
--    remoteServe
--
-- The rules this file keeps, each with a check in tools/ci/remote_check.py:
--
--  * A request names a handler; it is called only when remoteExpose named
--    it first. No text of a request ever reaches do, value or send, and
--    the name is looked up in the list, never matched by pattern.
--  * What goes back is the handler's value, or a code and a short message.
--    The error stack of a script error (handler names, line numbers, the
--    path of the application script) goes to the server's log with a
--    reference; the client gets the reference alone.
--  * The application script must not be a file the web server would hand
--    out: remoteServe refuses to serve when it is under the document root.
--  * A handler marked "signedIn" runs only in a session that remoteSignIn
--    marked, and only with the session's token in the X-Beyond-CSRF
--    header. Sessions start in the sessionStrictMode with an HttpOnly,
--    SameSite cookie, Secure when the request came over https.
--  * A request from a web page of another site is refused unless its
--    Origin is listed in the allowedOrigins.
--
-- Nothing here changes the engine: a server page that does not use this
-- stack is as it was.

constant kProtocol = 1
constant kMaxParams = 8
constant kFailMark = "beyondremote.fail"
constant kSessionUser = "beyondRemote.user"
constant kSessionToken = "beyondRemote.csrf"

local sExposed       -- [handler name]["access"] = "public" | "signedIn"
local sAppStack      -- the short name of the application stack
local sAppFile       -- its file
local sOptions       -- see remoteSetOption
local sSessionOn     -- true once this request has started its session
local sResultShape   -- a jsoncodec shape for the value being returned
local sErrorsInBody  -- the client asked for every answer as status 200

----------------------------------------------------------------------
-- What the page calls

-- The application script: a script-only stack file. A relative path is
-- taken from the folder of the page.
command remoteApp pFile
   local tFile
   put brAbsolutePath(pFile) into tFile
   if there is no file tFile then
      throw "remoteApp: no file" && pFile
   end if
   put tFile into sAppFile
   put the short name of stack tFile into sAppStack
end remoteApp

-- Lets clients call handlers of the application script. pHandlers is a
-- list with commas or lines; pAccess is "public" (the default) or
-- "signedIn".
command remoteExpose pHandlers, pAccess
   local tName
   if pAccess is empty then put "public" into pAccess
   if pAccess is not among the items of "public,signedIn" then
      throw "remoteExpose: access must be public or signedIn, not" && pAccess
   end if
   replace return with comma in pHandlers
   repeat for each item tName in pHandlers
      put word 1 to -1 of tName into tName
      if tName is empty then next repeat
      if not brIsHandlerName(tName) then
         throw "remoteExpose: not a handler name:" && tName
      end if
      put pAccess into sExposed[tName]["access"]
   end repeat
end remoteExpose

-- Options, all with safe values until set:
--   maxRequestBytes   the longest request body taken (default 1048576)
--   allowedOrigins    origins of other sites whose pages may call, one a
--                     line, as a browser sends them (https://app.example)
--   secureCookies     "auto" (the default: Secure when the request came
--                     over https), true or false
--   sameSite          the session cookie's SameSite: "Lax" (the default),
--                     "Strict" or "None"
--   sessionSavePath   a folder for the session files (default: the
--                     engine's)
--   sessionLifetime   seconds (default: the engine's)
--   logFile           a file the errors are appended to (default: the
--                     standard error, which a web server writes to its
--                     error log)
--   allowAppInDocumentRoot   true serves even when the application script
--                     is under the document root (default false)
command remoteSetOption pName, pValue
   if pName is not among the items of "maxRequestBytes,allowedOrigins,secureCookies,sameSite,sessionSavePath,sessionLifetime,logFile,allowAppInDocumentRoot" then
      throw "remoteSetOption: unknown option" && pName
   end if
   put pValue into sOptions[pName]
end remoteSetOption

-- Answers the request. Call it last: it writes the whole answer.
command remoteServe
   local tStatus, tBody, tHeaders
   put false into sErrorsInBody
   put empty into sResultShape
   try
      brHandle tStatus, tBody, tHeaders
   catch tError
      brAnswerError 500, "internal", "The server could not complete the call.", brLog("remoteServe", tError), tStatus, tBody
   end try
   if sSessionOn is true then
      -- a session's token goes back with every answer it has a part in,
      -- so that a client holds the new one after a sign-in or sign-out
      if tStatus is 200 and $_SESSION[kSessionToken] is not empty and the last char of tBody is "}" then
         put "," & quote & "csrf" & quote & ":" & brJSON($_SESSION[kSessionToken], "string") & "}" into the last char of tBody
      end if
      stop session
      put false into sSessionOn
   end if
   brSend tStatus, tBody, tHeaders
end remoteServe

----------------------------------------------------------------------
-- What an application handler calls

-- Marks the session as signed in as pUser (any text that is not empty:
-- an id, a name). The session's id is the server's own, never one a
-- request chose.
command remoteSignIn pUser
   if pUser is empty then
      throw "remoteSignIn: no user"
   end if
   brStartSession
   put pUser into $_SESSION[kSessionUser]
   put brNewToken() into $_SESSION[kSessionToken]
end remoteSignIn

command remoteSignOut
   brStartSession
   delete variable $_SESSION[kSessionUser]
   put brNewToken() into $_SESSION[kSessionToken]
end remoteSignOut

-- The user remoteSignIn named for this session, or empty.
function remoteUser
   if $_COOKIE[brCookieName()] is empty and sSessionOn is not true then
      return empty
   end if
   brStartSession
   return $_SESSION[kSessionUser]
end remoteUser

-- Ends the call with an error for the client: a code (letters, digits
-- and _) and a message it may show. Use it for what the user did wrong;
-- a script error is logged and answered without its text.
command remoteFail pCode, pMessage
   if not matchText(pCode, "^[A-Za-z][A-Za-z0-9_]*$") then
      put "failed" into pCode
   end if
   throw kFailMark & tab & pCode & tab & pMessage
end remoteFail

-- Says how the value the handler returns is to be written as JSON, as a
-- shape of the JSON Codec library (jsonSetKind makes one). Without it
-- the value's JSON is guessed, as jsonEncode guesses.
command remoteResultShape pShape
   put pShape into sResultShape
end remoteResultShape

----------------------------------------------------------------------
-- The request

private command brHandle @rStatus, @rBody, @rHeaders
   local tMethod, tOrigin, tCors, tLength, tMax, tRaw, tRequest, tShape
   local tCall, tKind, tParams, tValue, tHow, tAccess, tIndex, tP

   put (the toLower of $_SERVER["HTTP_X_BEYOND_REMOTE_ERRORS"] is "body") into sErrorsInBody
   put the toUpper of $_SERVER["REQUEST_METHOD"] into tMethod

   -- another site's page: only from a listed origin
   put $_SERVER["HTTP_ORIGIN"] into tOrigin
   if tOrigin is not empty and not brSameOrigin(tOrigin) then
      if tOrigin is not among the lines of sOptions["allowedOrigins"] then
         brAnswerError 403, "origin_refused", "This site may not call the server.", empty, rStatus, rBody
         exit brHandle
      end if
      put "Access-Control-Allow-Origin:" && tOrigin & return & \
            "Access-Control-Allow-Credentials: true" & return & \
            "Vary: Origin" into rHeaders
      put true into tCors
   end if

   if tMethod is "OPTIONS" then
      if tCors is true then
         put return & "Access-Control-Allow-Methods: POST" & return & \
               "Access-Control-Allow-Headers: Content-Type, X-Beyond-Remote, X-Beyond-CSRF, X-Beyond-Remote-Errors" & return & \
               "Access-Control-Max-Age: 600" after rHeaders
      end if
      put 204 into rStatus
      put empty into rBody
      exit brHandle
   end if

   if tMethod is not "POST" then
      put "Allow: POST" into rHeaders
      brAnswerError 405, "method", "Calls are sent with POST.", empty, rStatus, rBody
      exit brHandle
   end if
   -- a header a plain form of another site cannot send
   if $_SERVER["HTTP_X_BEYOND_REMOTE"] is not kProtocol then
      brAnswerError 400, "not_a_call", "The X-Beyond-Remote header is missing.", empty, rStatus, rBody
      exit brHandle
   end if
   if not (the toLower of $_SERVER["CONTENT_TYPE"] begins with "application/json") then
      brAnswerError 415, "content_type", "Calls are sent as application/json.", empty, rStatus, rBody
      exit brHandle
   end if

   put sOptions["maxRequestBytes"] into tMax
   if tMax is not an integer or tMax < 1 then put 1048576 into tMax
   put $_SERVER["CONTENT_LENGTH"] into tLength
   if tLength is not an integer or tLength < 0 then
      brAnswerError 411, "length", "The request has no length.", empty, rStatus, rBody
      exit brHandle
   end if
   if tLength > tMax then
      brAnswerError 413, "too_large", "The request is too large.", empty, rStatus, rBody
      exit brHandle
   end if
   put $_POST_RAW into tRaw
   if the number of bytes in tRaw > tMax then
      brAnswerError 413, "too_large", "The request is too large.", empty, rStatus, rBody
      exit brHandle
   end if

   try
      put jsonDecodeWithShape(textDecode(tRaw, "UTF-8"), tShape) into tRequest
   catch tError
      put empty into tRequest
   end try
   if tRequest is not an array or jsonKindOf(tShape, empty) is not "dictionary" \
         or jsonKindOf(tShape, "call") is not "string" then
      brAnswerError 400, "bad_request", "The request is not a call.", empty, rStatus, rBody
      exit brHandle
   end if
   put tRequest["call"] into tCall

   -- the calls the library answers itself
   if tCall is "remote.hello" then
      brHello rStatus, rBody
      exit brHandle
   end if

   if not brIsHandlerName(tCall) or tCall is not among the keys of sExposed then
      brAnswerError 404, "no_such_call", "There is no such call.", empty, rStatus, rBody
      exit brHandle
   end if
   if sAppStack is empty then
      brAnswerError 500, "internal", "The server could not complete the call.", brLog(tCall, "remoteServe before remoteApp"), rStatus, rBody
      exit brHandle
   end if
   if brAppIsServed() then
      brAnswerError 500, "internal", "The server could not complete the call.", \
            brLog(tCall, "refused: the application script" && sAppFile && "is under the document root, where the web server would hand it out; move it, or set allowAppInDocumentRoot"), rStatus, rBody
      exit brHandle
   end if

   put sExposed[tCall]["access"] into tAccess
   if tAccess is "signedIn" then
      if $_COOKIE[brCookieName()] is empty then
         brAnswerError 401, "sign_in", "Sign in first.", empty, rStatus, rBody
         exit brHandle
      end if
      brStartSession
      if $_SESSION[kSessionUser] is empty then
         brAnswerError 401, "sign_in", "Sign in first.", empty, rStatus, rBody
         exit brHandle
      end if
      if not brSameText($_SERVER["HTTP_X_BEYOND_CSRF"], $_SESSION[kSessionToken]) then
         brAnswerError 403, "csrf", "The session token is missing or old.", empty, rStatus, rBody
         exit brHandle
      end if
   end if

   -- the parameters: a JSON array gives them in order (eight at most),
   -- anything else is the one parameter
   put jsonKindOf(tShape, "params") into tKind
   if tKind is "sequence" then
      if the number of elements of tRequest["params"] > kMaxParams then
         brAnswerError 400, "bad_request", "A call takes at most" && kMaxParams && "parameters.", empty, rStatus, rBody
         exit brHandle
      end if
      repeat with tIndex = 1 to kMaxParams
         put tRequest["params"][tIndex] into tP[tIndex]
      end repeat
   else if "params" is among the keys of tRequest then
      put tRequest["params"] into tP[1]
   end if

   try
      dispatch function tCall to stack sAppStack with tP[1], tP[2], tP[3], tP[4], tP[5], tP[6], tP[7], tP[8]
      put it into tHow
      put the result into tValue
      if tHow is "unhandled" then
         dispatch command tCall to stack sAppStack with tP[1], tP[2], tP[3], tP[4], tP[5], tP[6], tP[7], tP[8]
         put it into tHow
         put the result into tValue
      end if
   catch tError
      if tError begins with kFailMark & tab then
         set the itemDelimiter to tab
         brAnswerError 422, item 2 of tError, item 3 to -1 of tError, empty, rStatus, rBody
      else
         brAnswerError 500, "internal", "The server could not complete the call.", brLog(tCall, tError), rStatus, rBody
      end if
      exit brHandle
   end try
   if tHow is not "handled" then
      brAnswerError 500, "internal", "The server could not complete the call.", \
            brLog(tCall, "exposed, but the application script has no such handler"), rStatus, rBody
      exit brHandle
   end if

   try
      put "{" & quote & "v" & quote & ":" & kProtocol & "," & quote & "ok" & quote & ":true," & quote & "result" & quote & ":" & \
            brJSON(tValue, sResultShape) & "}" into rBody
      put 200 into rStatus
   catch tError
      brAnswerError 500, "internal", "The server could not complete the call.", brLog(tCall, "the result could not be written as JSON:" && tError), rStatus, rBody
   end try
end brHandle

-- remote.hello: what a client asks first. Starts the session and gives
-- its token, which signedIn calls need, and says who is signed in.
private command brHello @rStatus, @rBody
   brStartSession
   if $_SESSION[kSessionToken] is empty then
      put brNewToken() into $_SESSION[kSessionToken]
   end if
   put "{" & quote & "v" & quote & ":" & kProtocol & "," & quote & "ok" & quote & ":true," & quote & "result" & quote & ":{" & \
         quote & "protocol" & quote & ":" & kProtocol & "," & \
         quote & "user" & quote & ":" & brJSON($_SESSION[kSessionUser], "string") & "}}" into rBody
   put 200 into rStatus
end brHello

----------------------------------------------------------------------
-- Sessions

private function brCookieName
   return "LCSESSION"
end brCookieName

private command brStartSession
   local tSecure, tSameSite
   if sSessionOn is true then exit brStartSession

   put sOptions["secureCookies"] into tSecure
   if tSecure is not a boolean then
      put ($_SERVER["HTTPS"] is "on" or $_SERVER["HTTP_X_FORWARDED_PROTO"] is "https") into tSecure
   end if
   put sOptions["sameSite"] into tSameSite
   if tSameSite is empty then put "Lax" into tSameSite

   if sOptions["sessionSavePath"] is not empty then
      set the sessionSavePath to sOptions["sessionSavePath"]
   end if
   if sOptions["sessionLifetime"] is an integer then
      set the sessionLifetime to sOptions["sessionLifetime"]
   end if
   -- the three properties are OXT-Beyond's (0.2.8 and 0.2.9); an older
   -- engine does not serve signed-in calls at all, rather than serve
   -- them with a session another site could choose
   set the sessionStrictMode to true
   set the sessionCookieSecure to tSecure
   set the sessionCookieSameSite to tSameSite
   start session
   put true into sSessionOn
end brStartSession

private function brNewToken
   local tHex
   get binaryDecode("H*", randomBytes(32), tHex)
   return tHex
end brNewToken

-- Compares two texts in a time that does not depend on where they differ.
private function brSameText pA, pB
   local tDiff, tIndex
   if pA is empty or pB is empty then return false
   if the number of bytes in pA is not the number of bytes in pB then return false
   put 0 into tDiff
   repeat with tIndex = 1 to the number of bytes in pA
      put tDiff bitOr (byteToNum(byte tIndex of pA) bitXor byteToNum(byte tIndex of pB)) into tDiff
   end repeat
   return tDiff is 0
end brSameText

----------------------------------------------------------------------
-- Helpers

private function brIsHandlerName pName
   return matchText(pName, "^[A-Za-z_][A-Za-z0-9_]{0,63}$")
end brIsHandlerName

-- The Origin header against the Host the request named: the same site
-- whatever the scheme, since a proxy that ends TLS shows the server http.
private function brSameOrigin pOrigin
   local tHost
   put pOrigin into tHost
   if tHost contains "://" then
      set the itemDelimiter to "/"
      put item 3 of tHost into tHost
   end if
   return tHost is not empty and tHost is $_SERVER["HTTP_HOST"]
end brSameOrigin

private function brPageFolder
   local tPage
   put $_SERVER["PATH_TRANSLATED"] into tPage
   if tPage is empty then put $_SERVER["SCRIPT_FILENAME"] into tPage
   if tPage is empty then return the defaultFolder
   replace "\" with "/" in tPage
   set the itemDelimiter to "/"
   return item 1 to -2 of tPage
end brPageFolder

private function brAbsolutePath pFile
   replace "\" with "/" in pFile
   if pFile begins with "/" or char 2 of pFile is ":" then
      return brTidyPath(pFile)
   end if
   return brTidyPath(brPageFolder() & "/" & pFile)
end brAbsolutePath

-- Takes the "." and ".." parts out of a path.
private function brTidyPath pPath
   local tOut, tPart, tLead
   set the itemDelimiter to "/"
   if pPath begins with "/" then put "/" into tLead
   repeat for each item tPart in pPath
      if tPart is empty or tPart is "." then next repeat
      if tPart is ".." then
         delete the last item of tOut
         next repeat
      end if
      if tOut is empty then
         put tPart into tOut
      else
         put "/" & tPart after tOut
      end if
   end repeat
   return tLead & tOut
end brTidyPath

-- True when the web server would hand the application script out.
private function brAppIsServed
   local tRoot
   if sOptions["allowAppInDocumentRoot"] is true then return false
   put $_SERVER["DOCUMENT_ROOT"] into tRoot
   if tRoot is empty then return false
   put brTidyPath(tRoot) into tRoot
   replace "\" with "/" in tRoot
   return (sAppFile & "/") begins with (tRoot & "/")
end brAppIsServed

private function brJSON pValue, pShape
   return jsonEncode(pValue, pShape)
end brJSON

private command brAnswerError pStatus, pCode, pMessage, pRef, @rStatus, @rBody
   put "{" & quote & "v" & quote & ":" & kProtocol & "," & quote & "ok" & quote & ":false," & quote & "error" & quote & ":{" & \
         quote & "status" & quote & ":" & pStatus & "," & \
         quote & "code" & quote & ":" & brJSON(pCode, "string") & "," & \
         quote & "message" & quote & ":" & brJSON(pMessage, "string") into rBody
   if pRef is not empty then
      put "," & quote & "ref" & quote & ":" & brJSON(pRef, "string") after rBody
   end if
   put "}}" after rBody
   put pStatus into rStatus
end brAnswerError

-- Writes what went wrong where the server's owner reads it, and returns
-- the reference the client is given.
private function brLog pCall, pWhat
   local tRef, tLine, tFile
   get binaryDecode("H*", randomBytes(6), tRef)
   replace return with " / " in pWhat
   put "beyond-remote" && tRef && the internet date && "call" && pCall & ":" && pWhat & return into tLine
   put sOptions["logFile"] into tFile
   try
      if tFile is not empty then
         open file tFile for append
         write tLine to file tFile
         close file tFile
      else
         write tLine to stderr
      end if
   end try
   return tRef
end brLog

private function brStatusText pStatus
   switch pStatus
      case 200
         return "OK"
      case 204
         return "No Content"
      case 400
         return "Bad Request"
      case 401
         return "Unauthorized"
      case 403
         return "Forbidden"
      case 404
         return "Not Found"
      case 405
         return "Method Not Allowed"
      case 411
         return "Length Required"
      case 413
         return "Content Too Large"
      case 415
         return "Unsupported Media Type"
      case 422
         return "Unprocessable Content"
   end switch
   return "Internal Server Error"
end brStatusText

private command brSend pStatus, pBody, pHeaders
   local tLine
   if sErrorsInBody and pStatus is not 204 then
      put header "Status: 200 OK"
   else
      put header "Status:" && pStatus && brStatusText(pStatus)
   end if
   put header "Content-Type: application/json; charset=utf-8"
   put header "Cache-Control: no-store"
   put header "X-Content-Type-Options: nosniff"
   repeat for each line tLine in pHeaders
      if tLine is not empty then put header tLine
   end repeat
   set the outputTextEncoding to "UTF-8"
   put pBody
end brSend
