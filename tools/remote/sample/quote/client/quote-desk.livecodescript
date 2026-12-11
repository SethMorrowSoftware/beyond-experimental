script "QuoteDesk"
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

-- Beyond Remote's sample as a stack (EXPERIMENTAL; tools/remote/README.md):
-- the front end of the quote application, with none of its rules. How a
-- quote is priced is in quote-app.livecodescript, which stays on the
-- server; this window only asks, and shows the answer.
--
-- Open this file in the IDE with the kit's try-out server running
-- (remote_kit.py serve), or build a standalone from it with the Internet
-- library and JSON Codec included. It is a script-only stack: it builds
-- its window when it opens, and calls the server without waiting
-- (remoteCallAsync), so the window stays alive while an answer is on its
-- way.
--
-- This script is what a user of the application receives, so it is under
-- the GPL as the engine is, and anyone may read it. Nothing private
-- belongs in it.

constant kDefaultServer = "http://127.0.0.1:8088/remote.lc"

local sAsked   -- the id of the newest quote asked for: an older answer is
               -- not shown over a newer question
local sPassword  -- what was typed into the password field, which shows dots
local sUnchanged -- true while the IDE's "changed" mark is one this window
                 -- caused itself (qdNotChanged)

on openStack
   -- (the message comes to this stack's card; a substack's is not ours)
   if the short name of the owner of the target is not the short name of me then pass openStack
   try
      put not revIDEStackIsEdited(the short name of me) into sUnchanged
   catch tError
      put false into sUnchanged
   end try
   qdStart
   -- opened with File > Open Stack, a script-only stack opens hidden, in
   -- the Script Editor: this one is a window, so it shows itself
   show me
   if the left of me < 0 or the top of me < 0 then set the loc of me to the screenLoc
   qdNotChanged
   pass openStack
end openStack

-- The IDE marks a stack as changed when the user types into one of its
-- fields. This file is a script alone, which builds the window: what is
-- typed is never saved, so the IDE should not ask to save it at the end.
-- The mark is taken off only while this window made all of it (a script
-- applied in the Script Editor empties sUnchanged, and the mark stays).
on openField
   qdNotChanged
   pass openField
end openField

private command qdNotChanged
   if sUnchanged is not true then exit qdNotChanged
   try
      revIDESetUnedited the short name of me
   catch tError
      -- not in the IDE: nothing marks it
   end try
end qdNotChanged

-- Builds the window if it is not built, loads the libraries and names the
-- server. Safe to call again.
command qdStart
   qdBuild
   try
      qdLoadLibraries
   catch tError
      qdSay "This stack needs the Beyond Remote client and the JSON Codec library beside it." && line 1 of tError
      exit qdStart
   end try
   qdConnect
end qdStart

-- The libraries, from beside this file unless they are in use already (an
-- IDE has JSON Codec; a standalone has what its settings include).
command qdLoadLibraries
   local tFolder, tHave
   put the effective filename of me into tFolder
   set the itemDelimiter to "/"
   delete the last item of tFolder
   try
      get jsonEncode("x")
      put true into tHave
   catch tError
      put false into tHave
   end try
   if not tHave then
      start using stack (tFolder & "/jsoncodec.livecodescript")
   end if
   -- (asked by calling it: the IDE and a standalone that includes the
   -- library have it in the back scripts, not among the stacks in use)
   try
      get remotePending()
      put true into tHave
   catch tError
      put false into tHave
   end try
   if not tHave then
      start using stack (tFolder & "/beyond-remote-client.livecodescript")
   end if
end qdLoadLibraries

command qdConnect
   local tServer
   put word 1 to -1 of field "server" of me into tServer
   if tServer is empty then put kDefaultServer into tServer
   remoteConnect tServer
   put empty into sAsked
   qdShowUser empty
   remoteCallAsync "remote.hello", "qdHelloArrived", the long id of me
end qdConnect

on qdHelloArrived pId, pValue, pErrorCode, pErrorMessage
   if pErrorCode is not empty then
      qdSay pErrorMessage && "Check the address and choose Connect."
   else
      qdShowUser pValue["user"]
      if the environment is "development" and the tool is not "browse tool" then
         -- in Edit mode a click selects a button and does not press it
         qdSay "Connected. Choose Run in the Tools palette to use the buttons."
      else
         qdSay "Connected."
      end if
   end if
