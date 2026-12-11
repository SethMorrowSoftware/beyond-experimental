script "TestRemotePlayer"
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

-- The Beyond Remote screen player (tools/remote/player, experimental)
-- on every engine these tests run on, Android's included: it opens an
-- application on a server, draws the screen the server describes, sends
-- a form's values when a button is pressed, shows the answer, and shows
-- nothing of a screen that is more than a description. The server is
-- this process (as in remoteclient-calls.livecodescript); the whole of
-- the player's rules are held, with a real server engine, by
-- tools/ci/remote_check.py on the desktops.

constant kPlayer = "BeyondRemotePlayer"

local sPort, sHeads, sBuffers

on TestSetup
   -- a browser's page cannot listen on a socket
   TestSkipIf "platform", "HTML5"
   TestSkipIf "environment", "server"

   if not TestIsInStandalone() then
      send "extensionInitialize" to stack (TestGetEngineRepositoryPath() & "/ide-support/revliburl.livecodescript")
   end if
   start using stack (TestGetEngineRepositoryPath() & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript")
   start using stack (TestGetEngineRepositoryPath() & "/extensions/script-libraries/remoteclient/remoteclient.livecodescript")
   put empty into sHeads
   put empty into sBuffers
   accept connections on port 0 with message "playerServerAccept"
   put it into sPort
end TestSetup

on TestTeardown
   if sPort is not empty then close socket sPort
   put empty into sPort
   if there is a stack kPlayer then
      close stack kPlayer
      delete stack kPlayer
   end if
   remoteConnect empty
   set the httpHeaders to empty
end TestTeardown

----------------------------------------------------------------------
-- The server: an order form, its Quote, and a screen with more in it
-- than a description

on playerServerAccept pSocket
   put empty into sBuffers[pSocket]
   read from socket pSocket until crlf & crlf with message "playerServerHead"
end playerServerAccept

on playerServerHead pSocket, pHead
   local tLine, tLength
   put pHead into sBuffers[pSocket]
   put 0 into tLength
   repeat for each line tLine in replaceText(pHead, crlf, return)
      if tLine begins with "Content-Length:" then put word 2 of tLine into tLength
   end repeat
   if tLength > 0 then
      read from socket pSocket for tLength with message "playerServerBody"
   else
      playerServerBody pSocket, empty
   end if
end playerServerHead

on playerServerBody pSocket, pBody
   local tCall, tAnswer, tOut
   put sBuffers[pSocket] & return after sHeads
   try
      put jsonDecode(textDecode(pBody, "UTF-8")) into tCall
   catch tCall
      put empty into tCall
   end try
   put 1 into tAnswer["v"]
   put true into tAnswer["ok"]
   put "tok-player" into tAnswer["token"]
   switch tCall["call"]
      case "screenStart"
         put playerForm() into tAnswer["result"]
         break
      case "screenQuote"
         put 1 into tAnswer["result"]["screens"]
         put "Total:" && tCall["params"][1]["quantity"] * 2 && tCall["params"][1]["loyal"] into tAnswer["result"]["set"]["total"]
         put "Quoted." into tAnswer["result"]["message"]
         break
      case "screenScripted"
         put playerForm() into tAnswer["result"]
         put "on mouseUp" & return & "quit" & return & "end mouseUp" into tAnswer["result"]["controls"][2]["script"]
         break
      default
         put false into tAnswer["ok"]
         put "no_such_call" into tAnswer["error"]["code"]
         put "There is no such call." into tAnswer["error"]["message"]
   end switch
   put textEncode(jsonEncode(tAnswer), "UTF-8") into tOut
   write "HTTP/1.1 200 OK" & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tOut & crlf & "Connection: close" & crlf & crlf & tOut \
         to socket pSocket
   close socket pSocket
end playerServerBody

function playerForm
   local tScreen
   put 1 into tScreen["screens"]
   put "Order" into tScreen["title"]
   put "heading" into tScreen["controls"][1]["type"]
   put "top" into tScreen["controls"][1]["name"]
   put "An order" into tScreen["controls"][1]["text"]
   put "field" into tScreen["controls"][2]["type"]
   put "quantity" into tScreen["controls"][2]["name"]
   put "Quantity" into tScreen["controls"][2]["label"]
   put 250 into tScreen["controls"][2]["value"]
   put "checkbox" into tScreen["controls"][3]["type"]
   put "loyal" into tScreen["controls"][3]["name"]
   put "A returning customer" into tScreen["controls"][3]["text"]
   put "label" into tScreen["controls"][4]["type"]
   put "total" into tScreen["controls"][4]["name"]
   put "button" into tScreen["controls"][5]["type"]
   put "quote" into tScreen["controls"][5]["name"]
   put "Quote" into tScreen["controls"][5]["text"]
   put "screenQuote" into tScreen["controls"][5]["call"]
   put "button" into tScreen["controls"][6]["type"]
   put "more" into tScreen["controls"][6]["name"]
   put "More" into tScreen["controls"][6]["text"]
   put "screenScripted" into tScreen["controls"][6]["call"]
   return tScreen
end playerForm

----------------------------------------------------------------------

function said
   return field "rp_status" of stack kPlayer
end said

function drawn
   dispatch function "rpControls" to stack kPlayer
   return the result
end drawn

function shown pName
   dispatch function "rpValue" to stack kPlayer with pName
   return the result
end shown

-- until the answer to the last call has come and been shown
command settle
   local tTries
   repeat with tTries = 1 to 600
      wait 50 milliseconds with messages
      dispatch function "rpWaiting" to stack kPlayer
      if the result is false and remotePending() is 0 then exit repeat
   end repeat
end settle

command press pButton
   send "mouseUp" to button pButton of stack kPlayer
   settle
end press

function scriptsOnControls
   local tIndex, tFound
   repeat with tIndex = 1 to the number of controls of stack kPlayer
      if the script of control tIndex of stack kPlayer is not empty or the behavior of control tIndex of stack kPlayer is not empty then
         put the name of control tIndex of stack kPlayer & return after tFound
      end if
   end repeat
   return tFound
end scriptsOnControls

on TestRemotePlayerOpensAnApplication
   local tForm, tBefore
   put "top" & return & "quantity" & return & "loyal" & return & "total" & return & "quote" & return & "more" into tForm
   TestAssert "the player's file is a stack", there is a stack (TestGetEngineRepositoryPath() & "/tools/remote/player/remote-player.livecodescript")
   go stack kPlayer
   TestDiagnostic "at the start:" && said()
   TestAssert "its own first screen asks for the server", \
         drawn() is ("top" & return & "server" & return & "start" & return & "open") and shown("start") is "screenStart"

   dispatch "rpSetValue" to stack kPlayer with "server", "file:///etc/passwd"
   press "open"
   TestAssert "an address that is not a web address is not asked", said() contains "https://" and drawn() contains "server"

   dispatch "rpSetValue" to stack kPlayer with "server", "http://127.0.0.1:" & sPort & "/remote.lc"
   press "open"
   TestDiagnostic "after open:" && said() && "/" && remoteError() && remoteErrorMessage()
   TestAssert "the server's first screen is drawn", drawn() is tForm
   TestAssert "the window has the screen's title", the title of stack kPlayer is "Order"
   TestAssert "a field holds its value, a checkbox is off", shown("quantity") is 250 and shown("loyal") is false
   if the platform is among the items of "android,iphone" then
      TestAssert "on a phone the session travels as a token", sHeads contains "X-Beyond-Remote-Auth: token"
   else
      TestAssert "on a desktop the session is the server's cookie", not (sHeads contains "X-Beyond-Remote-Auth:")
   end if

   dispatch "rpSetValue" to stack kPlayer with "quantity", "300"
   set the hilite of button "loyal" of stack kPlayer to true
   press "quote"
   TestDiagnostic "after quote:" && said() && "/" && shown("total")
   TestAssert "a button sends the form's values and the answer is shown", shown("total") is "Total: 600 true" and said() is "Quoted."
   TestAssert "an answer that sets one control leaves the rest", drawn() is tForm and shown("quantity") is 300

   put the number of controls of stack kPlayer into tBefore
   press "more"
   TestDiagnostic "after a screen with a script:" && said()
   TestAssert "a screen that brings a script is not shown", said() begins with "The server sent a screen this player will not show:"
   TestAssert "and the screen before it stays as it was", drawn() is tForm and shown("quantity") is 300 \
         and the number of controls of stack kPlayer is tBefore
   TestAssert "no control was given a script or a behavior", scriptsOnControls() is empty
end TestRemotePlayerOpensAnApplication
