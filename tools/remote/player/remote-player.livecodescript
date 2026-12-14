script "BeyondRemotePlayer"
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

-- Beyond Remote's screen player (EXPERIMENTAL; tools/remote/README.md,
-- "Screens the server describes"). One stack, the same for every
-- application: it asks a Beyond Remote server for a screen, draws what the
-- answer describes, and sends what the user entered back with the next
-- call. An application that uses it gives its users nothing of its own:
-- this file is the whole front end, it is under the GPL as the engine is,
-- and anyone may read it.
--
-- What the server sends is DATA: names, texts, numbers, which kind of
-- control. It is never script, and this player keeps it that way:
--
--   * it never runs anything it was sent. Nothing here hands a text of
--     the server's to the engine to run, to work out, or to send as a
--     message, and no control it makes is given a script or a behavior;
--   * it draws only the kinds of control named in kTypes, sets only the
--     properties written out in rpDraw, and puts every text in as plain
--     text (a text with tags or a link in it shows as it was written);
--   * a screen it does not understand whole (a kind it does not know, a
--     key it does not know, a name that is not a plain name, too many
--     controls, too long a text) is refused whole, and the screen before
--     it stays;
--   * the only thing a button can do is call a handler of the server by
--     name, with the values of this screen's controls. Which handlers
--     may be called is the server's own list (remoteExpose), not this
--     player's.
--
-- A screen (the value a handler of the server returns), as JSON:
--
--   { "screens": 1,
--     "title": "Order",
--     "controls": [
--       { "type": "heading",  "name": "top",   "text": "Your order" },
--       { "type": "field",    "name": "qty",   "label": "Quantity", "value": "250" },
--       { "type": "list",     "name": "finish", "label": "Finish",
--         "choices": ["plain", "gold"], "value": "gold" },
--       { "type": "checkbox", "name": "loyal", "text": "Loyal customer", "value": false },
--       { "type": "label",    "name": "total", "text": "" },
--       { "type": "button",   "name": "go",    "text": "Quote", "call": "screenQuote" } ] }
--
-- The kinds: heading, label (texts); field (one line), area (several
-- lines), password (asked for in a dialog, never shown), checkbox, list
-- (one line chosen), button. A button with "call" calls that handler with
-- one parameter, an array of the values of the screen's field, area,
-- password, checkbox and list controls by name (or of those its "send"
-- lists). The answer is the next thing to show: a screen with "controls"
-- replaces this one; one with "set" (name: new text or value) changes the
-- controls named and leaves the rest; "message" is shown in the status
-- line with either, or alone.
--
-- Newer kinds and keys (an older player refuses a screen with any of
-- them whole): radio (one of its "choices", as radio buttons); table
-- ("columns", "rows" of cells; its value is the number of the row
-- chosen); image ("data": a PNG, JPEG or GIF in base64; "text" shows
-- when the pointer rests on it); "hint" and "error" on an input control,
-- a line under it; and beside "set", "errors" (name: a line of what is
-- wrong), which puts them under the controls named, takes away the
-- others', and keeps what the user entered.
--
-- Use: open this file in the IDE (or build a standalone from it with
-- Remote Client Library, JSON Codec Library and the Internet library), and
-- give it the address of the server's page and the handler that returns
-- the first screen. Or from a script: rpOpen tUrl, "screenStart".

constant kScreens = 1
constant kTypes = "heading,label,field,area,password,checkbox,list,button,radio,table,image"
constant kInputTypes = "field,area,password,checkbox,list,radio,table"
constant kScreenKeys = "screens,title,controls,set,message,errors"
constant kControlKeys = "type,name,text,label,value,choices,call,send,columns,rows,data,hint,error"
constant kMaxControls = 200
constant kMaxText = 20000
constant kMaxLine = 300
constant kMaxChoices = 500
constant kMaxColumns = 12
constant kMaxRadios = 20
-- an image's data: base64, at most this many characters (about 384 KB)
constant kMaxImageData = 524288
constant kImageHeight = 320
constant kNoteSize = 11
constant kWidth = 440
constant kEdge = 16
constant kMaxHeight = 900
-- room kept above the window's top for its title bar
constant kTitleBar = 32
constant kDefaultServer = "http://127.0.0.1:8088/remote.lc"
constant kDefaultStart = "screenStart"
constant kPatience = 30
-- the name of the client library's connection the player's calls go to
constant kConnection = "BeyondRemotePlayer"
-- The player's own look: these colours and sizes are written here, never
-- taken from what a server sends
constant kPaper = "245,247,251"
constant kInk = "27,37,64"
constant kMuted = "91,102,128"
constant kBad = "179,38,30"
constant kCard = "255,255,255"
constant kLine = "217,222,234"
constant kAccent = "47,111,237"
constant kOnAccent = "255,255,255"
constant kHeadingSize = 17
constant kBodySize = 13

-- The screen that is shown: for each control's name its "type", and for a
-- button its "call" and "send", for a password its "value"
local sControls
-- The names in the order they were drawn
local sOrder
-- The id of the call whose answer is waited for: an older answer is not
-- shown over a newer question
local sAsked
-- When that call was sent (the seconds): a second press while it waits is
-- not sent again, unless it has waited longer than kPatience
local sAskedAt
-- True while the player's own first screen (the server's address) shows
local sAtStart
-- True while the IDE's mark that this stack has changed is one the player
-- itself caused (see rpNotChanged)
local sUnchanged
-- The screen as it was drawn, to draw again with errors beside its controls
local sScreen

