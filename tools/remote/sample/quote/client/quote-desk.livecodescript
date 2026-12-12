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
--
-- What it knows of the application is the names of the calls it makes:
-- quoteFor, loyaltyQuote, signIn and signOut, and on a server that has
-- them priceLadder, account, saveQuote, savedQuotes and forgetQuote. On
-- an older server without those five the window says so and does the rest.

constant kDefaultServer = "http://127.0.0.1:8088/remote.lc"
constant kConnection = "QuoteDesk"
constant kCalls = "quoteFor, loyaltyQuote, priceLadder, signIn, signOut, account, saveQuote, savedQuotes, forgetQuote"

-- The look the samples share (the screen player has the same)
constant kPaper = "245,247,251"
constant kInk = "27,37,64"
constant kMuted = "91,102,128"
constant kCard = "255,255,255"
constant kLine = "217,222,234"
constant kAccent = "47,111,237"
constant kOnAccent = "255,255,255"
constant kGood = "26,127,75"
constant kBad = "179,38,30"

local sAsked   -- the id of the newest quote asked for: an older answer is
               -- not shown over a newer question
local sPassword  -- what was typed into the password field, which shows dots
local sUnchanged -- true while the IDE's "changed" mark is one this window
                 -- caused itself (qdNotChanged)
local sSentAt    -- for each call waited for, the milliseconds it was sent
local sSavedIds  -- the id of each line of the saved quotes, by line
local sLadder    -- the newest price ladder asked for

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
   -- (the desk keeps a connection of its own, so the Beyond Remote
   -- Player or another stack open beside it, calling another server,
   -- does not take its calls there)
   remoteConnect tServer, "cookie", kConnection
   -- a call that only looks something up is sent again when the network
   -- loses it (one that saves or signs in is not: it may have been done)
   try
      remoteSetRetries 2, 400, "remote.hello,quoteFor,loyaltyQuote,priceLadder,account,savedQuotes"
   catch tError
      -- an older client library sends each call once
   end try
   put empty into sAsked
   qdShowUser empty
   qdUseConnection
   remoteCallAsync "remote.hello", "qdHelloArrived", the long id of me
   qdTimed the result
   qdAskLadder
end qdConnect

-- Notes when the call pId was sent, for the round trip shown at the end.
private command qdTimed pId
   put the milliseconds into sSentAt[pId]
end qdTimed

private command qdTrip pId
   if sSentAt[pId] is empty then exit qdTrip
   put "Round trip" && the milliseconds - sSentAt[pId] && "ms" into field "trip" of me
   delete variable sSentAt[pId]
end qdTrip

on qdHelloArrived pId, pValue, pErrorCode, pErrorMessage
   qdTrip pId
   if pErrorCode is not empty then
      qdSay pErrorMessage && "Check the address and choose Connect.", "bad"
   else
      qdShowUser pValue["user"]
      if the environment is "development" and the tool is not "browse tool" then
         -- in Edit mode a click selects a button and does not press it
         qdSay "Connected. Choose Run in the Tools palette to use the buttons."
      else
         qdSay "Connected.", "good"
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
   qdSay "Asking...", "wait"
   qdUseConnection
   remoteCallAsync tCall, "qdQuoteArrived", the long id of me, \
         word 1 to -1 of field "quantity" of me, the label of button "finish" of me
   put the result into sAsked
   qdTimed sAsked
end qdAskQuote

on qdQuoteArrived pId, pValue, pErrorCode, pErrorMessage
   qdTrip pId
   if pId is not sAsked then exit qdQuoteArrived
   if pErrorCode is not empty then
      put empty into field "total" of me
      put empty into field "each" of me
      set the enabled of button "save" of me to false
      qdSay pErrorMessage, "bad"
      exit qdQuoteArrived
   end if
   put pValue["total"] into field "total" of me
   if pValue["customer"] is empty then
      put qdMoney(pValue["each"]) && "each, list price" into field "each" of me
   else
      put qdMoney(pValue["each"]) && "each, the price for" && pValue["customer"] into field "each" of me
   end if
   set the enabled of button "save" of me to (the cUser of me is not empty and the cHasSaving of me is true)
   qdSay pValue["quantity"] && pValue["finish"] && "at" && pValue["each"] && "each."
end qdQuoteArrived

-- While the quantity is typed, the quote follows it (a moment after the
-- last key, and only for a whole number).
on textChanged
   if word 1 of the target is "field" and the short name of the target is "quantity" \
         and the long id of the target is the long id of field "quantity" of me then
      qdCancelLive
      send "qdLive" to me in 400 milliseconds
   end if
   pass textChanged
end textChanged

