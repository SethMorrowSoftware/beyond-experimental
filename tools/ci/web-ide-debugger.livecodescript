script "oxtwebidedebugger"
-- The Script Editor's debugger in the web IDE (tools/web-ide), run inside
-- the IDE in a web page by tools/ci/web_ide_tour.py --tour, which puts this
-- file into a copy of the site's ide.zip as a script library extension and
-- takes its lines (web-ide-tour.livecodescript says how).
--
-- It is a tour of its own because a paused script holds up the handler
-- that is running: the big tour is one long handler, in whose waits the
-- debugger would wait too, and the engine says that debugging has ended
-- (traceDone) only once no handler runs. So here every step is a message
-- sent in time, and nothing waits.
--
-- A button's handler stops at a breakpoint and is stepped with the keys a
-- Chromebook has (Ctrl+' over, Ctrl+; into) and with F10, with no click in
-- the Script Editor first: the editor must have the keyboard while a script
-- is paused. Stepping off the handler's end must put the editor back in
-- its editing mode: the web engine never said that debugging had ended, so
-- its step buttons stayed, and did nothing (a tester on a Chromebook,
-- 2026-12-23). Then the script runs again and stops at the breakpoint
-- again, and is stepped with 0.2.10's keys (Ctrl+O, Ctrl+I), out of
-- (Ctrl+Shift+;), run on (Ctrl+Shift+.) and stopped (Ctrl+Y) by key.
--
-- Two things made Ctrl+O open a file in 0.2.10 (jacque, on a Chromebook,
-- 2026-12-28), and both are here: the browser kept the function keys
-- alone as the Script Editor's shortcuts, saved by a version that had no
-- others (dbgSetUp saves them so before the editor opens), and the
-- keyboard was on the stack being debugged, after a click on it ("away").

/**
Title: Web IDE debugger (CI)
Author: OXT-Beyond contributors
Description:
The debugger in the web IDE, for its CI job (tools/ci/web_ide_tour.py
--tour). Only CI's copy of the site has it.
*/

constant kStack = "Web Debugger"
-- What is done, one after the other: "click" the button, press a "key",
-- take a "shot", click "away" from the editor, on the button's stack;
-- then "at" a line paused in the debugger, or "ended": the
-- editor back in its editing mode, and what the script put into
-- gWebDebugger; "clear" empties that
constant kPlan = "clear,click,at 3,shot paused,key F10,at 4,key Control+Quote,at 5,key Control+Semicolon,at 6,key F10,ended 3,shot ended,clear,click,at 3,key Control+o,at 4,key Control+i,at 5,key Control+Shift+Period,ended 3,clear,click,at 3,key Control+Shift+Semicolon,ended 3,clear,click,at 3,away,key Control+Quote,at 4,away,key Control+o,at 5,away,shot away,key Control+y,ended"

global gWebDebugger
local sStarted, sAct, sItem, sDeadline

on extensionInitialize
   if the target is not me then
      pass extensionInitialize
   end if
   if sStarted is not true and dbgJS("typeof window.oxtTour") is "object" then
      put true into sStarted
      send "dbgWhenStarted 0" to me in 1 second
   end if
end extensionInitialize

on dbgWhenStarted pTries
   local tLaunching
   put false into tLaunching
   if there is a stack "Home" then
      put the cREVLaunching of stack "Home" into tLaunching
   end if
   if (tLaunching is true or dbgJS("window.oxtTour.go") is not "true") and pTries < 600 then
      send "dbgWhenStarted" && pTries + 1 to me in 500 milliseconds
   else
      send "dbgSetUp" to me in 2 seconds
   end if
end dbgWhenStarted

on dbgSetUp
   put 0 into sAct
   put 0 into sItem
   dbgRecord "STARTED"
   dbgRecord "INFO version" && the version && the platform
   create stack kStack
   set the rect of stack kStack to "1000,420,1300,560"
   set the defaultStack to kStack
   create button "Run"
   set the rect of button "Run" of stack kStack to "20,20,140,56"
   set the script of button "Run" of stack kStack to "on mouseUp" & return & "global gWebDebugger" & return & \
         "put 1 into tNumber" & return & "add 2 to tNumber" & return & "put tNumber into gWebDebugger" & return & "end mouseUp"
   choose browse tool
   -- (what a browser kept from a web IDE before 0.2.10)
   revIDESetPreference "cScriptEditor,shortcuts,DebugStepOver", "f10"
   revIDESetPreference "cScriptEditor,shortcuts,DebugStepInto", "f11"
   revIDESetPreference "cScriptEditor,shortcuts,DebugStepOut", "shift f11"
   revIDESetPreference "cScriptEditor,shortcuts,DebugRun", "f5"
   revIDESetPreference "cScriptEditor,shortcuts,DebugStop", "shift f5"
   revIDEEditScriptOfObject the long id of button "Run" of stack kStack
   send "dbgBreakpoint" to me in 2 seconds
end dbgSetUp

on dbgBreakpoint
   local tButton
   put the long id of button "Run" of stack kStack into tButton
   revDebuggerAddBreakpoint tButton, 3
   revDebuggerActivateBreakpoint tButton, 3
   dbgRecord "INFO breakpoints" && dbgJoin(the breakpoints)
   go stack kStack
   send "dbgNext" to me in 1 second
end dbgBreakpoint

on dbgNext
   local tWhat
   add 1 to sItem
   put item sItem of kPlan into tWhat
   put the milliseconds + 8000 into sDeadline
   switch word 1 of tWhat
      case empty
         dbgFinish
         break
      case "clear"
         put empty into gWebDebugger
         send "dbgNext" to me in 500 milliseconds
         break
      case "click"
         set the defaultStack to kStack
         dbgAct "click" && item 1 of the globalLoc of the loc of button "Run" of stack kStack && \
               item 2 of the globalLoc of the loc of button "Run" of stack kStack
         break
      case "away"
         dbgAct "click" && (the left of stack kStack + 200) && (the top of stack kStack + 100)
         break
      case "key"
      case "shot"
         dbgAct tWhat
         break
      default
         send "dbgCheck" to me in 300 milliseconds
         break
   end switch
end dbgNext

-- Asks the page for an action, and goes on once it is done
command dbgAct pAction
   add 1 to sAct
   dbgRecord "ACT" && sAct && pAction
   send "dbgActed" to me in 100 milliseconds
end dbgAct

on dbgActed
   if dbgJS("window.oxtTour.done") >= sAct then
      send "dbgNext" to me in 200 milliseconds
   else if the milliseconds > sDeadline + 12000 then
      dbgFail "the page did not answer"
   else
      send "dbgActed" to me in 100 milliseconds
   end if
end dbgActed

-- Whether the editor is where the plan says, at most 8 seconds from when
-- it was asked
on dbgCheck
   local tWhat, tMode, tPaused, tIs
   put item sItem of kPlan into tWhat
   put dbgMode() into tMode
   put dbgPausedLine() into tPaused
   if word 1 of tWhat is "at" then
      put (tMode is "debug" and tPaused is word 2 of tWhat) into tIs
   else
      put (tMode is "edit" and tPaused is empty and gWebDebugger is word 2 of tWhat) into tIs
   end if
   if tIs then
      dbgRecord "STEP" && dbgName() && "ok"
      -- (the editor takes the keyboard a moment after it pauses)
      send "dbgNext" to me in 400 milliseconds
   else if the milliseconds > sDeadline then
      dbgFail "the editor's mode is" && quote & tMode & quote & ", the paused line" && quote & tPaused & quote & \
            ", gWebDebugger" && quote & gWebDebugger & quote
   else
      send "dbgCheck" to me in 200 milliseconds
   end if
end dbgCheck

function dbgName
   local tName
   put sItem & "-" & item sItem of kPlan into tName
   replace space with "-" in tName
   return tName
end dbgName

-- Ends the tour: what comes after a step that failed would fail too
command dbgFail pWhy
   dbgRecord "STEP" && dbgName() && "FAILED" && pWhy
   dbgFinish
end dbgFail

command dbgFinish
   dbgRecord "DONE"
end dbgFinish

-- The Script Editor's mode, "edit" or "debug"
function dbgMode
   local tStack
   repeat for each line tStack in the openStacks
      if tStack begins with "revNewScriptEditor" then
         send "revSEGetMode" to stack tStack
         return the result
      end if
   end repeat
   return "no script editor"
end dbgMode

-- The line of the button's handler that is about to run, or empty
function dbgPausedLine
   local tContext
   repeat for each line tContext in the executionContexts
      if tContext contains kStack and tContext contains ",mouseUp," then
         return word 1 of item 3 of tContext
      end if
   end repeat
   return empty
end dbgPausedLine

command dbgRecord pLine
   get dbgJS("window.oxtTour.record(" & dbgString(pLine) & ")")
end dbgRecord

function dbgJS pExpression
   do pExpression as "JavaScript"
   return the result
end dbgJS

function dbgString pText
   replace "\" with "\\" in pText
   replace "'" with "\'" in pText
   replace return with "\n" in pText
   replace numToChar(13) with "\r" in pText
   return "'" & pText & "'"
end dbgString

function dbgJoin pText
   replace return with " | " in pText
   return pText
end dbgJoin