on openStack
   -- (the message comes to this stack's card; a substack's is not ours)
   if the short name of the owner of the target is not the short name of me then pass openStack
   try
      put not rpIdeSaysChanged() into sUnchanged
   catch tError
      put false into sUnchanged
   end try
   rpStart
   -- opened with File > Open Stack, a script-only stack opens hidden, in
   -- the Script Editor: the player is a window, so it shows itself
   show me
   if the left of me < 0 or the top of me < 0 then
      set the rect of me to item 1 of the screenLoc - the width of me div 2, \
            item 2 of the screenLoc - the height of me div 2, \
            item 1 of the screenLoc - the width of me div 2 + the width of me, \
            item 2 of the screenLoc - the height of me div 2 + the height of me
   end if
   rpNotChanged
   pass openStack
end openStack

-- The IDE marks a stack as changed when the user types into one of its
-- fields. The player's file is its script alone: what is typed into it is
-- never saved, so the IDE should not ask to save it at the end. The mark
-- is taken off only while the player made all of it: a script applied in
-- the Script Editor empties sUnchanged, and the mark stays.
on openField
   rpNotChanged
   pass openField
end openField

private command rpNotChanged
   if sUnchanged is not true then exit rpNotChanged
   try
      revIDESetUnedited the short name of me
   catch tError
      -- not in the IDE: nothing marks it
   end try
end rpNotChanged

private function rpIdeSaysChanged
   return revIDEStackIsEdited(the short name of me)
end rpIdeSaysChanged

-- The controls that span the window follow its width.
on resizeStack pNewWidth
   rpLayout pNewWidth
   pass resizeStack
end resizeStack

private command rpLayout pWidth
   local tName, tRect
   set the defaultStack to the short name of me
   put max(pWidth, 240) - kEdge into pWidth
   repeat for each line tName in sOrder & return & "rp_status"
      if tName is empty then next repeat
      if tName is not "rp_status" and sControls[tName]["type"] is not among the items of "heading,label,field,area,list" then next repeat
      if there is a field tName of me then
         put the rect of field tName of me into tRect
         set the rect of field tName of me to item 1 of tRect, item 2 of tRect, pWidth, item 4 of tRect
      end if
      if there is a field ("rp_l_" & tName) of me then
         put the rect of field ("rp_l_" & tName) of me into tRect
         set the rect of field ("rp_l_" & tName) of me to item 1 of tRect, item 2 of tRect, pWidth, item 4 of tRect
      end if
   end repeat
end rpLayout

-- Builds the window and shows the player's own first screen, which asks
-- for the server. Safe to call again.
command rpStart
   local tScreen, tError
   set the defaultStack to the short name of me
   if there is no field "rp_status" of me then
      set the width of me to kWidth
      set the resizable of me to true
      create field "rp_status"
      set the lockText of field "rp_status" to true
      set the traversalOn of field "rp_status" to false
      set the showBorder of field "rp_status" to false
      set the opaque of field "rp_status" to false
      set the backgroundColor of me to kPaper
      set the textColor of me to kInk
      set the textSize of me to kBodySize
   end if
   try
      rpLoadLibraries
   catch tError
      rpSay "This player needs Remote Client Library and JSON Codec Library." && line 1 of tError, "bad"
      exit rpStart
   end try
   put kScreens into tScreen["screens"]
   put "Beyond Remote Player" into tScreen["title"]
   put "heading" into tScreen["controls"][1]["type"]
   put "top" into tScreen["controls"][1]["name"]
   put "Open an application" into tScreen["controls"][1]["text"]
   put "field" into tScreen["controls"][2]["type"]
   put "server" into tScreen["controls"][2]["name"]
   put "The address of the server's page" into tScreen["controls"][2]["label"]
   put kDefaultServer into tScreen["controls"][2]["value"]
   put "field" into tScreen["controls"][3]["type"]
   put "start" into tScreen["controls"][3]["name"]
   put "The handler that returns the first screen" into tScreen["controls"][3]["label"]
   put kDefaultStart into tScreen["controls"][3]["value"]
   put "button" into tScreen["controls"][4]["type"]
   put "open" into tScreen["controls"][4]["name"]
   put "Open" into tScreen["controls"][4]["text"]
   -- (true while it is drawn too: its Open button is the primary one)
   put true into sAtStart
   rpShow tScreen
   put true into sAtStart
end rpStart

-- In the IDE both libraries are loaded; a standalone has what its
-- settings include; beside a kit's copy of this file are copies of both.
private command rpLoadLibraries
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
end rpLoadLibraries

-- Names the server and asks it for the first screen. pMode is
-- remoteConnect's: "cookie" (the default) or "token".
command rpOpen pUrl, pCall, pMode
   if pCall is empty then put kDefaultStart into pCall
   if not rpCallOk(pCall) then
      rpSay "That is not the name of a handler:" && pCall, "bad"
      exit rpOpen
   end if
   if not (pUrl begins with "https://" or pUrl begins with "http://") then
      rpSay "The address of the server's page starts with https:// (or http:// on this computer).", "bad"
      exit rpOpen
   end if
   -- (a phone's engine keeps no cookies for the library, so there the
   -- session travels as a token, the mode for a mobile app)
   if pMode is empty and the platform is among the items of "android,iphone" then put "token" into pMode
   -- (the player's calls keep a connection of their own, so a stack
   -- open beside it that calls another server keeps its server too;
   -- a client library from before connections had names takes the third
   -- parameter as nothing, and the player then shares the one connection)
   remoteConnect pUrl, pMode, kConnection
   rpAsk pCall
end rpOpen

-- Makes the player's own connection the one its calls go to, where the
-- client library has connections of their own and the player has made
-- its one.
private command rpUseConnection
   try
      if kConnection is among the lines of remoteConnections() then
         remoteUseConnection kConnection
      end if
   catch tError
      -- an older client library: the one connection there is
   end try
end rpUseConnection