private command qdCancelLive
   local tLine
   repeat for each line tLine in the pendingMessages
      if item 3 of tLine is "qdLive" then cancel item 1 of tLine
   end repeat
end qdCancelLive

command qdLive
   get word 1 to -1 of field "quantity" of me
   if it is an integer and it > 0 then qdAskQuote
end qdLive

on menuPick pItem
   if the short name of the target is "finish" and the long id of the target is the long id of button "finish" of me then
      qdAskQuote
      qdAskLadder
   end if
   pass menuPick
end menuPick

-- An amount as it is shown: two decimals (a number the server sent; any
-- other text is shown as it is)
function qdMoney pAmount
   if pAmount is a number then return format("%.2f", pAmount)
   return pAmount
end qdMoney

----------------------------------------------------------------------
-- The price ladder: what the quantities cost, as the server works it out

command qdAskLadder
   put "Asking the server..." into field "ladder" of me
   put "Price ladder," && the label of button "finish" of me && "finish" into field "ladderHead" of me
   qdUseConnection
   remoteCallAsync "priceLadder", "qdLadderArrived", the long id of me, the label of button "finish" of me
   put the result into sLadder
end qdAskLadder

on qdLadderArrived pId, pValue, pErrorCode, pErrorMessage
   local tIndex, tLines, tRow
   if pId is not sLadder then exit qdLadderArrived
   if pErrorCode is "no_such_call" then
      put "This server has no price ladder (an older one). The quotes work as before." into field "ladder" of me
      exit qdLadderArrived
   end if
   if pErrorCode is not empty then
      put pErrorMessage into field "ladder" of me
      exit qdLadderArrived
   end if
   if pValue is not an array then
      put empty into field "ladder" of me
      exit qdLadderArrived
   end if
   repeat with tIndex = 1 to the number of elements of pValue
      put pValue[tIndex] into tRow
      if tRow is not an array then next repeat
      put tRow["quantity"] & tab & qdMoney(tRow["total"]) & tab & qdMoney(tRow["each"]) & return after tLines
   end repeat
   put line 1 to -1 of tLines into field "ladder" of me
end qdLadderArrived

command qdSignIn
   qdSay "Signing in...", "wait"
   qdUseConnection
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
      qdSay pErrorMessage, "bad"
      exit qdSignInArrived
   end if
   qdShowUser pValue
   qdSay "Signed in as" && pValue & ".", "good"
end qdSignInArrived

command qdSignOut
   qdUseConnection
   remoteCallAsync "signOut", "qdSignOutArrived", the long id of me
end qdSignOut

on qdSignOutArrived pId, pValue, pErrorCode, pErrorMessage
   qdShowUser empty
   if pErrorCode is not empty then
      qdSay pErrorMessage, "bad"
   else
      qdSay "Signed out.", "good"
   end if
end qdSignOutArrived

----------------------------------------------------------------------
-- The signed-in customer's account and saved quotes, kept on the server

on qdAccountArrived pId, pValue, pErrorCode, pErrorMessage
   if the cUser of me is empty then exit qdAccountArrived
   if pErrorCode is "no_such_call" then
      set the cHasSaving of me to false
      put "This server keeps no saved quotes (an older one)." into field "savedNote" of me
      exit qdAccountArrived
   end if
   if pErrorCode is not empty or pValue is not an array then exit qdAccountArrived
   set the cHasSaving of me to true
   put pValue["user"] & ":" && pValue["tier"] & "," && pValue["discount"] & "% off every quote." into field "who" of me
   qdUseConnection
   remoteCallAsync "savedQuotes", "qdSavedArrived", the long id of me
end qdAccountArrived

command qdSaveQuote
   if the cUser of me is empty or the cHasSaving of me is not true then exit qdSaveQuote
   qdSay "Saving...", "wait"
   qdUseConnection
   remoteCallAsync "saveQuote", "qdSavedArrived", the long id of me, \
         word 1 to -1 of field "quantity" of me, the label of button "finish" of me
   qdTimed the result
end qdSaveQuote

command qdForgetQuote
   local tLine
   put the hilitedLine of field "saved" of me into tLine
   if tLine is not an integer or sSavedIds[tLine] is empty then
      qdSay "Choose a saved quote to forget.", "bad"
      exit qdForgetQuote
   end if
   qdSay "Forgetting...", "wait"
   qdUseConnection
   remoteCallAsync "forgetQuote", "qdSavedArrived", the long id of me, sSavedIds[tLine]
   qdTimed the result
end qdForgetQuote

