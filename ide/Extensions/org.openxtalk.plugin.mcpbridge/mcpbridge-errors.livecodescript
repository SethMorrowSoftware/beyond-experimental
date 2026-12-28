script "org.openxtalk.plugin.mcpbridge-errors"
-- OXT-Beyond: the xTalk MCP Bridge's error hook.
--
-- While the bridge is on, mcpbridge-tools.livecodescript inserts this
-- script into the front of the message path, so that it notes the errors
-- the IDE shows the user, for the ide_context tool. It is the xTalk
-- Assistant's hook (xtalkassistant-errors.livecodescript) under the
-- bridge's own name: the assistant takes its hook out when it is turned
-- off, while the bridge may still be on. An error reaches the IDE one of
-- two ways: with Script Debug Mode on (the IDE's default) the engine sends
-- traceError and the IDE's debugger opens the Script Editor at the line;
-- with it off, or where the debugger lets an error go, the engine sends
-- errorDialog and the IDE shows its error window. This script passes both
-- on with their parameters as they came, so the IDE does exactly what it
-- does without the bridge; turning the bridge off takes this script out of
-- the message path again. Its only other handler is the function the
-- bridge reads the errors with.
--
-- It notes what scripts put into the Message Box in the same way, for the
-- same tool: the engine sends msgChanged to the object whose script put
-- something there, and the IDE's own handler of it, further along the
-- message path, shows the Message Box. This script keeps the end of the
-- last few texts and passes the message on as it came, so the Message Box
-- shows what it shows without the bridge. It reads the text and never
-- sets it.

-- How many errors are kept
constant kKept = 5

-- How close in time (seconds) the same error must come to be the same one
-- noted twice (once on its way to the debugger, once to the error window)
constant kSameError = 2

-- The errors noted, the oldest first: keys 1 to N, each with "trace" (the
-- execution error, lines of "code,line,column,hint"), "target" (the long
-- id of the object the message was sent to), "seconds" (when) and "script"
-- (the script the error is in, as it was then: the line numbers of the
-- trace are those of that text, not of what an edit makes of it later)
local sErrors

-- How many of the Message Box's texts are kept, and how much of each: its
-- last lines, and no more than so many characters of them
constant kKeptOutputs = 5
constant kOutputLines = 4
constant kOutputChars = 400

-- What scripts put into the Message Box, the oldest first: keys 1 to N,
-- each with "text" (the end of what it showed), "cut" (true when that is
-- not all of it), "target" (the long id of the object whose script put
-- it), "handler" and "line" (where in that script) and "seconds" (when)
local sOutputs

on traceError pHandler, pLine, pPosition, pError
   -- The engine sends it again with no error as it leaves each handler
   -- above the one that failed (the debugger stops on those); only the
   -- first, with the error, is the error
   if pError is not empty then
      mcbErrorHookNote pError, the long id of the target
   end if
   pass traceError
end traceError

on errorDialog pExecutionError
   -- With no execution error (a script that did not compile, whose parse
   -- error comes second) there is nothing to tell
   if pExecutionError is not empty then
      mcbErrorHookNote pExecutionError, the long id of the target
   end if
   pass errorDialog
end errorDialog

private command mcbErrorHookNote pTrace, pTarget
   local tCount, tIndex, tError
   try
      put the number of elements of sErrors into tCount
      if tCount > 0 then
         -- Compared as one text, never as numbers
         if (sErrors[tCount]["trace"] & return & sErrors[tCount]["target"]) is (pTrace & return & pTarget) \
               and the seconds - sErrors[tCount]["seconds"] <= kSameError then
            exit mcbErrorHookNote
         end if
      end if
      if tCount >= kKept then
         repeat with tIndex = 1 to kKept - 1
            put sErrors[tIndex + 1] into sErrors[tIndex]
         end repeat
         put kKept - 1 into tCount
      end if
      add 1 to tCount
      put pTrace into sErrors[tCount]["trace"]
      put pTarget into sErrors[tCount]["target"]
      put the seconds into sErrors[tCount]["seconds"]
      put mcbErrorHookScript(pTrace, pTarget) into sErrors[tCount]["script"]
   catch tError
   end try
end mcbErrorHookNote

-- The script that the error pTrace is in: of the object that its first line
-- with the code 353 names, or of pTarget. Empty when it cannot be read (the
-- stack has a password), and when the object's long id does not read back
-- as that object (a name in it has a quotation mark of its own).
private function mcbErrorHookScript pTrace, pTarget
   local tLine, tObject, tScript, tError
   put pTarget into tObject
   repeat for each line tLine in pTrace
      if item 1 of tLine is 353 then
         put item 4 to -1 of tLine into tObject
         exit repeat
      end if
   end repeat
   if not matchText(tObject, "^([A-Za-z ]+ id [0-9]+ of )*stack " & quote & "[^\r\n" & quote & "]*" & quote & \
         "( of stack " & quote & "[^\r\n" & quote & "]*" & quote & ")?\z") then
      return empty
   end if
   try
      put the script of tObject into tScript
   catch tError
      put empty into tScript
   end try
   return tScript
end mcbErrorHookScript

function mcbErrorHookErrors
   return sErrors
end mcbErrorHookErrors

on msgChanged pHandler, pLine
   local tTarget, tError
   try
      put the long id of the target into tTarget
   catch tError
      put empty into tTarget
   end try
   -- What the xTalk Academy's stage and a run in the sandbox put never
   -- reaches the Message Box: each handles this message itself. And what
   -- the script that makes the runs puts there is no script's of the
   -- user's: it empties the box before each run, and after one in the
   -- sandbox puts back what it held
   if not (tTarget contains ("stack" && quote & "revAcademyStage" & quote)) \
         and not (tTarget contains ("stack" && quote & "revXTalkAssistantSandbox" & quote)) \
         and not mcbErrorHookIsBuilder(tTarget) then
      mcbErrorHookNoteOutput msg, tTarget, pHandler, pLine
   end if
   pass msgChanged
end msgChanged

-- True when pTarget is the script both plugins make their changes and
-- their runs with (xtalkassistant-build), wherever its file is: its long
-- id is the path of that file. (The text is looked at first: this is asked
-- at every put into the Message Box)
private function mcbErrorHookIsBuilder pTarget
   local tIs, tError
   put false into tIs
   if pTarget contains "xtalkassistant-build" and word 1 of pTarget is "stack" then
      try
         put (the short name of pTarget is "org.openxtalk.plugin.xtalkassistant-build") into tIs
      catch tError
      end try
   end if
   return tIs
end mcbErrorHookIsBuilder

private command mcbErrorHookNoteOutput pText, pTarget, pHandler, pLine
   local tCount, tIndex, tCut, tError
   try
      -- The end of a long text only
      put false into tCut
      if the number of chars of pText > kOutputChars then
         put char -kOutputChars to -1 of pText into pText
         put true into tCut
      end if
      if the number of lines of pText > kOutputLines then
         put line -kOutputLines to -1 of pText into pText
         put true into tCut
      end if
      put the number of elements of sOutputs into tCount
      -- One line of a script that puts again and again (a count in a
      -- repeat) is one text, its newest: it takes the place of its last
      if tCount > 0 and (sOutputs[tCount]["target"] & return & sOutputs[tCount]["handler"] & return & sOutputs[tCount]["line"]) \
            is (pTarget & return & pHandler & return & pLine) then
         subtract 1 from tCount
      else if tCount >= kKeptOutputs then
         repeat with tIndex = 1 to kKeptOutputs - 1
            put sOutputs[tIndex + 1] into sOutputs[tIndex]
         end repeat
         put kKeptOutputs - 1 into tCount
      end if
      add 1 to tCount
      put pText into sOutputs[tCount]["text"]
      put tCut into sOutputs[tCount]["cut"]
      put pTarget into sOutputs[tCount]["target"]
      put pHandler into sOutputs[tCount]["handler"]
      put pLine into sOutputs[tCount]["line"]
      put the seconds into sOutputs[tCount]["seconds"]
   catch tError
   end try
end mcbErrorHookNoteOutput

function mcbErrorHookOutputs
   return sOutputs
end mcbErrorHookOutputs