-- Calls pCall on the server, with pValues (an array) when there are any,
-- and shows its answer when it comes.
command rpAsk pCall, pValues
   if not rpCallOk(pCall) then
      rpSay "That is not the name of a handler:" && pCall, "bad"
      exit rpAsk
   end if
   rpSay "Waiting for the server...", "wait"
   rpUseConnection
   if pValues is an array then
      remoteCallAsync pCall, "rpAnswered", the long id of me, pValues
   else
      remoteCallAsync pCall, "rpAnswered", the long id of me
   end if
   put the result into sAsked
   put the seconds into sAskedAt
end rpAsk

on rpAnswered pId, pValue, pError, pMessage
   if pId is not sAsked then exit rpAnswered
   put empty into sAsked
   if pError is not empty then
      rpSay pMessage, "bad"
      exit rpAnswered
   end if
   rpSay empty
   rpShow pValue
end rpAnswered

-- True while an answer is waited for.
function rpWaiting
   return sAsked is not empty
end rpWaiting

-- Shows what a server's answer describes, or says why it cannot.
command rpShow pScreen
   local tWhy
   put rpProblem(pScreen) into tWhy
   if tWhy is not empty then
      rpSay "The server sent a screen this player will not show:" && tWhy, "bad"
      exit rpShow
   end if
   if pScreen["controls"] is an array then
      if pScreen["errors"] is an array then rpErrorsInto pScreen, pScreen["errors"]
      rpDraw pScreen
      put false into sAtStart
   end if
   if pScreen["set"] is an array then
      rpSet pScreen["set"]
   end if
   if pScreen["errors"] is an array and pScreen["controls"] is not an array then
      rpDrawWithErrors pScreen["errors"]
   end if
   if pScreen["message"] is not empty then
      rpSay pScreen["message"]
   end if
end rpShow

----------------------------------------------------------------------
-- What is refused

-- Empty for a screen this player shows; if not, why it does not. All of
-- a screen is looked at before any of it is drawn.
function rpProblem pScreen
   local tKey, tCount, tIndex, tControl, tName, tNames, tType, tChoice, tSend, tKinds, tLower, tWhy
   if pScreen is not an array then return "it is not a screen."
   if pScreen["screens"] is not kScreens then return "it is not a screen of version" && kScreens & "."
   repeat for each key tKey in pScreen
      if tKey contains comma or tKey is not among the items of kScreenKeys then return "it has something this player does not know:" && rpShort(tKey)
   end repeat
   if not rpTextOk(pScreen["title"], kMaxLine, true) then return "its title is not one line of text."
   if not rpTextOk(pScreen["message"], kMaxText, false) then return "its message is not a text."
   if "controls" is among the keys of pScreen then
      if pScreen["controls"] is not an array then return "its controls are not a list."
      put the number of elements of pScreen["controls"] into tCount
      if tCount > kMaxControls then return "it has more than" && kMaxControls && "controls."
      repeat with tIndex = 1 to tCount
         if pScreen["controls"][tIndex] is not an array then return "its controls are not a list of controls."
         put pScreen["controls"][tIndex] into tControl
         repeat for each key tKey in tControl
            if tKey contains comma or tKey is not among the items of kControlKeys then return "a control has something this player does not know:" && rpShort(tKey)
         end repeat
         put tControl["type"] into tType
         if tType is an array or tType is empty or tType contains comma or tType is not among the items of kTypes then return "it has a kind of control this player does not know:" && rpShort(tType)
         put tControl["name"] into tName
         if not rpNameOk(tName) then return "a control's name is not a plain name:" && rpShort(tName)
         put toLower(tName) into tLower
         if tNames[tLower] is not empty then return "two controls are named" && tName & "."
         put tType into tNames[tLower]
         if not rpTextOk(tControl["text"], kMaxText, tType is not among the items of "label,area") then return "the text of" && tName && "is not a text this player shows."
         if not rpTextOk(tControl["label"], kMaxLine, true) then return "the label of" && tName && "is not one line of text."
         if tType is "area" and not rpTextOk(tControl["value"], kMaxText, false) then return "the value of" && tName && "is not a text."
         if tType is not "area" and not rpTextOk(tControl["value"], kMaxLine, true) then return "the value of" && tName && "is not one line of text."
         if tType is "radio" and the number of elements of tControl["choices"] < 1 then return tName && "has no choices."
         if "choices" is among the keys of tControl then
            if tType is not among the items of "list,radio" then return tName && "has choices and is not a list."
            if tType is "radio" and (tControl["choices"] is not an array or the number of elements of tControl["choices"] > kMaxRadios) then
               return "the choices of" && tName && "are not a list of at most" && kMaxRadios & "."
            end if
            if tControl["choices"] is not an array or the number of elements of tControl["choices"] > kMaxChoices then return "the choices of" && tName && "are not a list of at most" && kMaxChoices & "."
            repeat with tChoice = 1 to the number of elements of tControl["choices"]
               if "" & tChoice is not among the keys of tControl["choices"] or tControl["choices"][tChoice] is empty \
                     or not rpTextOk(tControl["choices"][tChoice], kMaxLine, true) then
                  return "a choice of" && tName && "is not one line of text."
               end if
            end repeat
         end if
         if "call" is among the keys of tControl then
            if tType is not "button" then return tName && "names a call and is not a button."
            if not rpCallOk(tControl["call"]) then return "the call of" && tName && "is not the name of a handler."
         end if
         if "send" is among the keys of tControl then
            if tType is not "button" then return tName && "lists values to send and is not a button."
            if tControl["send"] is not an array or the number of elements of tControl["send"] > kMaxControls then return "what" && tName && "sends is not a list of names."
         end if
         if "hint" is among the keys of tControl or "error" is among the keys of tControl then
            if tType is not among the items of kInputTypes then return tName && "has a hint or an error and takes no value."
            if not rpTextOk(tControl["hint"], kMaxLine, true) then return "the hint of" && tName && "is not one line of text."
            if not rpTextOk(tControl["error"], kMaxLine, true) then return "the error of" && tName && "is not one line of text."
         end if
         put rpTableProblem(tControl, tType, tName) into tWhy
         if tWhy is not empty then return tWhy
         put rpImageProblem(tControl, tType, tName) into tWhy
         if tWhy is not empty then return tWhy
      end repeat
      -- what a button sends are input controls of this same screen
      repeat with tIndex = 1 to tCount
         if pScreen["controls"][tIndex]["send"] is not an array then next repeat
         repeat for each element tSend in pScreen["controls"][tIndex]["send"]
            if tSend is an array or tNames[toLower(tSend)] is not among the items of kInputTypes then
               return "a button sends the value of something that is not a field, area, password, checkbox or list of its screen."
            end if
         end repeat
      end repeat
   end if
   -- the names "set" and "errors" give are of the screen it comes with,
   -- or of the one shown
   if "controls" is among the keys of pScreen then
      put tNames into tKinds
   else
      repeat for each key tKey in sControls
         put sControls[tKey]["type"] into tKinds[toLower(tKey)]
      end repeat
   end if
   if "set" is among the keys of pScreen then
      if pScreen["set"] is not an array then return "what it changes is not a list of names."
      -- the player's own first screen (the server's address, the
      -- handler to start with) is not a server's to change: an answer
      -- could have put another address there for the next press
      if "controls" is not among the keys of pScreen and sAtStart is true then
         return "it changes a control that is not on the screen:" && rpShort(line 1 of the keys of pScreen["set"])
      end if
      repeat for each key tKey in pScreen["set"]
         if tKinds[toLower(tKey)] is empty then return "it changes a control that is not on the screen:" && rpShort(tKey)
         if tKinds[toLower(tKey)] is "image" then return "it changes an image, which only a new screen can do:" && rpShort(tKey)
         if not rpTextOk(pScreen["set"][tKey], kMaxText, tKinds[toLower(tKey)] is not among the items of "label,area") then
            return "the new text of" && tKey && "is not a text this player shows."
         end if
      end repeat
   end if
   if "errors" is among the keys of pScreen then
      if pScreen["errors"] is not an array then return "its errors are not a list of names."
      if "controls" is not among the keys of pScreen and sAtStart is true then
         return "it puts an error beside a control that is not on the screen:" && rpShort(line 1 of the keys of pScreen["errors"])
      end if
      repeat for each key tKey in pScreen["errors"]
         if tKinds[toLower(tKey)] is not among the items of kInputTypes then
            return "it puts an error beside something that takes no value:" && rpShort(tKey)
         end if
         if not rpTextOk(pScreen["errors"][tKey], kMaxLine, true) then return "the error of" && tKey && "is not one line of text."
      end repeat
   end if
   if "controls" is not among the keys of pScreen and "set" is not among the keys of pScreen \
         and "errors" is not among the keys of pScreen and pScreen["message"] is empty then
      return "it has nothing to show."
   end if
   return empty
