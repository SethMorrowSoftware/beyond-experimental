script "NotesPocket"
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

-- Beyond Remote's Notes sample as an app for a phone (EXPERIMENTAL;
-- tools/remote/README.md): the same accounts and the same notes as the
-- sample's web page, from a stack. It runs as it is on a desktop, in a
-- window the shape of a phone, and builds for Android or iOS with the
-- Internet library, JSON Codec and the Beyond Remote Client included.
--
-- Three things here are what an app on a phone needs and a page in a
-- browser does not:
--
--   It stays signed in. The connection is in the mode "token": the
--   server's answer to a sign-in holds a token, which this app keeps in
--   a file of its own and gives back to the library at its next start.
--   No password is ever kept.
--
--   It works with no network. The notes last fetched are kept and shown,
--   and a note written with no network waits in the app and is sent
--   when Sync next reaches the server. A note the server took is never
--   sent twice: a waiting note leaves the queue only on the server's
--   own answer.
--
--   It never waits. Every call is remoteCallAsync, so the window stays
--   alive while an answer is on its way.
--
-- None of the application is here: who may sign up, how many notes a
-- user may keep and who may read them are decided by notes-app
-- .livecodescript, which stays on the server. This script is what a user
-- of the app receives, so it is under the GPL as the engine is, and
-- anyone may read it. Nothing private belongs in it.

constant kDefaultServer = "http://127.0.0.1:8088/remote.lc"
constant kConnection = "NotesPocket"
constant kKeptFile = "notes-pocket.txt"
constant kKeptMark = "NotesPocket 1"
constant kMostWaiting = 50

-- The look the samples share
constant kPaper = "245,247,251"
constant kInk = "27,37,64"
constant kMuted = "91,102,128"
constant kCard = "255,255,255"
constant kLine = "217,222,234"
constant kAccent = "47,111,237"
constant kOnAccent = "255,255,255"
constant kGood = "26,127,75"
constant kBad = "179,38,30"

local sUser      -- who the server says is signed in, or empty
local sNotes     -- the notes last fetched: [n]["id"], ["text"], ["when"]
local sWaiting   -- the texts of notes not sent yet, a line each (URL-encoded)
local sSending   -- true while a waiting note is on its way
local sIds       -- the id of each line of the list, by line; empty for a waiting one
local sKeptIn    -- the folder the kept file is in, when a test names one
local sServer    -- the address the app is connected to: the token, the
                 -- user and the notes kept are that server's and no other's

on openStack
   if the short name of the owner of the target is not the short name of me then pass openStack
   npStart
   show me
   if the environment is not "mobile" and (the left of me < 0 or the top of me < 0) then set the loc of me to the screenLoc
   pass openStack
end openStack

command npStart
   npBuild
   try
      npLoadLibraries
   catch tError
      npSay "This app needs the Beyond Remote client and the JSON Codec library beside it." && line 1 of tError, "bad"
      exit npStart
   end try
   npReadKept
   npConnect
end npStart

command npLoadLibraries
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
   if not tHave then start using stack (tFolder & "/jsoncodec.livecodescript")
   try
      get remotePending()
      put true into tHave
   catch tError
      put false into tHave
   end try
   if not tHave then start using stack (tFolder & "/beyond-remote-client.livecodescript")
end npLoadLibraries

----------------------------------------------------------------------
-- What the app keeps between runs: the server's address, the name, the
-- sign-in token, the notes last fetched and the notes that wait. Never
-- a password. On a phone the file is in the app's own documents, which
-- no other app reads.

-- (a test keeps its file where it says)
command npKeepIn pFolder
   put pFolder into sKeptIn
end npKeepIn

private function npKeptPath
   local tFolder
   if sKeptIn is not empty then return sKeptIn & "/" & kKeptFile
   if the environment is "mobile" then
      put specialFolderPath("documents") into tFolder
   else
      put specialFolderPath("support") & "/OXT-Beyond Notes Pocket" into tFolder
      if there is no folder tFolder then create folder tFolder
   end if
   return tFolder & "/" & kKeptFile
