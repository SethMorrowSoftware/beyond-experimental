script "CoreNetworkUrlResponse"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
What the last URL gave: the urlResponse. The engine asks the scripts first
(getURL, putURL, postURL, deleteURL), which is how libURL does its part, and they
say it with "return ... with urlResult ...". Nothing here goes to the network.
*/

local sAsked

on TestSetup
   put empty into sAsked
end TestSetup

-- "http://answer/text": the answer is text, and there is no result
private function _Answer pUrl
   set the itemDelimiter to slash
   return item 4 of pUrl
end _Answer

on getURL pUrl
   put "getURL" && pUrl & return after sAsked
   switch
      case pUrl contains "/fails/"
         return "error 404 Not found" with urlResult empty
      case pUrl contains "/data/"
         return empty with urlResult (numToByte(0) & numToByte(200) & "x")
      case pUrl contains "/array/"
         local tArray
         put "one" into tArray["a"]
         return empty with urlResult tArray
      case pUrl contains "/nothing/"
         exit getURL
      case pUrl contains "/throws/"
         throw "no answer"
      case pUrl contains "/another/"
         -- (another is asked for while this one is answered)
         get url "http://answer/inner"
         return "outer" with urlResult ("[" & it & "/" & the urlResponse & "]")
   end switch
   return empty with urlResult _Answer(pUrl)
end getURL

on putURL pValue, pUrl
   put "putURL" && pUrl && pValue & return after sAsked
   return "put" with urlResult ("stored" && pValue)
end putURL

on postURL pValue, pUrl
   put "postURL" && pUrl && pValue & return after sAsked
   if pUrl contains "/fails/" then
      return "error 500" with urlResult empty
   end if
   return empty with urlResult ("posted" && pValue)
end postURL

on deleteURL pUrl
   put "deleteURL" && pUrl & return after sAsked
   return empty with urlResult "deleted"
end deleteURL

on TestUrlResponseOfGet
   local tResult
   get url "http://answer/hello"
   put the result into tResult
   TestAssertIs "the text", it, "hello"
   TestAssertIs "the result", tResult, empty
   TestAssertIs "the urlResponse", the urlResponse, "hello"

   get url "http://answer/fails/x"
   put the result into tResult
   TestAssertIs "none", it, empty
   TestAssertIs "but a result", tResult, "error 404 Not found"
   TestAssertIs "and the urlResponse is gone", the urlResponse, empty

   get url "http://answer/data/x"
   TestAssertIs "bytes", byteToNum(byte 1 of it) & comma & byteToNum(byte 2 of it) & comma & byte 3 of it, "0,200,x"

   get url "http://answer/array/x"
   TestAssertIs "an array", it["a"], "one"

   -- (what was there is still there)
   get url "http://answer/hello"
   get url "http://answer/nothing/x"
   TestAssertIs "a handler that says nothing changes nothing", it, "hello"
   TestAssertIs "nor the urlResponse", the urlResponse, "hello"
end TestUrlResponseOfGet

on TestUrlResponseInsideOfAnother
   get url "http://answer/another/x"
   TestAssertIs "the text", it, "[inner/inner]"
   TestAssertIs "the urlResponse is that of the last to end", the urlResponse, "[inner/inner]"
   TestAssertIs "both were asked for", sAsked, "getURL http://answer/another/x" & return & \
         "getURL http://answer/inner" & return
end TestUrlResponseInsideOfAnother

private command _GetThrows
   get url "http://answer/throws/x"
end _GetThrows

on TestUrlResponseAfterAnError
   get url "http://answer/hello"
   local tError
   try
      _GetThrows
   catch tError
   end try
   TestAssertIs "the error is the handler's", tError, "no answer"
   TestAssertIs "the urlResponse stays", the urlResponse, "hello"
end TestUrlResponseAfterAnError

on TestUrlResponseOfTheOthers
   local tResult
   put "abc" into url "http://answer/x"
   TestAssertIs "put", the urlResponse, "stored abc"
   post "abc" to url "http://answer/x"
   TestAssertIs "post", it, "posted abc"
   TestAssertIs "its urlResponse", the urlResponse, "posted abc"
   post "abc" to url "http://answer/fails/x"
   put the result into tResult
   TestAssertIs "post that fails", it, empty
   TestAssertIs "its result", tResult, "error 500"
   delete url "http://answer/x"
   TestAssertIs "delete", the urlResponse, "deleted"
   TestAssertIs "each was asked for once", sAsked, "putURL http://answer/x abc" & return & \
         "postURL http://answer/x abc" & return & "postURL http://answer/fails/x abc" & return & \
         "deleteURL http://answer/x" & return
end TestUrlResponseOfTheOthers

on TestUrlResponseOfAFile
   -- A file is none of these, and changes nothing
   local tFile
   TestSkipIfNot "write"
   get url "http://answer/hello"
   put the tempName into tFile
   put "from a file" into url ("file:" & tFile)
   TestAssertIs "the file", url ("file:" & tFile), "from a file"
   TestAssertIs "the urlResponse", the urlResponse, "hello"
   delete file tFile
end TestUrlResponseOfAFile

on TestUrlResponseIsNotForScripts
   local tError
   get url "http://answer/hello"
   try
      do "set the urlResponse to" && quote & "x" & quote
   catch tError
   end try
   TestAssert "it can't be set", tError is not empty
   TestAssertIs "and stays", the urlResponse, "hello"
end TestUrlResponseIsNotForScripts