end rpProblem

-- Empty for a table's columns and rows this player shows ("columns": a
-- list of one-line headings, "rows": a list of rows, each a list of
-- one-line cells, no more than there are columns; no cell has a tab).
private function rpTableProblem pControl, pType, pName
   local tColumns, tRow, tCell, tCount
   if pType is not "table" then
      if "columns" is among the keys of pControl or "rows" is among the keys of pControl then return pName && "has columns or rows and is not a table."
      return empty
   end if
   if pControl["columns"] is not an array then return "the columns of" && pName && "are not a list."
   put the number of elements of pControl["columns"] into tColumns
   if tColumns < 1 or tColumns > kMaxColumns then return pName && "has not from 1 to" && kMaxColumns && "columns."
   repeat with tCell = 1 to tColumns
      if not rpCellOk(pControl["columns"][tCell]) then return "a column of" && pName && "is not one line of text."
   end repeat
   if "rows" is among the keys of pControl and pControl["rows"] is not an array and pControl["rows"] is not empty then
      return "the rows of" && pName && "are not a list."
   end if
   put the number of elements of pControl["rows"] into tCount
   if tCount > kMaxChoices then return pName && "has more than" && kMaxChoices && "rows."
   repeat with tRow = 1 to tCount
      if pControl["rows"][tRow] is not an array or the number of elements of pControl["rows"][tRow] > tColumns then
         return "a row of" && pName && "is not a list of at most" && tColumns && "cells."
      end if
      repeat for each key tCell in pControl["rows"][tRow]
         if tCell is not an integer or tCell < 1 or tCell > tColumns or not rpCellOk(pControl["rows"][tRow][tCell]) then
            return "a cell of" && pName && "is not one line of text."
         end if
      end repeat
   end repeat
   return empty
end rpTableProblem

private function rpCellOk pText
   if not rpTextOk(pText, kMaxLine, true) then return false
   return not (pText contains tab)
end rpCellOk

-- Empty for an image this player shows: "data" is a PNG, JPEG or GIF
-- picture in base64, and nothing else.
private function rpImageProblem pControl, pType, pName
   local tData
   if pType is not "image" then
      if "data" is among the keys of pControl then return pName && "has data and is not an image."
      return empty
   end if
   if pControl["data"] is an array or pControl["data"] is empty then return "the image" && pName && "has no data."
   if the number of chars of pControl["data"] > kMaxImageData then return "the image" && pName && "is too big."
   if not matchText(pControl["data"], "^[A-Za-z0-9+/=" & return & numToCodepoint(13) & " ]+\z") then return "the data of" && pName && "is not base64."
   if not rpTextOk(pControl["text"], kMaxLine, true) then return "the text of" && pName && "is not one line of text."
   put base64Decode(pControl["data"]) into tData
   if byte 1 to 8 of tData is not (numToByte(137) & "PNG" & numToByte(13) & numToByte(10) & numToByte(26) & numToByte(10)) \
         and byte 1 to 3 of tData is not (numToByte(255) & numToByte(216) & numToByte(255)) \
         and byte 1 to 4 of tData is not "GIF8" then
      return "the data of" && pName && "is not a PNG, JPEG or GIF picture."
   end if
   return empty