end npKeptPath

private command npKeep
   local tKept, tToken
   try
      put remoteSignInToken() into tToken
   catch tError
      put empty into tToken
   end try
   put sServer into tKept["server"]
   put sUser into tKept["user"]
   put tToken into tKept["token"]
   put sNotes into tKept["notes"]
   put sWaiting into tKept["waiting"]
   try
      put kKeptMark & numToByte(10) & arrayEncode(tKept) into url ("binfile:" & npKeptPath())
   catch tError
      -- (a device that will not keep the file still works until it is closed)
   end try
end npKeep

private command npReadKept
   local tData, tKept
   put empty into sUser
   put empty into sNotes
   put empty into sWaiting
   try
      put url ("binfile:" & npKeptPath()) into tData
      if byte 1 to the number of bytes of kKeptMark + 1 of tData is kKeptMark & numToByte(10) then
         put arrayDecode(byte the number of bytes of kKeptMark + 2 to -1 of tData) into tKept
      end if
   catch tError
      put empty into tKept
   end try
   if tKept is not an array then exit npReadKept
   put line 1 of tKept["server"] into sServer
   if sServer is not empty then put sServer into field "server" of me
   put line 1 of tKept["user"] into sUser
   if tKept["notes"] is an array then put tKept["notes"] into sNotes
   put tKept["waiting"] into sWaiting
   -- (the token goes to the library once it is connected: npConnect)
   put line 1 of tKept["token"] into field "keptToken" of me
end npReadKept

----------------------------------------------------------------------
-- The server

command npConnect
   local tServer, tToken
   put word 1 to -1 of field "server" of me into tServer
   if tServer is empty then put kDefaultServer into tServer
   -- the token kept from the last run, or the one held now
   put field "keptToken" of me into tToken
   put empty into field "keptToken" of me
   if tToken is empty and sServer is not empty then
      try
         remoteUseConnection kConnection
         put remoteSignInToken() into tToken
      catch tError
         put empty into tToken
      end try
   end if
   if tServer is not sServer then
      -- another server: the token is never sent to it, and the user and
      -- the notes kept are not its own. (What waits is the user's
      -- writing, and stays.)
      put empty into tToken
      put empty into sUser
      put empty into sNotes
   end if
   put tServer into sServer
   remoteConnect tServer, "token", kConnection
   -- a call that only looks something up is sent again when the network
   -- loses it; one that adds a note is not (it may have been added)
   try
      remoteSetRetries 2, 400, "remote.hello,whoAmI,notes"
      remoteSetTimeout 20
   catch tError
   end try
   if tToken is not empty then remoteSetSignInToken tToken
   npShow
   npSay "Connecting...", "wait"
   npUse
   remoteCallAsync "whoAmI", "npWhoArrived", the long id of me
end npConnect

private command npUse
   remoteUseConnection kConnection
end npUse

-- True when the error is of the network and not the server's answer:
-- what was asked may be asked again later.
private function npNoNetwork pErrorCode
   return pErrorCode is among the items of "network,timeout,bad_answer"
end npNoNetwork

on npWhoArrived pId, pValue, pErrorCode, pErrorMessage
   if npNoNetwork(pErrorCode) then
      -- no network: what was kept is shown, and the user is who they were
      npShow
      if sUser is empty then
         npSay pErrorMessage, "bad"
      else
         npSay "No network. Showing the notes of your last sync.", "wait"
      end if
      exit npWhoArrived
   end if
   if pErrorCode is not empty then
      -- the server no longer knows the token (signed out elsewhere, a
      -- new password, or it ran out): sign in again; what waits, waits
      put empty into sUser
      put empty into sNotes
      remoteSetSignInToken empty
      npKeep
      npShow
      npSay "Sign in to see your notes.", "wait"
      exit npWhoArrived
   end if
   put pValue["user"] into sUser
   npKeep
   npShow
   npSync
end npWhoArrived

