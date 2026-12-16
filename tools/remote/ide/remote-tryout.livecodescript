script "BeyondRemoteTryOut"
-- Beyond Remote: Try Out (EXPERIMENTAL).
--
-- Runs a deployment on this computer and calls its handlers, before it
-- goes to a server. Open it from the Deploy to Server window (Try it
-- here...) or with File > Open Stack. It asks for:
--
--    the deployment   a folder Deploy wrote (site/remote.lc in it)
--    the server engine  the oxt-beyond-server of an OXT-Beyond Server
--                       zip (livecode-community-server in a zip from
--                       before that name), which runs the page as a
--                       web server's engine does
--
-- Start runs the kit's own try-out server (python3 remote_kit.py serve,
-- from the kit this file sits in) on a free port of 127.0.0.1: nothing
-- but this computer can reach it. Stop, or closing the window, ends it.
-- What the server and the engine say is shown in the window's log.
--
-- Call sends a call to the try-out server, as a stack of yours would
-- with the client library: the handler's name and its parameters,
-- separated by commas (or a JSON list, such as ["Hello, there", 250],
-- for a parameter with a comma in it). The answer, or the error, is
-- shown below; a list or a dictionary is laid out a value a line.
-- Recent calls holds the last calls made, to make again, and can copy
-- the last one as a line of script for a stack of yours.
--
-- The handlers below (brt...) work without the window too:
--
--    brtSetUp pDeployment, pKit      names the deployment and the kit
--    brtStart / brtStop              the try-out server
--    brtUrl()                        its page's address, while it runs
--    brtCall pHandler, pParams       a call from the window's fields
--    brtSetPython pCommand           how to start Python (a test's own)
--    brtRecent()                     the calls made, the last first
--    brtScriptLine(pHandler, pParams)  the call as a line of script
--    brtPretty(pJSON)                JSON laid out a value a line
--    brtUsers                        opens the Users window on the
--                                    deployment: accounts and roles
--
-- This file is part of OXT-Beyond, under the GNU General Public License
-- version 3.

constant kWindowWidth = 620
constant kWindowHeight = 600
constant kConnection = "BeyondRemoteTryOut"
-- the most lines of the log kept
constant kLogLines = 300

local sProcess   -- the command line of the try-out server, while it runs
local sUrl       -- the address of its page, once it said it
local sPython    -- how to start Python, when a script said
local sAsked     -- the id of the call whose answer is waited for
local sAskedAt   -- when it was sent (the milliseconds)
local sUnchanged
local sRecent    -- the calls made, a line each, the last first: the
                 -- handler, a tab and the parameters as typed
constant kRecentMost = 12
constant kCopyItem = "Copy the last call as a line of script"

on preOpenStack
   if the number of controls of me is 0 then brtBuild
end preOpenStack

on openStack
   if the short name of the owner of the target is not the short name of me then pass openStack
   try
      put not revIDEStackIsEdited(the short name of me) into sUnchanged
   catch tError
      put false into sUnchanged
   end try
   show me
   if the left of me < 0 or the top of me < 0 then set the loc of me to the screenLoc
   if field "engine" of me is empty then
      try
         put revIDEGetPreference("BeyondRemoteServerEngine") into field "engine" of me
      catch tError
      end try
   end if
   if the environment is "development" and the tool is not "browse tool" and the mode of me < 3 and field "status" of me is empty then
      brtSay "Choose Run in the Tools palette to use the buttons of this window."
   end if
   brtNotChanged
   pass openStack
end openStack

on openField
   brtNotChanged
   pass openField
end openField

on closeStack
   if the short name of the owner of the target is not the short name of me then pass closeStack
   brtStop
   pass closeStack
end closeStack

private command brtNotChanged
   if sUnchanged is not true then exit brtNotChanged
   try
      revIDESetUnedited the short name of me
   catch tError
   end try
end brtNotChanged

----------------------------------------------------------------------
-- The window

command brtBuild
   local tTop
   set the defaultStack to the short name of me
   lock screen
   set the title of me to "Beyond Remote: Try Out"
   set the width of me to kWindowWidth
   set the height of me to kWindowHeight
   set the resizable of me to false

   put 16 into tTop
   brtRow "Deployment (a folder Deploy wrote)", "deployment", tTop
   add 34 to tTop
   brtRow "Server engine", "engine", tTop
   add 34 to tTop
   brtRow "Kit folder", "kit", tTop
   add 40 to tTop

   create button "start"
   set the label of button "start" to "Start"
   set the rect of button "start" to 16, tTop, 116, tTop + 26
   create button "browse"
   set the label of button "browse" to "Open in browser"
   set the rect of button "browse" to 124, tTop, 254, tTop + 26
   set the enabled of button "browse" to false
   create button "users"
   set the label of button "users" to "Users..."
   set the rect of button "users" to 262, tTop, 352, tTop + 26
   set the toolTip of button "users" to "The accounts and roles of this deployment, to sign in with"
   create field "where"
   brtLabel "where", "Not running."
   set the rect of field "where" to 360, tTop + 3, kWindowWidth - 16, tTop + 25
   set the dontWrap of field "where" to true
   add 40 to tTop

   create field "callLabel"
   set the rect of field "callLabel" to 16, tTop, 80, tTop + 22
   brtLabel "callLabel", "Call"
   create field "handler"
   set the rect of field "handler" to 84, tTop, 244, tTop + 22
   set the dontWrap of field "handler" to true
   create field "paramsLabel"
   set the rect of field "paramsLabel" to 250, tTop, 290, tTop + 22
   brtLabel "paramsLabel", "with"
   create field "params"
   set the rect of field "params" to 294, tTop, kWindowWidth - 106, tTop + 22
   set the dontWrap of field "params" to true
   create button "call"
   set the label of button "call" to "Call"
   set the rect of button "call" to kWindowWidth - 100, tTop, kWindowWidth - 16, tTop + 24
   set the enabled of button "call" to false
   add 30 to tTop
   create field "hint"
   brtLabel "hint", "The handler's name, and its parameters separated by commas. For a parameter with a comma in it, give a JSON list instead, such as [" & quote & "Hello, there" & quote & ", 250]."
   set the textSize of field "hint" to 11
   set the dontWrap of field "hint" to false
   set the rect of field "hint" to 84, tTop, kWindowWidth - 136, tTop + 52
   -- a button that looks like one, and the menu it pops up
   create button "recent"
   set the label of button "recent" to "Recent calls..."
   set the rect of button "recent" to kWindowWidth - 128, tTop + 2, kWindowWidth - 16, tTop + 26
   set the toolTip of button "recent" to "Make a call again, or copy it as a line of script"
   create button "recentMenu"
   set the style of button "recentMenu" to "menu"
   set the menuMode of button "recentMenu" to "popup"
   set the visible of button "recentMenu" to false
   brtShowRecent
   add 56 to tTop

   create field "answer"
   set the rect of field "answer" to 16, tTop, kWindowWidth - 16, tTop + 126
   set the lockText of field "answer" to true
   set the vScrollbar of field "answer" to true
   set the traversalOn of field "answer" to true
   add 136 to tTop

   create field "logLabel"
   set the rect of field "logLabel" to 16, tTop, kWindowWidth - 16, tTop + 20
   brtLabel "logLabel", "What the server and the engine said:"
   add 22 to tTop
   create field "log"
   set the rect of field "log" to 16, tTop, kWindowWidth - 16, kWindowHeight - 44
   set the lockText of field "log" to true
   set the vScrollbar of field "log" to true
   set the dontWrap of field "log" to true
   set the textSize of field "log" to 11

   create field "status"
   set the rect of field "status" to 16, kWindowHeight - 38, kWindowWidth - 16, kWindowHeight - 10
   brtLabel "status", empty
   put brtOwnKit() into field "kit"
   unlock screen
end brtBuild

private command brtLabel pField, pText
   set the lockText of field pField to true
   set the traversalOn of field pField to false
   set the showBorder of field pField to false
   set the opaque of field pField to false
   put pText into field pField
end brtLabel

private command brtRow pLabel, pName, pTop
   create field (pName & "Label")
   set the rect of field (pName & "Label") to 16, pTop, 250, pTop + 22
   brtLabel pName & "Label", pLabel
   create field pName
   set the rect of field pName to 252, pTop, kWindowWidth - 106, pTop + 22
   set the dontWrap of field pName to true
   create button (pName & "Choose")
   set the label of button (pName & "Choose") to "Choose..."
   set the rect of button (pName & "Choose") to kWindowWidth - 100, pTop, kWindowWidth - 16, pTop + 22
end brtRow

private command brtSay pText
   put pText into field "status" of me
end brtSay

-- The kit this stack's file sits in (kit/ide/remote-tryout.livecodescript),
-- or empty. pFile is for the test: another place the file could be.
function brtOwnKit pFile
   local tFolder
   put pFile into tFolder
   if tFolder is empty then put the effective filename of me into tFolder
   replace "\" with "/" in tFolder
   set the itemDelimiter to "/"
   if the number of items of tFolder < 3 or item -2 of tFolder is not "ide" then return empty
   delete item -2 to -1 of tFolder
   if there is a file (tFolder & "/remote_kit.py") then return tFolder
   return empty
end brtOwnKit

-- Names the deployment and, when given, the kit (the Deploy to Server
-- window opens this one with what it wrote).
command brtSetUp pDeployment, pKit
   set the defaultStack to the short name of me
   if the number of controls of me is 0 then brtBuild
   put pDeployment into field "deployment" of me
   if pKit is not empty then put pKit into field "kit" of me
end brtSetUp

command brtSetPython pCommand
   put pCommand into sPython
end brtSetPython

on mouseUp
   local tName
   if word 1 of the name of the target is not "button" then pass mouseUp
   if the long id of the target is not the long id of button (the short name of the target) of me then pass mouseUp
   put the short name of the target into tName
   switch tName
      case "deploymentChoose"
         answer folder "A folder Deploy to Server wrote:"
         if it is not empty then put it into field "deployment" of me
         break
      case "engineChoose"
         answer file "The server engine (oxt-beyond-server, from an OXT-Beyond Server zip):"
         if it is not empty then put it into field "engine" of me
         break
      case "kitChoose"
         answer folder "The kit folder (it has remote_kit.py):"
         if it is not empty then put it into field "kit" of me
         break
      case "start"
         if sProcess is empty then
            brtStart
         else
            brtStop
         end if
         break
      case "browse"
         if sUrl is not empty then launch url sUrl
         break
      case "users"
         brtUsers
         break
      case "recent"
         popup button "recentMenu" of me at the bottomLeft of button "recent" of me
         break
      case "call"
         brtCall word 1 to -1 of line 1 of field "handler" of me, line 1 of field "params" of me
         break
      default
         pass mouseUp
   end switch
end mouseUp

-- Recent calls: one to make again, or the last as a line of script.
on menuPick pItem
   local tLine
   if the short name of the target is not "recentMenu" then pass menuPick
   if the long id of the target is not the long id of button "recentMenu" of me then pass menuPick
   if pItem is kCopyItem then
      brtCopyLast
      exit menuPick
   end if
   put the menuHistory of button "recentMenu" of me into tLine
   if line tLine of brtRecentMenu(false) is not pItem then put lineOffset(pItem, brtRecentMenu(false)) into tLine
   if tLine > 0 and line tLine of brtRecentMenu(false) is pItem then brtUseRecent tLine
end menuPick

on returnInField
   if not brtReturnCalls() then pass returnInField
end returnInField

on enterInField
   if not brtReturnCalls() then pass enterInField
end enterInField

private function brtReturnCalls
   if word 1 of the target is not "field" then return false
   if the short name of the target is not among the items of "handler,params" then return false
   if sUrl is empty then return false
   brtCall word 1 to -1 of line 1 of field "handler" of me, line 1 of field "params" of me
   return true
end brtReturnCalls

----------------------------------------------------------------------
-- The try-out server

-- How Python is started here: python3, or on Windows the py launcher
-- when there is one.
private function brtPython
   local tSaid
   if sPython is not empty then return sPython
   if the platform is not "win32" then return "python3"
   set the hideConsoleWindows to true
   put shell("py -3 --version") into tSaid
   if tSaid contains "Python 3" then return "py -3"
   return "python"
end brtPython

-- The address of the try-out server's page while it runs, or empty.
function brtUrl
   if sUrl is empty then return empty
   return sUrl & "remote.lc"
end brtUrl

-- Starts the kit's try-out server on the deployment. The result is empty,
-- or says what is wrong.
command brtStart
   local tDeployment, tEngine, tKit, tCommand, tLine, tUntil
   set the defaultStack to the short name of me
   if sProcess is not empty then return empty
   put line 1 of field "deployment" of me into tDeployment
   put line 1 of field "engine" of me into tEngine
   put line 1 of field "kit" of me into tKit
   if tDeployment is empty or there is no file (tDeployment & "/site/remote.lc") then
      return brtRefuse("There is no deployment at" && tDeployment & ": choose a folder Deploy wrote (it has site/remote.lc).")
   end if
   if tEngine is empty or there is no file tEngine then
      return brtRefuse("Choose the server engine: oxt-beyond-server, from an OXT-Beyond Server zip for this computer.")
   end if
   if tKit is empty or there is no file (tKit & "/remote_kit.py") then
      return brtRefuse("Choose the kit folder: the one with remote_kit.py in it.")
   end if
   -- (each path in quotes: a folder name may have spaces)
   put brtPython() && "-u" && brtQuoted(tKit & "/remote_kit.py") && "serve --kit" && brtQuoted(tDeployment) into tCommand
   put space & "--engine" && brtQuoted(tEngine) && "--port 0" after tCommand
   open process tCommand for text read
   if the result is not empty then
      return brtRefuse("The try-out server could not be started (" & the result & "). It needs Python 3: python.org has it.")
   end if
   put tCommand into sProcess
   put empty into field "log" of me
   -- its first line is the address it serves at
   put the milliseconds + 10000 into tUntil
   repeat while the milliseconds < tUntil
      read from process sProcess until return in 200 milliseconds
      put it into tLine
      -- (the server's own words for a terminal: here Stop ends it)
      replace "(Ctrl+C stops it)" with empty in tLine
      if tLine is not empty then brtLog tLine
      if word 1 of tLine begins with "http://127.0.0.1:" then
         put word 1 of tLine into sUrl
         exit repeat
      end if
      if sProcess is not among the lines of the openProcesses then exit repeat
   end repeat
   if sUrl is empty then
      brtStop
      return brtRefuse("The try-out server did not start: its log says why. It needs Python 3 (python.org).")
   end if
   try
      revIDESetPreference "BeyondRemoteServerEngine", tEngine
   catch tError
   end try
   set the label of button "start" of me to "Stop"
   set the enabled of button "browse" of me to (there is a file (tDeployment & "/site/index.html"))
   set the enabled of button "call" of me to true
   put "Running at" && sUrl into field "where" of me
   brtSay "The try-out server is running, for this computer only. Call a handler above."
   brtConnect
   send "brtPoll" to me in 300 milliseconds
   return empty
end brtStart

private function brtRefuse pWhy
   brtSay pWhy
   return pWhy
end brtRefuse

private function brtQuoted pPath
   if the platform is "win32" then replace "/" with "\" in pPath
   return quote & pPath & quote
end brtQuoted

-- Ends the try-out server.
command brtStop
   if sProcess is empty then exit brtStop
   if sProcess is among the lines of the openProcesses then
      kill process sProcess
      close process sProcess
   end if
   put empty into sProcess
   put empty into sUrl
   put empty into sAsked
   try
      remoteDisconnect kConnection
   catch tError
   end try
   if there is a button "start" of me then
      set the label of button "start" of me to "Start"
      set the enabled of button "browse" of me to false
      set the enabled of button "call" of me to false
      put "Not running." into field "where" of me
      brtSay "The try-out server is stopped."
   end if
end brtStop

-- What the server said since the last look, into the log; a server that
-- ended by itself is said to have.
on brtPoll
   if sProcess is empty then exit brtPoll
   if sProcess is not among the lines of the openProcesses then
      brtLog "(the try-out server ended)"
      put empty into sProcess
      brtStop
      exit brtPoll
   end if
   read from process sProcess until empty
   if it is not empty then brtLog it
   send "brtPoll" to me in 300 milliseconds
end brtPoll

private command brtLog pText
   local tLog
   if there is no field "log" of me then exit brtLog
   put field "log" of me into tLog
   if tLog is not empty and the last char of tLog is not return then put return after tLog
   put pText after tLog
   if the number of lines of tLog > kLogLines then delete line 1 to (the number of lines of tLog - kLogLines) of tLog
   put tLog into field "log" of me
   set the vScroll of field "log" of me to the formattedHeight of field "log" of me
end brtLog

----------------------------------------------------------------------
-- A call

-- The client library and JSON Codec, from the kit unless in use already.
private command brtLoadLibraries
   local tKit, tHave
   put line 1 of field "kit" of me into tKit
   try
      get jsonEncode("x")
      put true into tHave
   catch tError
      put false into tHave
   end try
   if not tHave then start using stack (tKit & "/client/jsoncodec.livecodescript")
   try
      get remotePending()
      put true into tHave
   catch tError
      put false into tHave
   end try
   if not tHave then start using stack (tKit & "/client/beyond-remote-client.livecodescript")
end brtLoadLibraries

private command brtConnect
   try
      brtLoadLibraries
      remoteConnect brtUrl(), "cookie", kConnection
   catch tError
      brtSay "The client library could not be loaded from the kit:" && line 1 of tError
   end try
end brtConnect

private command brtUseConnection
   try
      if kConnection is among the lines of remoteConnections() then remoteUseConnection kConnection
   catch tError
   end try
end brtUseConnection

-- The parameters typed: a JSON list, or texts separated by commas.
function brtParams pText
   local tParams, tItem, tCount
   put word 1 to -1 of pText into pText
   if char 1 of pText is "[" then
      put jsonDecode(pText) into tParams
      if tParams is not an array and tParams is not empty then throw "not a list"
      return tParams
   end if
   put 0 into tCount
   if pText is empty then return empty
   repeat for each item tItem in pText
      add 1 to tCount
      put word 1 to -1 of tItem into tParams[tCount]
   end repeat
   return tParams
end brtParams

-- The Users window, beside this one's file, or empty.
function brtUsersFile
   local tFile
   put the effective filename of me into tFile
   set the itemDelimiter to "/"
   put "remote-users.livecodescript" into item -1 of tFile
   if there is a file tFile then return tFile
   return empty
end brtUsersFile

-- Opens the Users window on the deployment named here: its accounts and
-- roles, to sign in with when its handlers are called.
command brtUsers
   local tFile
   set the defaultStack to the short name of me
   put brtUsersFile() into tFile
   if tFile is empty then
      brtSay "The Users window (remote-users.livecodescript) is not beside this one."
      exit brtUsers
   end if
   -- (modeless as this one is, when it is: opened by the Deploy window
   -- that File > Deploy to Server opens)
   if the mode of me is 3 then
      modeless stack tFile
   else
      go stack tFile
   end if
   dispatch "bruSetUp" to stack "BeyondRemoteUsers" with line 1 of field "deployment" of me
end brtUsers

-- The calls made, a line each, the last first: the handler, a tab and
-- the parameters as they were typed.
function brtRecent
   return sRecent
end brtRecent

-- Puts the call made pLine calls ago (1, the last) into the fields, to
-- be made again with Call.
command brtUseRecent pLine
   local tLine
   set the itemDelimiter to tab
   put line pLine of sRecent into tLine
   if tLine is empty then exit brtUseRecent
   put item 1 of tLine into field "handler" of me
   put item 2 to -1 of tLine into field "params" of me
   brtSay empty
end brtUseRecent

-- What the menu lists: a line a call, as it would be written (with
-- pEscaped, as a menu button's text has it).
private function brtRecentMenu pEscaped
   local tLine, tText
   set the itemDelimiter to tab
   repeat for each line tLine in sRecent
      put item 1 of tLine & "(" & item 2 to -1 of tLine & ")" & return after tText
   end repeat
   delete the last char of tText
   -- (a menu takes / and & for its own: doubled, they are shown)
   if pEscaped is not false then
      replace "/" with "//" in tText
      replace "&" with "&&" in tText
   end if
   return tText
end brtRecentMenu

private command brtShowRecent
   local tText
   put brtRecentMenu(true) into tText
   if tText is empty then
      put "(no calls yet)" into tText
      put return & "(" & kCopyItem after tText
   else
      put return & "-" & return & kCopyItem after tText
   end if
   set the text of button "recentMenu" of me to tText
end brtShowRecent

private command brtRemember pHandler, pParams
   local tLine, tAt
   put pHandler & tab & word 1 to -1 of pParams into tLine
   put lineOffset(tLine, sRecent) into tAt
   -- (lineOffset finds a line that holds it: only the same line counts)
   if tAt > 0 and line tAt of sRecent is tLine then delete line tAt of sRecent
   if sRecent is empty then
      put tLine into sRecent
   else
      put tLine & return before sRecent
   end if
   if the number of lines of sRecent > kRecentMost then delete line (kRecentMost + 1) to -1 of sRecent
   brtShowRecent
end brtRemember

-- The last call, put on the clipboard as a line of script.
command brtCopyLast
   local tLine, tScript
   set the itemDelimiter to tab
   put line 1 of sRecent into tLine
   if tLine is empty then exit brtCopyLast
   put brtScriptLine(item 1 of tLine, item 2 to -1 of tLine) into tScript
   if tScript is empty then
      brtSay "A parameter that is a list or a dictionary is not written as a line of script: build it in your script."
      exit brtCopyLast
   end if
   set the clipboardData["text"] to tScript
   brtSay "Copied:" && tScript
end brtCopyLast

-- The call of pHandler with the parameters typed (pParams), as a line
-- of script that makes it with the client library; empty when a
-- parameter is a list or a dictionary.
function brtScriptLine pHandler, pParams
   local tParams, tCount, p, tText, tValue
   try
      put brtParams(pParams) into tParams
   catch tError
      return empty
   end try
   put the number of elements of tParams into tCount
   put "put remoteCall(" & quote & pHandler & quote into tText
   repeat with p = 1 to tCount
      put tParams[p] into tValue
      if tValue is an array then return empty
      put comma & space & brtLiteral(tValue) after tText
   end repeat
   put ") into tAnswer" after tText
   return tText
end brtScriptLine

-- A value as it is written in a script: a number as it is, true and
-- false as they are, anything else in quotes.
private function brtLiteral pValue
   if matchText(pValue, "^-?[0-9]+(\.[0-9]+)?\z") then return pValue
   if pValue is "true" or pValue is "false" then return pValue
   if pValue is empty then return "empty"
   if pValue contains quote or pValue contains return or pValue contains tab then
      replace quote with quote & " & quote & " & quote in pValue
      replace return with quote & " & return & " & quote in pValue
      replace tab with quote & " & tab & " & quote in pValue
   end if
   return quote & pValue & quote
end brtLiteral

-- JSON laid out a value a line, each list and dictionary indented
-- under the one that holds it. Texts are left as they are.
function brtPretty pJSON
   local tOut, tDepth, tInText, tEscaped, tChar, tNext, tIndent, i, tLength
   put 0 into tDepth
   put false into tInText
   put false into tEscaped
   put the number of chars of pJSON into tLength
   repeat with i = 1 to tLength
      put char i of pJSON into tChar
      if tInText then
         put tChar after tOut
         if tEscaped then
            put false into tEscaped
         else if tChar is "\" then
            put true into tEscaped
         else if tChar is quote then
            put false into tInText
         end if
         next repeat
      end if
      switch tChar
         case quote
            put true into tInText
            put tChar after tOut
            break
         case "{"
         case "["
            put char i + 1 of pJSON into tNext
            if (tChar is "{" and tNext is "}") or (tChar is "[" and tNext is "]") then
               put tChar & tNext after tOut
               add 1 to i
            else
               add 1 to tDepth
               put tChar & return & brtIndent(tDepth) after tOut
            end if
            break
         case "}"
         case "]"
            subtract 1 from tDepth
            put return & brtIndent(tDepth) & tChar after tOut
            break
         case comma
            put comma & return & brtIndent(tDepth) after tOut
            break
         case ":"
            put ": " after tOut
            break
         case space
         case tab
         case return
            break
         default
            put tChar after tOut
      end switch
   end repeat
   return tOut
end brtPretty

private function brtIndent pDepth
   local tText
   repeat pDepth times
      put "  " after tText
   end repeat
   return tText
end brtIndent

-- Calls pHandler on the try-out server with the parameters typed; the
-- answer is shown when it comes.
command brtCall pHandler, pParams
   local tParams, tCount, p
   set the defaultStack to the short name of me
   if sUrl is empty then return brtRefuse("Start the try-out server first.")
   if not matchText(pHandler, "^[A-Za-z][A-Za-z0-9_.]{0,63}\z") then
      return brtRefuse("Type the name of a handler to call.")
   end if
   try
      put brtParams(pParams) into tParams
   catch tError
      return brtRefuse("The parameters are texts separated by commas, or a JSON list.")
   end try
   put the number of elements of tParams into tCount
   if tCount > 8 then return brtRefuse("A call takes at most 8 parameters.")
   repeat with p = 1 to 8
      if p > tCount then put empty into tParams[p]
   end repeat
   brtUseConnection
   -- (one line a count: a call sends as many parameters as were typed)
   switch tCount
      case 0
         remoteCallAsync pHandler, "brtAnswered", the long id of me
         break
      case 1
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1]
         break
      case 2
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2]
         break
      case 3
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3]
         break
      case 4
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3], tParams[4]
         break
      case 5
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3], tParams[4], tParams[5]
         break
      case 6
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3], tParams[4], tParams[5], tParams[6]
         break
      case 7
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3], tParams[4], tParams[5], tParams[6], tParams[7]
         break
      default
         remoteCallAsync pHandler, "brtAnswered", the long id of me, tParams[1], tParams[2], tParams[3], tParams[4], tParams[5], tParams[6], tParams[7], tParams[8]
   end switch
   put the result into sAsked
   put the milliseconds into sAskedAt
   brtRemember pHandler, pParams
   put "Calling" && pHandler & "..." into field "answer" of me
   return empty
end brtCall

on brtAnswered pId, pValue, pError, pMessage
   local tText, tTook
   if pId is not sAsked then exit brtAnswered
   put empty into sAsked
   put the milliseconds - sAskedAt into tTook
   if pError is not empty then
      put "Refused:" && pError & return & pMessage into tText
   else if pValue is an array then
      put brtPretty(jsonEncode(pValue)) into tText
   else
      put pValue into tText
   end if
   put tText into field "answer" of me
   -- (the time below, so that the answer has the box to itself)
   if pError is not empty then
      brtSay "Refused, in" && tTook && "ms."
   else
      brtSay "Answered in" && tTook && "ms."
   end if
end brtAnswered

-- What the last answer showed (for a test).
function brtAnswer
   if sAsked is not empty then return empty
   return field "answer" of me
end brtAnswer