end rpImageProblem

-- A control's name: a letter, then letters, digits and underscores, forty
-- at most, and not one of the player's own (rp_...).
private function rpNameOk pName
   if pName is an array then return false
   if not matchText(pName, "^[A-Za-z][A-Za-z0-9_]{0,39}\z") then return false
   return not (pName begins with "rp_")
end rpNameOk

-- The name of a handler of the server.
private function rpCallOk pCall
   if pCall is an array then return false
   return matchText(pCall, "^[A-Za-z][A-Za-z0-9_]{0,63}\z")
end rpCallOk

-- A text (empty is one): not an array, not too long, with no character
-- that is not text, and on one line when it must be.
private function rpTextOk pText, pMax, pOneLine
   if pText is an array then return false
   if the number of chars of pText > pMax then return false
   if pText contains numToCodepoint(0) then return false
   if pOneLine and (pText contains return or pText contains numToCodepoint(13)) then return false
   return true
end rpTextOk

-- The start of something of the server's, to name in a refusal.
private function rpShort pText
   if pText is an array then return "(a list)"
   replace return with space in pText
   if the number of chars of pText > 40 then return char 1 to 40 of pText & "..."
   return pText
end rpShort

----------------------------------------------------------------------
-- Drawing. Every property set on a control is written out here.