end qdHelloArrived

----------------------------------------------------------------------
-- What the buttons do

command qdAskQuote
   local tCall
   -- a signed-in customer gets the loyalty price; the server decides who
   -- may ask for it, not this script
   if the cUser of me is empty then
      put "quoteFor" into tCall
   else
      put "loyaltyQuote" into tCall
   end if
   qdSay "Asking..."
   remoteCallAsync tCall, "qdQuoteArrived", the long id of me, \
         word 1 to -1 of field "quantity" of me, the label of button "finish" of me
   put the result into sAsked
end qdAskQuote

on qdQuoteArrived pId, pValue, pErrorCode, pErrorMessage
   if pId is not sAsked then exit qdQuoteArrived
   if pErrorCode is not empty then
      put empty into field "total" of me
      qdSay pErrorMessage
      exit qdQuoteArrived
   end if
   put pValue["total"] into field "total" of me
   qdSay pValue["quantity"] && pValue["finish"] && "at" && pValue["each"] && "each."
end qdQuoteArrived

command qdSignIn
   qdSay "Signing in..."
   remoteCallAsync "signIn", "qdSignInArrived", the long id of me, \
         word 1 to -1 of field "name" of me, qdPassword()
   put empty into field "password" of me
   put empty into sPassword
end qdSignIn

----------------------------------------------------------------------
-- The password field shows a dot for each character typed; what was
-- typed is kept in sPassword. (A script that puts a password into the
-- field, as the test does, is taken as it is.)

function qdPassword
   local tShown
   put field "password" of me into tShown
   if tShown is qdDots(the number of chars of sPassword) then return sPassword
   return tShown
end qdPassword

private function qdDots pCount
   local tDots
   repeat pCount times
      put numToCodepoint(8226) after tDots
   end repeat
   return tDots
end qdDots

private function qdInPassword
   return word 1 of the target is "field" and the short name of the target is "password" \
         and the long id of the target is the long id of field "password" of me
end qdInPassword

-- Puts pText in place of the selection of the password field.
private command qdTypePassword pText, pBack
   local tFrom, tTo, tPass
   put qdPassword() into tPass
   put word 2 of the selectedChunk into tFrom
   put word 4 of the selectedChunk into tTo
   if tFrom is not a number then
      put the number of chars of tPass + 1 into tFrom
      put tFrom - 1 into tTo
   end if
   if pText is empty and tTo < tFrom then
      -- nothing selected: Backspace takes the character before, Delete
      -- the one after
      if pBack then
         if tFrom <= 1 then exit qdTypePassword
         subtract 1 from tFrom
      end if
      put tFrom into tTo
   end if
   put pText into char tFrom to tTo of tPass
   put tPass into sPassword
   put qdDots(the number of chars of tPass) into field "password" of me
   select after char (tFrom + the number of chars of pText - 1) of field "password" of me
end qdTypePassword

on keyDown pKey
   if not qdInPassword() then pass keyDown
   qdTypePassword pKey
end keyDown

on backspaceKey
   if not qdInPassword() then pass backspaceKey
   qdTypePassword empty, true
end backspaceKey

on deleteKey
   if not qdInPassword() then pass deleteKey
   qdTypePassword empty, false
end deleteKey

on pasteKey
   if not qdInPassword() then pass pasteKey
   if the clipboardData["text"] is not empty then
      qdTypePassword line 1 of the clipboardData["text"]
   end if
end pasteKey

on copyKey
   -- the dots, not the password
   if not qdInPassword() then pass copyKey
end copyKey

on cutKey
   if not qdInPassword() then pass cutKey
end cutKey

-- Return (or Enter) does what the button beside the field does: in the
-- server's address Connect, in the quantity Get quote, in the name or
-- the password Sign in.
on returnInField
   if not qdReturnPresses() then pass returnInField
end returnInField

on enterInField
   if not qdReturnPresses() then pass enterInField
end enterInField