on qdSavedArrived pId, pValue, pErrorCode, pErrorMessage
   local tIndex, tLines, tItem, tWhen, tWasWaiting
   qdTrip pId
   put field "status" of me ends with "..." into tWasWaiting
   if pErrorCode is not empty then
      if tWasWaiting then qdSay pErrorMessage, "bad"
      exit qdSavedArrived
   end if
   put empty into sSavedIds
   if pValue is an array then
      repeat with tIndex = 1 to the number of elements of pValue
         put pValue[tIndex] into tItem
         if tItem is not an array then next repeat
         put tItem["when"] into tWhen
         if tWhen is a number then convert tWhen from seconds to short date and short time
         put tItem["quantity"] && tItem["finish"] & tab & qdMoney(tItem["total"]) & tab & tWhen & return after tLines
         put tItem["id"] into sSavedIds[the number of lines of tLines]
      end repeat
   end if
   put line 1 to -1 of tLines into field "saved" of me
   if tLines is empty then
      put "No saved quotes yet. Get a quote, then Save this quote." into field "savedNote" of me
   else
      put the number of lines of tLines && "saved, kept on the server for" && the cUser of me & "." into field "savedNote" of me
   end if
   set the enabled of button "forget" of me to (tLines is not empty)
   if field "status" of me is "Saving..." then qdSay "Saved.", "good"
   if field "status" of me is "Forgetting..." then qdSay "Forgotten.", "good"
end qdSavedArrived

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
      case "save"
         qdSaveQuote
         break
      case "forget"
         qdForgetQuote
         break
      default
         pass mouseUp
   end switch
end mouseUp

----------------------------------------------------------------------
-- The window

-- pKind "good" says a success in green, "bad" a problem in red, "wait"
-- that an answer is waited for.
private command qdSay pText, pKind
   switch pKind
      case "good"
         set the textColor of field "status" of me to kGood
         break
      case "bad"
         set the textColor of field "status" of me to kBad
         break
      case "wait"
         set the textColor of field "status" of me to kMuted
         break
      default
         set the textColor of field "status" of me to kInk
   end switch
   put pText into field "status" of me
end qdSay