private command rpDraw pScreen
   local tIndex, tControl, tName, tType, tTop, tRight, tLines, tHeight, tLine
   local tWidth, tRowLeft, tRowTop, tPrimary, tChoice, tColumns, tPicture, tScale
   put false into tPrimary
   put pScreen into sScreen
   set the defaultStack to the short name of me
   lock screen
   repeat with tIndex = the number of controls of me down to 1
      if the short name of control tIndex of me is not "rp_status" then
         delete control tIndex of me
      end if
   end repeat
   put empty into sControls
   put empty into sOrder
   set the title of me to pScreen["title"]
   put kEdge into tTop
   put max(the width of me, 240) - kEdge into tRight
   repeat with tIndex = 1 to the number of elements of pScreen["controls"]
      put pScreen["controls"][tIndex] into tControl
      put tControl["name"] into tName
      put tControl["type"] into tType
      put tType into sControls[tName]["type"]
      put tName & return after sOrder
      if tControl["label"] is not empty and tType is among the items of "field,area,list,password,radio,table,image" then
         create field ("rp_l_" & tName)
         rpPlain "rp_l_" & tName
         set the rect of field ("rp_l_" & tName) to kEdge, tTop, tRight, tTop + 18
         set the textColor of field ("rp_l_" & tName) to kMuted
         put tControl["label"] into field ("rp_l_" & tName)
         add 20 to tTop
      end if
      switch tType
         case "heading"
         case "label"
            create field tName
            rpPlain tName
            set the dontWrap of field tName to (tType is "heading")
            if tType is "heading" then
               set the textStyle of field tName to "bold"
               set the textSize of field tName to kHeadingSize
            end if
            set the rect of field tName to kEdge, tTop, tRight, tTop + 20
            put tControl["text"] into field tName
            put max(20, min(the formattedHeight of field tName, 400)) into tHeight
            set the rect of field tName to kEdge, tTop, tRight, tTop + tHeight
            add tHeight + 8 to tTop
            break
         case "field"
            create field tName
            set the dontWrap of field tName to true
            set the autoTab of field tName to true
            rpCard tName
            set the rect of field tName to kEdge, tTop, tRight, tTop + 24
            put tControl["value"] into field tName
            add 32 to tTop
            break
         case "area"
            create field tName
            set the vScrollbar of field tName to true
            rpCard tName
            set the rect of field tName to kEdge, tTop, tRight, tTop + 96
            put tControl["value"] into field tName
            add 104 to tTop
            break
         case "list"
            create field tName
            set the lockText of field tName to true
            set the listBehavior of field tName to true
            set the dontWrap of field tName to true
            rpCard tName
            put empty into tLines
            repeat with tLine = 1 to the number of elements of tControl["choices"]
               put tControl["choices"][tLine] & return after tLines
            end repeat
            delete the last char of tLines
            -- a scroll bar only for more lines than the field shows
            set the vScrollbar of field tName to (the number of lines of tLines > 8)
            put min(max(the number of lines of tLines, 1), 8) * 18 + 8 into tHeight
            set the hiliteColor of field tName to kAccent
            set the rect of field tName to kEdge, tTop, tRight, tTop + tHeight
            put tLines into field tName
            rpChoose tName, tControl["value"]
            add tHeight + 8 to tTop
            break
         case "checkbox"
            create button tName
            set the style of button tName to "checkbox"
            set the label of button tName to tControl["text"]
            set the hilite of button tName to (tControl["value"] is true)
            -- as wide as its label, so its focus ring is no wider
            set the rect of button tName to kEdge, tTop, kEdge + min(the formattedWidth of button tName + 8, tRight - kEdge), tTop + 22
            add 28 to tTop
            break
         case "password"
            create button tName
            set the style of button tName to "standard"
            set the label of button tName to "Enter..."
            set the rect of button tName to kEdge, tTop, kEdge + 140, tTop + 24
            put empty into sControls[tName]["value"]
            add 32 to tTop
            break
         case "radio"
            -- one button a choice, named after the control and the
            -- choice's number; the player keeps one of them chosen
            put the number of elements of tControl["choices"] into sControls[tName]["count"]
            repeat with tChoice = 1 to sControls[tName]["count"]
               create button (rpRadio(tName, tChoice))
               set the style of button rpRadio(tName, tChoice) to "radioButton"
               set the showBorder of button rpRadio(tName, tChoice) to false
               set the hiliteBorder of button rpRadio(tName, tChoice) to false
               set the label of button rpRadio(tName, tChoice) to tControl["choices"][tChoice]
               set the hilite of button rpRadio(tName, tChoice) to (tControl["value"] is not empty and tControl["choices"][tChoice] is tControl["value"])
               set the rect of button rpRadio(tName, tChoice) to kEdge, tTop, \
                     kEdge + min(the formattedWidth of button rpRadio(tName, tChoice) + 8, tRight - kEdge), tTop + 22
               add 24 to tTop
            end repeat
            add 4 to tTop
            break
         case "table"
            put the number of elements of tControl["columns"] into tColumns
            put rpTabStops(tControl, tColumns, tRight - kEdge - 16) into tWidth
            -- the headings, bold, over the rows
            create field ("rp_t_" & tName)
            rpPlain "rp_t_" & tName
            set the dontWrap of field ("rp_t_" & tName) to true
            set the tabStops of field ("rp_t_" & tName) to tWidth
            set the textStyle of field ("rp_t_" & tName) to "bold"
            set the rect of field ("rp_t_" & tName) to kEdge, tTop, tRight, tTop + 20
            put empty into tLines
            repeat with tLine = 1 to tColumns
               put tControl["columns"][tLine] & tab after tLines
            end repeat
            delete the last char of tLines
            put tLines into field ("rp_t_" & tName)
            add 20 to tTop
            create field tName
            set the lockText of field tName to true
            set the listBehavior of field tName to true
            set the dontWrap of field tName to true
            set the tabStops of field tName to tWidth
            rpCard tName
            put empty into tLines
            repeat with tLine = 1 to the number of elements of tControl["rows"]
               repeat with tChoice = 1 to tColumns
                  put tControl["rows"][tLine][tChoice] after tLines
                  if tChoice < tColumns then put tab after tLines
               end repeat
               put return after tLines
            end repeat
            delete the last char of tLines
            put the number of elements of tControl["rows"] into sControls[tName]["count"]
            set the vScrollbar of field tName to (sControls[tName]["count"] > 10)
            put min(max(sControls[tName]["count"], 1), 10) * 18 + 8 into tHeight
            set the hiliteColor of field tName to kAccent
            set the rect of field tName to kEdge, tTop, tRight, tTop + tHeight
            put tLines into field tName
            rpSetValue tName, tControl["value"]
            add tHeight + 8 to tTop
            break
         case "image"
            create image tName
            put base64Decode(tControl["data"]) into tPicture
            put tPicture into image tName
            set the lockLoc of image tName to true
            put the formattedWidth of image tName into tWidth
            put the formattedHeight of image tName into tHeight
            if tWidth < 1 or tHeight < 1 then
               put 1 into tWidth
               put 1 into tHeight
            end if
            -- no wider than the window, no taller than kImageHeight
            put min(1, (tRight - kEdge) / tWidth, kImageHeight / tHeight) into tScale
            put max(1, round(tWidth * tScale)) into tWidth
            put max(1, round(tHeight * tScale)) into tHeight
            set the rect of image tName to kEdge, tTop, kEdge + tWidth, tTop + tHeight
            set the toolTip of image tName to tControl["text"]
            add tHeight + 8 to tTop
            break
         case "button"
            create button tName
            set the style of button tName to "standard"
            set the label of button tName to tControl["text"]
            put max(100, min(the formattedWidth of button tName + 24, tRight - kEdge)) into tWidth
            -- buttons one after another stand in a row while they fit
            if tRowLeft is empty or tRowLeft + tWidth > tRight then
               put kEdge into tRowLeft
               put tTop into tRowTop
               add 34 to tTop
            end if
            set the rect of button tName to tRowLeft, tRowTop, tRowLeft + tWidth, tRowTop + 26
            put tRowLeft + tWidth + 8 into tRowLeft
            put tControl["call"] into sControls[tName]["call"]
            if tControl["send"] is an array then put tControl["send"] into sControls[tName]["send"]
            -- the button Return presses looks it
            if not tPrimary and (tControl["call"] is not empty or sAtStart is true) then
               put true into tPrimary
               set the opaque of button tName to true
               set the backgroundColor of button tName to kAccent
               set the textColor of button tName to kOnAccent
               set the textStyle of button tName to "bold"
            end if
            break
      end switch
      -- what went wrong with its value, then a word of help
      if tControl["error"] is not empty then
         rpNote "rp_e_" & tName, tControl["error"], "bad", tTop, tRight
         add the height of field ("rp_e_" & tName) + 4 to tTop
      end if
      if tControl["hint"] is not empty then
         rpNote "rp_h_" & tName, tControl["hint"], "hint", tTop, tRight
         add the height of field ("rp_h_" & tName) + 4 to tTop
      end if
      if tType is not "button" then put empty into tRowLeft
   end repeat
   set the rect of field "rp_status" to kEdge, tTop, tRight, tTop + 54
   rpFit min(tTop + 54 + kEdge, kMaxHeight)
   unlock screen
   rpNotChanged
end rpDraw