private function qdReturnPresses
   local tName
   if word 1 of the target is not "field" then return false
   put the short name of the target into tName
   if tName is not among the items of "server,quantity,name,password" then return false
   if the long id of the target is not the long id of field tName of me then return false
   switch tName
      case "server"
         qdConnect
         break
      case "quantity"
         qdAskQuote
         break
      default
         if the cUser of me is not empty then return false
         qdSignIn
   end switch
   return true
end qdReturnPresses

on qdSignInArrived pId, pValue, pErrorCode, pErrorMessage
   if pErrorCode is not empty then
      qdSay pErrorMessage
      exit qdSignInArrived
   end if
   qdShowUser pValue
   qdSay "Signed in as" && pValue & "."
end qdSignInArrived

command qdSignOut
   remoteCallAsync "signOut", "qdSignOutArrived", the long id of me
end qdSignOut

on qdSignOutArrived pId, pValue, pErrorCode, pErrorMessage
   qdShowUser empty
   if pErrorCode is not empty then
      qdSay pErrorMessage
   else
      qdSay "Signed out."
   end if
end qdSignOutArrived

on mouseUp
   if word 1 of the target is not "button" then pass mouseUp
   switch the short name of the target
      case "ask"
         qdAskQuote
         break
      case "signIn"
         qdSignIn
         break
      case "signOut"
         qdSignOut
         break
      case "connect"
         qdConnect
         break
      default
         pass mouseUp
   end switch
end mouseUp

----------------------------------------------------------------------
-- The window

private command qdSay pText
   put pText into field "status" of me
end qdSay

private command qdShowUser pUser
   set the cUser of me to pUser
   set the enabled of button "signOut" of me to (pUser is not empty)
   set the enabled of button "signIn" of me to (pUser is empty)
   if pUser is empty then
      put "Nobody is signed in." into field "who" of me
   else
      put pUser && "is signed in: loyalty prices." into field "who" of me
   end if
end qdShowUser

command qdBuild
   local tDefault
   if there is a field "status" of me then exit qdBuild
   put the defaultStack into tDefault
   set the defaultStack to the short name of me
   lock screen
   lock messages
   set the title of me to "Quote Desk (Beyond Remote sample)"
   set the width of me to 460
   set the height of me to 330
   set the resizable of me to false

   qdLabel "serverLabel", "Server", 16, 16, 70
   qdField "server", kDefaultServer, 90, 14, 270
   qdButton "connect", "Connect", 370, 13, 74

   qdLabel "quantityLabel", "Quantity", 16, 62, 70
   qdField "quantity", "250", 90, 60, 80
   qdLabel "finishLabel", "Finish", 190, 62, 50
   create button "finish"
   set the style of it to "menu"
   set the menuMode of it to "option"
   set the text of it to "plain" & return & "silver" & return & "gold"
   set the label of it to "gold"
   set the rect of it to 240, 59, 360, 83
   qdButton "ask", "Get quote", 370, 59, 74

   qdLabel "totalLabel", "Total", 16, 104, 70
   qdField "total", empty, 90, 102, 120
   set the lockText of field "total" to true
   set the traversalOn of field "total" to false

   qdLabel "nameLabel", "Name", 16, 168, 70
   qdField "name", "ada", 90, 166, 120
   qdLabel "passwordLabel", "Password", 216, 168, 70
   qdField "password", empty, 292, 166, 152
   qdButton "signIn", "Sign in", 90, 200, 90
   qdButton "signOut", "Sign out", 190, 200, 90
   qdLabel "who", empty, 16, 238, 428

   qdLabel "status", empty, 16, 290, 428
   unlock messages
   unlock screen
   set the defaultStack to tDefault
end qdBuild

private command qdLabel pName, pText, pLeft, pTop, pWidth
   create field pName
   set the opaque of it to false
   set the showBorder of it to false
   set the lockText of it to true
   set the traversalOn of it to false
   set the dontWrap of it to true
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 22
   put pText into field pName
end qdLabel

private command qdField pName, pText, pLeft, pTop, pWidth
   create field pName
   set the dontWrap of it to true
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 22
   put pText into field pName
end qdField

private command qdButton pName, pLabel, pLeft, pTop, pWidth
   create button pName
   set the label of it to pLabel
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 24
end qdButton