private command qdShowUser pUser
   set the cUser of me to pUser
   set the enabled of button "signOut" of me to (pUser is not empty)
   set the enabled of button "signIn" of me to (pUser is empty)
   -- the accent goes to the button that can be used
   if pUser is empty then
      qdPrimary "signIn"
      qdOutlined "signOut"
   else
      qdPrimary "signOut"
      qdOutlined "signIn"
   end if
   set the enabled of button "save" of me to false
   set the enabled of button "forget" of me to false
   put empty into field "saved" of me
   put empty into sSavedIds
   if pUser is empty then
      put "Nobody is signed in." into field "who" of me
      put "Sign in to save quotes on the server." into field "savedNote" of me
   else
      put pUser && "is signed in: loyalty prices." into field "who" of me
      put empty into field "savedNote" of me
      qdUseConnection
      remoteCallAsync "account", "qdAccountArrived", the long id of me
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
   set the width of me to 760
   set the height of me to 664
   set the resizable of me to false
   set the backgroundColor of me to kPaper
   set the textColor of me to kInk
   set the textSize of me to 13

   qdLabel "heading", "Quote Desk", 16, 14, 500
   set the textSize of field "heading" to 22
   set the textStyle of field "heading" to "bold"
   qdHeight "heading", 32
   qdLabel "subheading", "This stack is open source (GPL). The pricing script is private: it stays on the server.", 16, 46, 728
   set the textColor of field "subheading" to kMuted

   qdLabel "serverLabel", "Server", 16, 84, 60
   qdField "server", kDefaultServer, 80, 82, 560
   qdButton "connect", "Connect", 650, 81, 94

   -- the quote
   qdCard "quoteCard", 16, 122, 376, 336
   qdHead "quoteHead", "Quote", 32, 134
   qdLabel "quantityLabel", "Quantity", 32, 172, 64
   qdField "quantity", "250", 100, 170, 80
   qdLabel "finishLabel", "Finish", 192, 172, 44
   create button "finish"
   set the style of it to "menu"
   set the menuMode of it to "option"
   set the text of it to "plain" & return & "silver" & return & "gold"
   set the label of it to "gold"
   set the rect of it to 238, 169, 360, 193
   qdButton "ask", "Get quote", 32, 208, 328
   qdPrimary "ask"
   qdLabel "totalLabel", "Total", 32, 254, 64
   qdLabel "total", empty, 100, 246, 200
   set the textSize of field "total" to 24
   set the textStyle of field "total" to "bold"
   qdHeight "total", 36
   qdLabel "each", empty, 32, 292, 328
   set the textColor of field "each" to kMuted

   -- the price ladder
   qdCard "ladderCard", 392, 122, 744, 336
   qdHead "ladderHead", "Price ladder", 408, 134
   qdLabel "ladderCols", "Quantity" & tab & "Total" & tab & "Each", 408, 164, 320
   set the textColor of field "ladderCols" to kMuted
   set the tabStops of field "ladderCols" to "110,220"
   qdLabel "ladder", empty, 408, 186, 320
   set the dontWrap of field "ladder" to false
   set the tabStops of field "ladder" to "110,220"
   qdHeight "ladder", 140

   -- the account
   qdCard "accountCard", 16, 352, 376, 590
   qdHead "accountHead", "Account", 32, 364
   qdLabel "nameLabel", "Name", 32, 402, 64
   qdField "name", "ada", 100, 400, 260
   qdLabel "passwordLabel", "Password", 32, 436, 64
   qdField "password", empty, 100, 434, 260
   qdButton "signIn", "Sign in", 100, 470, 126
   qdPrimary "signIn"
   qdButton "signOut", "Sign out", 234, 470, 126
   qdLabel "who", empty, 32, 508, 328
   set the dontWrap of field "who" to false
   qdHeight "who", 40
   qdLabel "hint", "The sample's customer: ada, password lovelace-1843.", 32, 552, 328
   set the textColor of field "hint" to kMuted

   -- the saved quotes
   qdCard "savedCard", 392, 352, 744, 590
   qdHead "savedHead", "Saved quotes", 408, 364
   create field "saved"
   set the lockText of it to true
   set the listBehavior of it to true
   set the dontWrap of it to true
   set the tabStops of it to "90,170"
   set the backgroundColor of it to kCard
   set the borderColor of it to kLine
   set the hiliteColor of it to kAccent
   set the rect of it to 408, 394, 728, 486
   qdLabel "savedNote", empty, 408, 490, 320
   set the dontWrap of field "savedNote" to false
   qdHeight "savedNote", 36
   set the textColor of field "savedNote" to kMuted
   qdButton "save", "Save this quote", 408, 548, 156
   qdButton "forget", "Forget", 572, 548, 156

   qdLabel "knows", "What this stack knows: the server's address and the names of its calls (" & kCalls & "). Nothing of how a price is made.", 16, 598, 728
   set the dontWrap of field "knows" to false
   qdHeight "knows", 30
   set the textSize of field "knows" to 11
   set the textColor of field "knows" to kMuted
   qdLabel "status", empty, 16, 630, 590
   qdLabel "trip", empty, 610, 630, 134
   set the textAlign of field "trip" to "right"
   set the textColor of field "trip" to kMuted
   set the enabled of button "save" to false
   set the enabled of button "forget" to false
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
   set the backgroundColor of it to kCard
   set the borderColor of it to kLine
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 24
   put pText into field pName
end qdField

private command qdButton pName, pLabel, pLeft, pTop, pWidth
   create button pName
   set the label of it to pLabel
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 26
end qdButton

-- (the height of a field, its top kept where it is)
private command qdHeight pName, pHeight
   set the rect of field pName to item 1 of the rect of field pName, item 2 of the rect of field pName, \
         item 3 of the rect of field pName, item 2 of the rect of field pName + pHeight
end qdHeight

-- The button of a part that does its main thing: filled with the accent.
private command qdPrimary pName
   set the opaque of button pName of me to true
   set the backgroundColor of button pName of me to kAccent
   set the textColor of button pName of me to kOnAccent
   set the textStyle of button pName of me to "bold"
end qdPrimary

private command qdOutlined pName
   set the opaque of button pName of me to false
   set the backgroundColor of button pName of me to empty
   set the textColor of button pName of me to empty
   set the textStyle of button pName of me to empty
end qdOutlined

-- A white card with a light border, behind one part of the window.
private command qdCard pName, pLeft, pTop, pRight, pBottom
   create graphic pName
   set the style of it to "roundrect"
   set the roundRadius of it to 10
   set the opaque of it to true
   set the backgroundColor of it to kCard
   set the foregroundColor of it to kLine
   set the rect of it to pLeft, pTop, pRight, pBottom
end qdCard

private command qdHead pName, pText, pLeft, pTop
   qdLabel pName, pText, pLeft, pTop, 320
   set the textStyle of field pName to "bold"
   set the textSize of field pName to 15
end qdHead

-- Makes the desk's own connection the one its calls go to (a client
-- library from before connections had names has only the one).
private command qdUseConnection
   try
      if kConnection is among the lines of remoteConnections() then
         remoteUseConnection kConnection
      end if
   catch tError
   end try
end qdUseConnection