-- Makes the window pHeight high where it stands. A stack that is given a
-- height keeps its middle where it was, so a long screen pushed the
-- window's top, and its title bar with it, above the top of the display,
-- where it could not be reached to move it (reported 2026-12-14). The
-- top stays where it was now; a window that would end below the display
-- moves up, and never so far that its title bar leaves the display.
private command rpFit pHeight
   local tLeft, tTop, tArea
   put the left of me into tLeft
   put the top of me into tTop
   try
      put line (the screen of me) of the working screenRects into tArea
   catch tError
      put empty into tArea
   end try
   if the number of items of tArea is not 4 then put the screenRect into tArea
   if tTop + pHeight > item 4 of tArea then put item 4 of tArea - pHeight into tTop
   if tTop < item 2 of tArea + kTitleBar then put item 2 of tArea + kTitleBar into tTop
   set the rect of me to tLeft, tTop, tLeft + the width of me, tTop + pHeight
end rpFit

-- Where a table's columns start: each as wide as its longest text needs,
-- in its share of pWidth (a column of short numbers takes less than one
-- of words).
private function rpTabStops pControl, pColumns, pWidth
   local tColumn, tRow, tLongest, tAll, tStops, tAt, tShare
   repeat with tColumn = 1 to pColumns
      put max(4, the number of chars of pControl["columns"][tColumn]) into tLongest[tColumn]
      repeat with tRow = 1 to the number of elements of pControl["rows"]
         put max(tLongest[tColumn], the number of chars of pControl["rows"][tRow][tColumn]) into tLongest[tColumn]
      end repeat
      put min(tLongest[tColumn], 40) + 3 into tLongest[tColumn]
      add tLongest[tColumn] to tAll
   end repeat
   put 0 into tAt
   repeat with tColumn = 1 to pColumns - 1
      put max(40, round(pWidth * tLongest[tColumn] / tAll)) into tShare
      add tShare to tAt
      put tAt & comma after tStops
   end repeat
   if tStops is empty then return pWidth
   delete the last char of tStops
   return tStops
end rpTabStops

-- A small text under a control: its error or its hint.
private command rpNote pField, pText, pKind, pTop, pRight
   create field pField
   rpPlain pField
   set the textSize of field pField to kNoteSize
   if pKind is "bad" then
      set the textColor of field pField to kBad
   else
      set the textColor of field pField to kMuted
   end if
   set the rect of field pField to kEdge, pTop, pRight, pTop + 16
   put pText into field pField
   set the rect of field pField to kEdge, pTop, pRight, pTop + max(16, min(the formattedHeight of field pField, 200))
end rpNote

-- The name of the button of a radio control's choice
private function rpRadio pName, pChoice
   return "rp_o_" & pName & "_" & pChoice
end rpRadio

-- Puts the errors named into the controls of a screen about to be drawn
-- (and takes away those of the controls not named).
private command rpErrorsInto @pScreen, pErrors
   local tIndex, tKey
   repeat with tIndex = 1 to the number of elements of pScreen["controls"]
      put empty into pScreen["controls"][tIndex]["error"]
      repeat for each key tKey in pErrors
         if tKey is pScreen["controls"][tIndex]["name"] then put pErrors[tKey] into pScreen["controls"][tIndex]["error"]
      end repeat
   end repeat
end rpErrorsInto

-- Draws the screen shown again, as the user left it, with errors beside
-- the controls named and none beside the others.
private command rpDrawWithErrors pErrors
   local tScreen, tIndex, tName, tType, tPasswords
   put sScreen into tScreen
   repeat with tIndex = 1 to the number of elements of tScreen["controls"]
      put tScreen["controls"][tIndex]["name"] into tName
      put tScreen["controls"][tIndex]["type"] into tType
      switch tType
         case "heading"
         case "label"
         case "button"
            put rpValue(tName) into tScreen["controls"][tIndex]["text"]
            break
         case "password"
            put sControls[tName]["value"] into tPasswords[tName]
            break
         case "image"
            break
         default
            put rpValue(tName) into tScreen["controls"][tIndex]["value"]
      end switch
   end repeat
   rpErrorsInto tScreen, pErrors
   put the title of me into tScreen["title"]
   rpDraw tScreen
   repeat for each key tName in tPasswords
      rpSetValue tName, tPasswords[tName]
   end repeat
end rpDrawWithErrors

-- A field that takes a value: white, with a light border.
private command rpCard pField
   set the opaque of field pField to true
   set the backgroundColor of field pField to kCard
   set the borderColor of field pField to kLine
end rpCard

-- A field that shows a text and takes none.
private command rpPlain pField
   set the lockText of field pField to true
   set the traversalOn of field pField to false
   set the showBorder of field pField to false
   set the opaque of field pField to false
end rpPlain

-- The line of a list that is its value, or none.
private command rpChoose pName, pValue
   local tLine
   put 0 into tLine
   if pValue is not empty then
      set the wholeMatches to true
      put lineOffset(pValue, the text of field pName) into tLine
   end if
   set the hilitedLine of field pName to tLine
end rpChoose

-- Changes the controls named and leaves the rest.
private command rpSet pSet
   local tName, tOwn
   set the defaultStack to the short name of me
   repeat for each key tName in pSet
      -- the name as the screen has it (names differ by more than case)
      repeat for each key tOwn in sControls
         if tOwn is tName then
            rpSetValue tOwn, pSet[tName]
            exit repeat
         end if
      end repeat
   end repeat
end rpSet