command npSignIn pMake
   local tName, tPassword
   put word 1 to -1 of field "name" of me into tName
   put field "password" of me into tPassword
   put empty into field "password" of me
   if tName is empty or tPassword is empty then
      npSay "Type a name and a password.", "bad"
      exit npSignIn
   end if
   npSay "Signing in...", "wait"
   npUse
   if pMake is true then
      remoteCallAsync "signUp", "npSignedIn", the long id of me, tName, tPassword
   else
      remoteCallAsync "signIn", "npSignedIn", the long id of me, tName, tPassword
   end if
end npSignIn

on npSignedIn pId, pValue, pErrorCode, pErrorMessage
   if pErrorCode is not empty then
      npSay pErrorMessage, "bad"
      exit npSignedIn
   end if
   npUse
   remoteCallAsync "whoAmI", "npWhoArrived", the long id of me
end npSignedIn

command npSignOut
   npUse
   remoteCallAsync "signOut", "npSignedOut", the long id of me
end npSignOut

on npSignedOut pId, pValue, pErrorCode, pErrorMessage
   -- (with no network the server keeps the token until it runs out; this
   -- device forgets it now either way)
   put empty into sUser
   put empty into sNotes
   npUse
   remoteSetSignInToken empty
   npKeep
   npShow
   npSay "Signed out.", "good"
end npSignedOut

----------------------------------------------------------------------
-- The notes

-- Sync: the notes that wait are sent, oldest first and one at a time,
-- and then the list is fetched.
command npSync
   if sUser is empty then
      npSay "Sign in to sync.", "bad"
      exit npSync
   end if
   if sSending is true then exit npSync
   npSay "Syncing...", "wait"
   npSendNext
end npSync

private command npSendNext
   npUse
   if sWaiting is empty then
      put false into sSending
      remoteCallAsync "notes", "npNotesArrived", the long id of me
      exit npSendNext
   end if
   put true into sSending
   remoteCallAsync "addNote", "npWaitingSent", the long id of me, textDecode(urlDecode(line 1 of sWaiting), "UTF-8")
end npSendNext

on npWaitingSent pId, pValue, pErrorCode, pErrorMessage
   if npNoNetwork(pErrorCode) then
      -- still no network: it waits where it is
      put false into sSending
      npShow
      npSay "No network. Your" && npCount(the number of lines of sWaiting, "note") && "will be sent at the next sync.", "wait"
      exit npWaitingSent
   end if
   if pErrorCode is "sign_in" then
      put false into sSending
      npWhoArrived pId, empty, pErrorCode, pErrorMessage
      exit npWaitingSent
   end if
   -- the server answered: taken, or refused for good (too long, or the
   -- most notes a user may keep). Either way it waits no longer.
   delete line 1 of sWaiting
   if pErrorCode is empty then
      npTakeNotes pValue
   else
      npSay "A waiting note was not taken:" && pErrorMessage, "bad"
   end if
   npKeep
   npSendNext
end npWaitingSent

on npNotesArrived pId, pValue, pErrorCode, pErrorMessage
   if pErrorCode is not empty then
      npShow
      if npNoNetwork(pErrorCode) then
         npSay "No network. Showing the notes of your last sync.", "wait"
      else if pErrorCode is "sign_in" then
         npWhoArrived pId, empty, pErrorCode, pErrorMessage
      else
         npSay pErrorMessage, "bad"
      end if
      exit npNotesArrived
   end if
   npTakeNotes pValue
   npKeep
   npShow
   if the textColor of field "status" of me is not kBad then npSay "Up to date.", "good"
end npNotesArrived

-- The server's list (an array by number, newest first, or empty).
private command npTakeNotes pList
   if pList is an array then
      put pList into sNotes
   else
      put empty into sNotes
   end if
end npTakeNotes

command npAdd
   local tText
   put word 1 to -1 of field "text" of me into tText
   if tText is empty then
      npSay "Write something first.", "bad"
      exit npAdd
   end if
   if the number of chars of tText > 2000 then
      npSay "A note is 2000 characters at most.", "bad"
      exit npAdd
   end if
   if the number of lines of sWaiting >= kMostWaiting then
      npSay "Too many notes are waiting. Sync first.", "bad"
      exit npAdd
   end if
   -- every new note waits first, and Sync sends it: with a network that
   -- is at once, and with none the note is safe in the app
   put urlEncode(textEncode(tText, "UTF-8")) & return after sWaiting
   put empty into field "text" of me
   npKeep
   npShow
   npSync
end npAdd

command npDelete
   local tLine, tId
   put the hilitedLine of field "notes" of me into tLine
   if tLine is not an integer or tLine < 1 then
      npSay "Choose a note to delete.", "bad"
      exit npDelete
   end if
   put sIds[tLine] into tId
   if tId is empty then
      -- a note that waits is only here: it is taken out of the queue
      -- (the waiting notes are listed first, in the order they were
      -- written: line n of the list is line n of the queue)
      delete line tLine of sWaiting
      npKeep
      npShow
      npSay "Deleted.", "good"
      exit npDelete
   end if
   npSay "Deleting...", "wait"
   npUse
   remoteCallAsync "deleteNote", "npNotesArrived", the long id of me, tId
end npDelete

----------------------------------------------------------------------
-- What the window shows

private function npCount pNumber, pWord
   if pNumber is 1 then return "1" && pWord
   return pNumber && pWord & "s"
end npCount

private command npSay pText, pKind
   put pText into field "status" of me
   switch pKind
      case "good"
         set the textColor of field "status" of me to kGood
         break
      case "bad"
         set the textColor of field "status" of me to kBad
         break
      default
         set the textColor of field "status" of me to kMuted
   end switch
end npSay

private command npShow
   local tList, tLine, tIndex, tText, tIn
   put sUser is not empty into tIn
   repeat for each item tName in "nameLabel,name,passwordLabel,password,signIn,signUp,serverLabel,server,connect"
      set the visible of control tName of me to not tIn
   end repeat
   repeat for each item tName in "who,signOut,textLabel,text,add,notes,delete,sync"
      set the visible of control tName of me to tIn
   end repeat
   put empty into sIds
   if not tIn then
      put empty into field "notes" of me
      exit npShow
   end if
   put sUser & "  -  " & npCount(the number of elements of sNotes, "note") into field "who" of me
   if sWaiting is not empty then put ", " & the number of lines of sWaiting && "waiting" after field "who" of me
   put 0 into tLine
   repeat for each line tText in sWaiting
      add 1 to tLine
      put "(waiting) " & npOneLine(textDecode(urlDecode(tText), "UTF-8")) & return after tList
      put empty into sIds[tLine]
   end repeat
   repeat with tIndex = 1 to the number of elements of sNotes
      add 1 to tLine
      put npOneLine(sNotes[tIndex]["text"]) & return after tList
      put sNotes[tIndex]["id"] into sIds[tLine]
   end repeat
   delete the last char of tList
   put tList into field "notes" of me
end npShow

private function npOneLine pText
   replace return with " / " in pText
   replace tab with space in pText
   return pText
end npOneLine

on mouseUp
   if word 1 of the target is not "button" then pass mouseUp
   switch the short name of the target
      case "signIn"
         npSignIn false
         break
      case "signUp"
         npSignIn true
         break
      case "signOut"
         npSignOut
         break
      case "connect"
         npConnect
         break
      case "add"
         npAdd
         break
      case "delete"
         npDelete
         break
      case "sync"
         npSync
         break
      default
         pass mouseUp
   end switch
end mouseUp