-- Puts a value into a control of the screen, as the user could (and for
-- "set": a heading's, a label's or a button's text).
command rpSetValue pName, pValue
   local tChoice
   if pName is not among the keys of sControls or pValue is an array then exit rpSetValue
   set the defaultStack to the short name of me
   switch sControls[pName]["type"]
      case "heading"
      case "label"
      case "area"
         put pValue into field pName
         break
      case "field"
         put line 1 of pValue into field pName
         break
      case "list"
         rpChoose pName, pValue
         break
      case "checkbox"
         set the hilite of button pName to (pValue is true)
         break
      case "password"
         put pValue into sControls[pName]["value"]
         if pValue is empty then
            set the label of button pName to "Enter..."
         else
            set the label of button pName to "Entered. Change..."
         end if
         break
      case "button"
         set the label of button pName to line 1 of pValue
         break
      case "radio"
         repeat with tChoice = 1 to sControls[pName]["count"]
            set the hilite of button rpRadio(pName, tChoice) to \
                  (pValue is not empty and the label of button rpRadio(pName, tChoice) is pValue)
         end repeat
         break
      case "table"
         if pValue is an integer and pValue >= 1 and pValue <= sControls[pName]["count"] then
            set the hilitedLine of field pName to pValue
         else
            set the hilitedLine of field pName to 0
         end if
         break
   end switch
end rpSetValue

-- What a control of the screen holds now.
function rpValue pName
   local tChoice
   if pName is not among the keys of sControls then return empty
   set the defaultStack to the short name of me
   switch sControls[pName]["type"]
      case "field"
      case "area"
      case "heading"
      case "label"
         return the text of field pName
      case "list"
         if the hilitedLine of field pName is empty or the hilitedLine of field pName is 0 then return empty
         return line (the hilitedLine of field pName) of the text of field pName
      case "checkbox"
         return the hilite of button pName
      case "password"
         return sControls[pName]["value"]
      case "button"
         return the label of button pName
      case "radio"
         repeat with tChoice = 1 to sControls[pName]["count"]
            if the hilite of button rpRadio(pName, tChoice) then return the label of button rpRadio(pName, tChoice)
         end repeat
         return empty
      case "table"
         if the hilitedLine of field pName is empty or the hilitedLine of field pName is 0 then return empty
         return the hilitedLine of field pName
   end switch
   return empty
end rpValue

-- The names of the screen's controls, in the order drawn.
function rpControls
   return line 1 to -1 of sOrder
end rpControls

-- Says pText in the status line; pKind "bad" (what went wrong) and "wait"
-- (an answer is waited for) have colours of their own.
command rpSay pText, pKind
   if there is a field "rp_status" of me then
      switch pKind
         case "bad"
            set the textColor of field "rp_status" of me to kBad
            break
         case "wait"
            set the textColor of field "rp_status" of me to kMuted
            break
         default
            set the textColor of field "rp_status" of me to kInk
      end switch
      put pText into field "rp_status" of me
   end if
end rpSay

----------------------------------------------------------------------
-- What the user does

on mouseUp
   local tName
   if word 1 of the name of the target is not "button" then pass mouseUp
   put the short name of the target into tName
   -- a button of this window's own screen, and no other object of that name
   if tName is among the keys of sControls and there is a button tName of me \
         and the long id of the target is the long id of button tName of me then
      rpPress tName
   else if tName begins with "rp_o_" and there is a button tName of me \
         and the long id of the target is the long id of button tName of me then
      rpRadioPressed tName
   else
      pass mouseUp
   end if
end mouseUp

-- A choice of a radio control was clicked: it is the one chosen.
private command rpRadioPressed pButton
   local tName, tChoice
   set the defaultStack to the short name of me
   repeat for each line tName in sOrder
      if sControls[tName]["type"] is "radio" and pButton begins with ("rp_o_" & tName & "_") \
            and char (the number of chars of tName + 7) to -1 of pButton is an integer then
         repeat with tChoice = 1 to sControls[tName]["count"]
            set the hilite of button rpRadio(tName, tChoice) to (rpRadio(tName, tChoice) is pButton)
         end repeat
         exit repeat
      end if
   end repeat
end rpRadioPressed

-- Return (or Enter) in a one-line field presses the screen's first button
-- that does something, as a dialog's default button would. In a text
-- area it starts a new line as before.
on returnInField
   if not rpReturnPresses() then pass returnInField
end returnInField

on enterInField
   if not rpReturnPresses() then pass enterInField
end enterInField

private function rpReturnPresses
   local tName, tLine
   if word 1 of the name of the target is not "field" then return false
   put the short name of the target into tName
   if tName is not among the keys of sControls or sControls[tName]["type"] is not "field" then return false
   if there is no field tName of me or the long id of the target is not the long id of field tName of me then return false
   repeat for each line tLine in sOrder
      if sControls[tLine]["type"] is "button" and (sAtStart is true or sControls[tLine]["call"] is not empty) then
         rpPress tLine
         return true
      end if
   end repeat
   return false
end rpReturnPresses

-- A click on a button of the screen: a password is asked for; a button
-- with a call sends the values and waits for what to show next.
command rpPress pName
   local tValues, tName, tSend
   if pName is not among the keys of sControls then exit rpPress
   if sControls[pName]["type"] is "password" then
      ask password clear "Password:"
      if the result is not "Cancel" then rpSetValue pName, it
      exit rpPress
   end if
   if sControls[pName]["type"] is not "button" then exit rpPress
   if sAtStart is true then
      rpOpen rpValue("server"), rpValue("start")
      exit rpPress
   end if
   if sControls[pName]["call"] is empty then exit rpPress
   -- a second click while the answer is waited for sends nothing again
   if rpWaiting() and the seconds - sAskedAt < kPatience then
      rpSay "Waiting for the server...", "wait"
      exit rpPress
   end if
   if sControls[pName]["send"] is an array then
      repeat for each element tSend in sControls[pName]["send"]
         repeat for each key tName in sControls
            if tName is tSend then put rpValue(tName) into tValues[tName]
         end repeat
      end repeat
   else
      repeat for each key tName in sControls
         if sControls[tName]["type"] is among the items of kInputTypes then
            put rpValue(tName) into tValues[tName]
         end if
      end repeat
   end if
   rpAsk sControls[pName]["call"], tValues
end rpPress