-- The window: the shape of a phone on a desktop, the whole screen on a
-- phone. Built once, by the script; no control is saved with the file.
command npBuild
   local tWide, tHigh, tLeft, tInner, tTop
   if there is a field "status" of me then exit npBuild
   if the environment is "mobile" then
      put the width of this card of me into tWide
      put the height of this card of me into tHigh
   else
      put 360 into tWide
      put 640 into tHigh
      set the width of me to tWide
      set the height of me to tHigh
      set the resizable of me to false
   end if
   set the title of me to "Notes Pocket"
   set the backgroundColor of me to kPaper
   set the textColor of me to kInk
   put 16 into tLeft
   put tWide - 32 into tInner
   set the defaultStack to the short name of me
   lock screen
   npLabel "title", "Notes", tLeft, 14, tInner
   set the textStyle of field "title" to "bold"
   set the textSize of field "title" to 20
   set the height of field "title" to 30
   npLabel "status", empty, tLeft, 46, tInner
   set the dontWrap of field "status" to false
   set the height of field "status" to 40

   -- signed out
   put 96 into tTop
   npLabel "nameLabel", "Name", tLeft, tTop, tInner
   npField "name", empty, tLeft, tTop + 22, tInner
   npLabel "passwordLabel", "Password", tLeft, tTop + 62, tInner
   npField "password", empty, tLeft, tTop + 84, tInner
   -- (the engine shows dots for what is typed here, and keeps the text)
   try
      set the passwordMode of field "password" to true
   catch tError
   end try
   npButton "signIn", "Sign in", tLeft, tTop + 130, (tInner - 8) div 2
   npPrimary "signIn"
   npButton "signUp", "Create an account", tLeft + (tInner - 8) div 2 + 8, tTop + 130, (tInner - 8) div 2
   npLabel "serverLabel", "Server", tLeft, tHigh - 96, tInner
   npField "server", kDefaultServer, tLeft, tHigh - 74, tInner - 92
   npButton "connect", "Connect", tLeft + tInner - 84, tHigh - 76, 84

   -- signed in
   npLabel "who", empty, tLeft, 92, tInner - 92
   npButton "signOut", "Sign out", tLeft + tInner - 84, 88, 84
   npLabel "textLabel", "A new note", tLeft, 126, tInner
   npField "text", empty, tLeft, 148, tInner
   set the dontWrap of field "text" to false
   set the height of field "text" to 64
   set the top of field "text" to 148
   npButton "add", "Add the note", tLeft, 220, tInner
   npPrimary "add"
   npField "notes", empty, tLeft, 262, tInner
   set the rect of field "notes" to tLeft, 262, tLeft + tInner, tHigh - 60
   set the lockText of field "notes" to true
   set the listBehavior of field "notes" to true
   set the vScrollbar of field "notes" to true
   set the dontWrap of field "notes" to true
   npButton "delete", "Delete", tLeft, tHigh - 48, (tInner - 8) div 2
   npButton "sync", "Sync", tLeft + (tInner - 8) div 2 + 8, tHigh - 48, (tInner - 8) div 2

   -- (the token read from the kept file, until the library is connected)
   npField "keptToken", empty, 0, 0, 10
   set the visible of field "keptToken" to false
   unlock screen
end npBuild

private command npLabel pName, pText, pLeft, pTop, pWidth
   create field pName
   set the opaque of it to false
   set the showBorder of it to false
   set the lockText of it to true
   set the traversalOn of it to false
   set the dontWrap of it to true
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 22
   put pText into field pName
end npLabel

private command npField pName, pText, pLeft, pTop, pWidth
   create field pName
   set the dontWrap of it to true
   set the threeD of it to false
   set the borderWidth of it to 1
   set the margins of it to 8
   set the backgroundColor of it to kCard
   set the borderColor of it to kLine
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 32
   put pText into field pName
end npField

private command npButton pName, pLabel, pLeft, pTop, pWidth
   create button pName
   set the label of it to pLabel
   set the rect of it to pLeft, pTop, pLeft + pWidth, pTop + 36
end npButton

private command npPrimary pName
   set the opaque of button pName of me to true
   set the backgroundColor of button pName of me to kAccent
   set the textColor of button pName of me to kOnAccent
   set the textStyle of button pName of me to "bold"
end npPrimary
