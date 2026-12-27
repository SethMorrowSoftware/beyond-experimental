script "org.openxtalk.plugin.xtalkassistant-scripts"
-- OXT-Beyond: reading, searching and changing scripts in parts, for the
-- xTalk Assistant and the xTalk MCP Bridge.
--
-- A long script is not given to a model whole, and a batch of changes
-- (xtalkassistant-build.livecodescript) sets a script whole: a script sent
-- back as it was read would lose what was cut from it. So a model reads a
-- script in parts here, with line numbers and where each handler is, and
-- changes one handler, or a range of lines that must still read as it read
-- them. The whole script is then set through a batch like any other:
-- checked, compiled, kept in the journal, and undone from there.
--
-- Both plugins' tools call these handlers, so that the same call gets the
-- same answer from both. What differs is theirs: whom they ask and when,
-- and the words around an answer. The core's JSON handlers and the build
-- library have to be in use.
--
-- Public handlers:
--    xtaScriptObject(pStackName, pId, pDefault)
--                                          the object a tool names
--    xtaReadScript(pFound, pInput)         read_script
--    xtaScriptEditPlan(pFound, pInput)     edit_script, up to the batch
--    xtaSearchPattern(pInput), xtaSearchScripts(pPattern, pStacks)
--                                          search_scripts
--    xtaScriptDiff(pOld, pNew, pContext)   what is different, line by line
--    xtaScriptOf(pObject), xtaHandlers(pScript),
--    xtaHandlersNamed(pHandlers, pName), xtaHandlerIndex(pHandlers),
--    xtaHandlerText(pScript, pHandler), xtaNumberedLines(pScript, pFrom, pTo)
--                                          a script, its handlers and lines
--    xtaObjectLabel(pObject)               an object as the user names it

-- The most text of a script read_script gives at once (read_stack gives
-- 24,000 characters of a script, then says how many lines it left out)
constant kScriptReadChars = 20000
-- The most matches search_scripts gives, and characters of a line in one
constant kMaxSearchMatches = 100
constant kSearchLineChars = 160
-- Two parts of a script with no line that is in each just once are
-- compared line against line when they have this many pairs of lines at
-- most. A larger part is given as taken out and put in whole.
constant kMaxPairs = 20000
-- What tells an issue of xtaCheckScript's about a name that is not declared
-- from its others (xtaCompileIssue in the core)
constant kUndeclaredMark = "(explicitVariables)"
-- and of a line that is in no handler
constant kOutsideMark = "is outside any handler"

--------------------------------------------------------------------------------
-- The object a tool names

-- The object pId of the stack that pStackName names (xtaTargetStack; the
-- stack pDefault for none): pId empty or "stack" for the stack itself,
-- else the id of a card or control of it. An array with "object" (a long
-- id), "stack" (its stack's) and "label"; or "problem", and "noStack",
-- true when it is the stack that was not found.
function xtaScriptObject pStackName, pId, pDefault
   local tTarget, tStack, tResult
   put xtaTargetStack(pStackName, pDefault) into tTarget
   if tTarget["problem"] is not empty then
      put tTarget["problem"] into tResult["problem"]
      put true into tResult["noStack"]
      return tResult
   end if
   put tTarget["stack"] into tStack
   put word 1 to -1 of pId into pId
   if pId is empty or pId is "stack" then
      put tStack into tResult["object"]
   else if not xtrIsAnId(pId) then
      put "An id is a whole number from 1, as read_stack gives it (or stack, for the stack's own script)." into tResult["problem"]
      return tResult
   else if there is a card id pId of tStack then
      put the long id of card id pId of tStack into tResult["object"]
   else if there is a control id pId of tStack then
      put the long id of control id pId of tStack into tResult["object"]
   else
      put "The stack" && quote & the short name of tStack & quote && "has no card or control with the id" && pId & \
            ". Ids repeat from stack to stack: name the substack it is in as stack." into tResult["problem"]
      return tResult
   end if
   put tStack into tResult["stack"]
   put xtaObjectLabel(tResult["object"]) into tResult["label"]
   return tResult
end xtaScriptObject

-- True when pValue can be an object's id: a whole number from 1 to the
-- largest id there is. The engine takes 0, and a number past the largest,
-- for the current card or the first control: as an id, 0 read, or changed,
-- an object that Claude had not named.
private function xtrIsAnId pValue
   return pValue is an integer and pValue >= 1 and pValue <= 4294967295
end xtrIsAnId

-- An object as the user would name it: its type, name and id. A stack
-- whose hcAddressing is true (every stack imported from HyperCard) names
-- its controls as HyperCard did, "card button" or "bkgnd field": the
-- type is then the second word, and a background's control is called so
function xtaObjectLabel pObject
   local tName, tType
   put the name of pObject into tName
   put word 1 of tName into tType
   if tType is "stack" then
      return "the stack" && quote & the short name of pObject & quote
   end if
   if tType is among the items of "card,bkgnd,background" and char 1 of word 2 of tName is not quote and word 2 of tName is not "id" then
      if tType is "card" then
         put word 2 of tName into tType
      else
         put "background" && word 2 of tName into tType
      end if
   else if tType is "bkgnd" then
      put "background" into tType
   end if
   return "the" && tType && quote & the short name of pObject & quote && "(id" && the short id of pObject & ")"
end xtaObjectLabel

-- The stack an object is in (itself for a stack), from its long id
private function xtrStackOf pObject
   local tAt
   if word 1 of pObject is "stack" then
      return pObject
   end if
   put offset(" of stack ", pObject) into tAt
   if tAt is 0 then
      return empty
   end if
   return char tAt + 4 to -1 of pObject
end xtrStackOf

--------------------------------------------------------------------------------
-- A script, its handlers and its lines

-- The script of pObject, or throws (a password-protected stack's cannot
-- be read)
function xtaScriptOf pObject
   local tScript
   put the script of pObject into tScript
   replace crlf with return in tScript
   replace numToChar(13) with return in tScript
   return tScript
end xtaScriptOf

-- The handlers of a script, one per line: kind (on, command, function,
-- getprop, setprop, before, after; "private" before it), tab, name, tab,
-- first line, tab, last line. Read from the text, so that a script that
-- does not compile has them too: a handler begins at a line whose first
-- word is its kind and ends at "end" and its name (which ends where a word
-- of code does: getProp cItem[pKey] is cItem, and end mouseUp--done ends
-- mouseUp). What is inside a block comment (/* to */, over as many lines as
-- it likes) is not code: a line of a header that begins "on Windows" is no
-- handler, and neither is one that was commented out; nor is what is in a
-- text over several lines (OXT-Beyond's three quotes). One that has no such
-- end, before the next handler begins or the script is over, has "unended"
-- after another tab, and its last line is the one before that.
function xtaHandlers pScript
   local tLineNo, tLine, tKind, tName, tNewKind, tNewName, tRest, tStart, tList, tWords, tInComment, tContinued, tBegun, tBegunAt
   put xtaWithoutTexts(pScript) into pScript
   put 0 into tLineNo
   put false into tInComment
   put false into tContinued
   repeat for each line tLine in pScript
      add 1 to tLineNo
      -- Only a line that a block comment touches, or that may go on in the
      -- next one, is read sign by sign
      if tInComment or tLine contains "/*" or tLine contains "\" then
         put xtrLineCode(tLine, tInComment) into tLine
      end if
      put word 1 to -1 of tLine into tWords
      if tContinued then
         -- (the rest of a statement: put x, and after y on its next line)
         put the last char of tWords is "\" into tContinued
         if tBegun is empty then
            next repeat
         end if
         put char 1 to -2 of tBegun & space & tWords into tWords
      else
         put the last char of tWords is "\" into tContinued
         put tLineNo into tBegunAt
      end if
      put empty into tBegun
      if word 1 of tWords is among the items of "private,on,command,function,getprop,setprop,before,after" then
         if tContinued and matchText(tWords, "(?i)^(?:private|(?:private\s+)?(?:on|command|function|getprop|setprop|before|after))\s*\\$") then
            -- (its name is on the next line)
            put tWords into tBegun
            next repeat
         end if
         if matchText(tWords, "(?i)^((?:private\s+)?(?:on|command|function|getprop|setprop|before|after))\s+" & xtrNameEnds() & "(.*)$", \
               tNewKind, tNewName, tRest) then
            if tName is not empty then
               put tKind & tab & tName & tab & tStart & tab & tBegunAt - 1 & tab & "unended" & return after tList
            end if
            put tNewName into tName
            put tBegunAt into tStart
            put toLower(tNewKind) into tKind
            replace tab with space in tKind
            if tRest contains ";" and xtrEnds(tRest, tName) then
               put tKind & tab & tName & tab & tStart & tab & tLineNo & return after tList
               put empty into tName
            end if
            next repeat
         end if
      end if
      if tName is not empty and (word 1 of tWords is "end" or tWords contains ";") and xtrEnds(tWords, tName) then
         put tKind & tab & tName & tab & tStart & tab & tLineNo & return after tList
         put empty into tName
      end if
   end repeat
   if tName is not empty then
      -- Never ended: to the end of the script
      put tKind & tab & tName & tab & tStart & tab & tLineNo & tab & "unended" & return after tList
   end if
   if tList is not empty then
      delete the last char of tList
   end if
   return tList
end xtaHandlers

-- The pattern of a handler's name, up to where a word of code ends
private function xtrNameEnds
   return "([^\s(\[;#,\\" & quote & "]+?)(?=$|[\s(\[;#,\\" & quote & "]|--|//)"
end xtrNameEnds

-- True when the line pCode ends the handler pName, as its only statement or
-- as one of several (beep; end one)
private function xtrEnds pCode, pName
   local tEnd, tRest, tOut, tPart, tIsText
   if matchText(pCode, "(?i)^end\s+" & xtrNameEnds(), tEnd) and tEnd is pName then
      return true
   end if
   if not (pCode contains ";") or not (pCode contains "end") then
      return false
   end if
   -- (without the text of its strings, and then its comment)
   put false into tIsText
   set the itemDelimiter to quote
   repeat for each item tPart in pCode
      if not tIsText then
         put tPart & space after tOut
      end if
      put not tIsText into tIsText
   end repeat
   put replaceText(tOut, "(--|#|//).*$", "") into tRest
   set the itemDelimiter to ";"
   repeat for each item tPart in tRest
      put empty into tEnd
      if matchText(word 1 to -1 of tPart, "(?i)^end\s+" & xtrNameEnds(), tEnd) and tEnd is pName then
         return true
      end if
   end repeat
   return false
end xtrEnds

-- The code of one line of a script: the line without its block comments,
-- a space where each was. xInComment says whether the line begins inside
-- one, and comes back saying whether it ends inside one. As the engine
-- reads a script: a /* inside a quoted literal opens nothing, and neither
-- does one after --, # or //, where the rest of the line is a comment
-- already, or after the backslash that carries a statement on to the next
-- line (which is then the last sign of what is returned); the comment ends at the first */ after its opening slash (so /*/
-- is a whole comment), and can end on the line it began on.
private function xtrLineCode pLine, @xInComment
   local tOut, tAt, tLength, tChar, tPair, tEnd
   put the number of chars of pLine into tLength
   put 1 into tAt
   repeat while tAt <= tLength
      if xInComment then
         put offset("*/", pLine, tAt - 1) into tEnd
         if tEnd is 0 then
            -- The rest of the line is comment
            return tOut
         end if
         put false into xInComment
         put space after tOut
         add tEnd + 1 to tAt
         next repeat
      end if
      put char tAt of pLine into tChar
      if tChar is quote then
         -- A literal, to its closing quote or the end of the line
         put offset(quote, pLine, tAt) into tEnd
         if tEnd is 0 then
            return tOut & char tAt to -1 of pLine
         end if
         put char tAt to tAt + tEnd of pLine after tOut
         add tEnd + 1 to tAt
         next repeat
      end if
      put char tAt to tAt + 1 of pLine into tPair
      if tChar is backslash then
         return tOut & backslash
      end if
      if tChar is "#" or tPair is "--" or tPair is "//" then
         return tOut
      end if
      if tPair is "/*" then
         -- (its star may be the one that closes it)
         put true into xInComment
         add 1 to tAt
         next repeat
      end if
      put tChar after tOut
      add 1 to tAt
   end repeat
   return tOut
end xtrLineCode

-- The lines of pHandlers named pName (any kind), one per line
function xtaHandlersNamed pHandlers, pName
   local tLine, tFound
   set the itemDelimiter to tab
   repeat for each line tLine in pHandlers
      if toLower(item 2 of tLine) is toLower(pName) then
         put tLine & return after tFound
      end if
   end repeat
   if tFound is not empty then
      delete the last char of tFound
   end if
   return tFound
end xtaHandlersNamed

-- The handlers, one per line, for Claude: "on mouseUp, lines 3 to 9"
function xtaHandlerIndex pHandlers
   local tLine, tOut
   set the itemDelimiter to tab
   repeat for each line tLine in pHandlers
      put "- " & item 1 of tLine && item 2 of tLine & ", lines" && item 3 of tLine && "to" && item 4 of tLine after tOut
      if item 5 of tLine is not empty then
         put " (its end line is not found)" after tOut
      end if
      put return after tOut
   end repeat
   if tOut is empty then
      return "(none)"
   end if
   delete the last char of tOut
   return tOut
end xtaHandlerIndex

-- Lines pFrom to pTo of pScript, each after its number
function xtaNumberedLines pScript, pFrom, pTo
   local tOut, tLine, tLineNo
   put pFrom into tLineNo
   repeat for each line tLine in line pFrom to pTo of pScript
      put tLineNo & ":" && tLine & return after tOut
      add 1 to tLineNo
   end repeat
   -- (an empty line at the end of the range is not one of the loop's)
   repeat with tLineNo = tLineNo to pTo
      put tLineNo & ":" & space & return after tOut
   end repeat
   return tOut
end xtaNumberedLines

-- The text of one handler of pScript, pHandler being its line in
-- xtaHandlers' list
function xtaHandlerText pScript, pHandler
   set the itemDelimiter to tab
   return line (item 3 of pHandler) to (item 4 of pHandler) of pScript
end xtaHandlerText

--------------------------------------------------------------------------------
-- Reading a script in parts

-- read_script: the script of the object pFound (xtaScriptObject's), or part
-- of it: the handler that the call's pInput names, or from_line to to_line.
-- An array with "ok", "text" (for the model), and what the script was:
-- "script", and "from" and "to", the lines given; for a handler, one line
-- "from,to" for each of that name, in "ranges".
function xtaReadScript pFound, pInput
   local tScript, tError, tHandlers, tTotal, tFrom, tTo, tName, tMatches, tLine, tText, tChars, tLineNo, tRead
   put false into tRead["ok"]
   try
      put xtaScriptOf(pFound["object"]) into tScript
   catch tError
      put "The script of" && pFound["label"] && "cannot be read (its stack is password-protected)." into tRead["text"]
      return tRead
   end try
   put tScript into tRead["script"]
   if tScript is empty then
      put true into tRead["ok"]
      put pFound["label"] && "has no script." into tRead["text"]
      return tRead
   end if
   put the number of lines of tScript into tTotal
   put xtaHandlers(tScript) into tHandlers
   set the itemDelimiter to tab
   put xtrHandlerArg(pInput) into tName
   if tName is not empty then
      put xtaHandlersNamed(tHandlers, tName) into tMatches
      if tMatches is empty then
         put "The script of" && pFound["label"] && "has no handler named" && quote & tName & quote & ". Its handlers:" & return & \
               xtaHandlerIndex(tHandlers) into tRead["text"]
         return tRead
      end if
      put "The script of" && pFound["label"] & "," && tTotal && "lines; the handler" && tName & ":" & return into tText
      -- (at most kScriptReadChars at once, as of a whole script)
      put kScriptReadChars into tChars
      repeat for each line tLine in tMatches
         put item 3 of tLine into tFrom
         put xtrLastLine(tScript, tFrom, item 4 of tLine, tChars) into tTo
         put xtaNumberedLines(tScript, tFrom, tTo) after tText
         put tFrom & comma & tTo & return after tRead["ranges"]
         if tTo < item 4 of tLine then
            put "(It goes on to line" && item 4 of tLine & ": read on with from_line" && tTo + 1 & ".)" & return after tText
         end if
      end repeat
      delete the last char of tText
      put true into tRead["ok"]
      put tText into tRead["text"]
      return tRead
   end if
   put xtrArg(pInput, "from_line") into tFrom
   put xtrArg(pInput, "to_line") into tTo
   if tFrom is empty then
      put 1 into tFrom
   end if
   if tTo is empty then
      put tTotal into tTo
      if tFrom is an integer then
         -- (past the end: it is told how many lines there are)
         put max(tFrom, tTotal) into tTo
      end if
   end if
   if tFrom is not an integer or tTo is not an integer or tFrom < 1 or tTo < tFrom then
      put "from_line and to_line are line numbers, from 1, with to_line not before from_line." into tRead["text"]
      return tRead
   end if
   if tFrom > tTotal then
      put "The script of" && pFound["label"] && "has" && tTotal && "lines." into tRead["text"]
      return tRead
   end if
   put min(tTo, tTotal) into tTo
   -- At most kScriptReadChars at once, whole lines (one line at least)
   put kScriptReadChars into tChars
   put xtrLastLine(tScript, tFrom, tTo, tChars) into tTo
   put "The script of" && pFound["label"] & "," && tTotal && "lines." into tText
   if tFrom is 1 and tHandlers is not empty then
      put return & "Its handlers:" & return & xtaHandlerIndex(tHandlers) after tText
   end if
   put return & "Lines" && tFrom && "to" && tTo & ":" & return & xtaNumberedLines(tScript, tFrom, tTo) after tText
   delete the last char of tText
   if tTo < tTotal then
      put return & "(" & tTotal - tTo && "more lines: read on with from_line" && tTo + 1 & ".)" after tText
   end if
   put true into tRead["ok"]
   put tText into tRead["text"]
   put tFrom into tRead["from"]
   put tTo into tRead["to"]
   put tFrom & comma & tTo & return into tRead["ranges"]
   return tRead
end xtaReadScript

-- The last of the lines pFrom to pTo of pScript that is given when at most
-- xChars characters are, with 8 for each line's number (one line at least);
-- xChars is then what is left of them
private function xtrLastLine pScript, pFrom, pTo, @xChars
   local tLine, tLineNo
   put pFrom - 1 into tLineNo
   repeat for each line tLine in line pFrom to pTo of pScript
      add 1 to tLineNo
      subtract the number of chars of tLine + 8 from xChars
      if xChars < 0 and tLineNo > pFrom then
         return tLineNo - 1
      end if
   end repeat
   return pTo
end xtrLastLine

--------------------------------------------------------------------------------
-- Finding text in scripts

-- What search_scripts is to find, from the call's pInput: an array with
-- "text", as xtaSearchScripts takes it, "given", as the call has it, and
-- "regex"; or "problem"
function xtaSearchPattern pInput
   local tPattern, tText, tError
   put xtrArg(pInput, "text") into tText
   if tText is empty then
      put "Give the text to find." into tPattern["problem"]
      return tPattern
   end if
   put tText into tPattern["given"]
   put (xtrArg(pInput, "regex") is "true") into tPattern["regex"]
   if tPattern["regex"] then
      -- Case is ignored, as the tool says, unless the pattern begins by
      -- setting flags of its own ((?i), (?-i), (?s), (?m-i:...)). Any
      -- other pattern that begins "(?", such as (?:a|b), was left as it
      -- was, and so took the case into account without a word.
      if not matchText(tText, "^\(\?[imsxUXJ-]+[):]") then
         put "(?i)" & tText into tText
      end if
      try
         get matchText("", tText)
      catch tError
         put "The text is not a regular expression that can be read: look for a bracket that is not closed, or a sign such as ( [ * + ? that needs a backslash before it. " & \
               "To find the text just as it is written, leave regex out." into tPattern["problem"]
      end try
   end if
   put tText into tPattern["text"]
   return tPattern
end xtaSearchPattern

-- Finds pPattern (xtaSearchPattern's) in the scripts of the main stacks
-- pStacks (long ids, one per line) and of their substacks, cards and
-- controls. Each line found is given with its object, line number and the
-- handler it is in; case is ignored. An array with "text" and "count",
-- how many lines were found.
function xtaSearchScripts pPattern, pStacks
   local tStack, tObjects, tObject, tSeen, tList, tError, tLine, tFound, tCount, tShown, tOut, tLocked, tLeft, tCard, tCtl, tResult
   -- Every object with a script: each stack, its cards, their controls
   repeat for each line tStack in pStacks
      put tStack & return & xtaSubstacks(tStack) & return after tObjects
   end repeat
   put 0 into tCount
   put 0 into tShown
   repeat for each line tStack in tObjects
      if word 1 of tStack is not "stack" then
         next repeat
      end if
      put tStack & return into tList
      repeat with tCard = 1 to the number of cards of tStack
         put the long id of card tCard of tStack & return after tList
         repeat with tCtl = 1 to the number of controls of card tCard of tStack
            put the long id of control tCtl of card tCard of tStack & return after tList
         end repeat
      end repeat
      repeat for each line tObject in tList
         if tSeen[tObject] is true then
            next repeat
         end if
         put true into tSeen[tObject]
         try
            put xtrSearched(tObject, pPattern["text"], pPattern["regex"]) into tFound
         catch tError
            put quote & the short name of tStack & quote & ", " after tLocked
            exit repeat
         end try
         repeat for each line tLine in tFound
            add 1 to tCount
            if tShown < kMaxSearchMatches then
               add 1 to tShown
               put "- " & xtaObjectLabel(tObject) after tOut
               if word 1 of tObject is not "stack" then
                  put " of stack" && quote & the short name of xtrStackOf(tObject) & quote after tOut
               end if
               put ", " & tLine & return after tOut
            end if
         end repeat
      end repeat
   end repeat
   if tCount is 0 then
      put "No script contains" && quote & pPattern["given"] & quote & "." into tOut
   else
      put "Found in" && tCount && "lines (the handler each is in after its number):" & return before tOut
      delete the last char of tOut
      if tCount > tShown then
         put return & "(" & tCount - tShown && "more lines found: search for something narrower.)" after tOut
      end if
   end if
   if tLocked is not empty then
      put return & "Not searched (password-protected):" && char 1 to -3 of tLocked & "." after tOut
   end if
   repeat for each line tStack in pStacks
      put xtaLeftOutText(tStack) into tLeft
      if tLeft is not empty then
         put return & tLeft after tOut
      end if
   end repeat
   put tOut into tResult["text"]
   put tCount into tResult["count"]
   return tResult
end xtaSearchScripts

-- The lines of pObject's script holding pText (a regular expression when
-- pRegex), one per line: "line N (in on mouseUp): the line"; a line
-- that begins the handler named pText says "defines it". Throws for a
-- password-protected stack.
private function xtrSearched pObject, pText, pRegex
   local tScript, tHandlers, tLineNo, tLine, tOut, tHandler, tIn, tHit
   put xtaScriptOf(pObject) into tScript
   if tScript is empty then
      return empty
   end if
   if not pRegex and not (pText is in tScript) then
      return empty
   end if
   put xtaHandlers(tScript) into tHandlers
   set the itemDelimiter to tab
   put 0 into tLineNo
   repeat for each line tLine in tScript
      add 1 to tLineNo
      if pRegex then
         put matchText(tLine, pText) into tHit
      else
         put pText is in tLine into tHit
      end if
      if not tHit then
         next repeat
      end if
      put empty into tIn
      repeat for each line tHandler in tHandlers
         if tLineNo >= item 3 of tHandler and tLineNo <= item 4 of tHandler then
            put " (in" && item 1 of tHandler && item 2 of tHandler into tIn
            if tLineNo is item 3 of tHandler and toLower(item 2 of tHandler) is toLower(word 1 to -1 of pText) then
               put ", defines it" after tIn
            end if
            put ")" after tIn
            exit repeat
         end if
      end repeat
      put word 1 to -1 of tLine into tLine
      if the number of chars of tLine > kSearchLineChars then
         put char 1 to kSearchLineChars of tLine & "..." into tLine
      end if
      put "line" && tLineNo & tIn & ":" && tLine & return after tOut
   end repeat
   return tOut
end xtrSearched

--------------------------------------------------------------------------------
-- Changing part of a script

-- edit_script, up to the batch that makes the change: the handler that the
-- call's pInput names (replaced by code, which is that handler whole; added
-- at the end when the script of the object pFound has none of that name; or
-- deleted, with delete), or lines from_line to to_line (replaced by code,
-- when they still read as old_text). An array with "ok"; or else "problem",
-- why nothing is to be changed. With "ok":
--    "what"      what the edit does, once it is done, and "ask", the same
--                as a question asks it
--    "old", "new"   the whole script, before and after
--    "handler", "was"   for a handler, its name, and its text now (empty
--                for one that is added); "from" and "to", its lines
--    "batch", "stack"   the change for xtaBuildPlan, whose scripts are only
--                compiled (its pCompileOnly: what is wrong with the edit was
--                looked for here): what it reads of a call's input, and the
--                stack that is in
function xtaScriptEditPlan pFound, pInput
   local tScript, tError, tHandlers, tName, tMatches, tCode, tDelete, tFrom, tTo, tOld, tNew, tTotal, tCodeHandlers
   local tId, tCurrent, tEdit, tLabel, tLines, tEmptyLine
   put false into tEdit["ok"]
   put pFound["label"] into tLabel
   try
      put xtaScriptOf(pFound["object"]) into tScript
   catch tError
      put "the script of" && tLabel && "cannot be read (its stack is password-protected)." into tEdit["problem"]
      return tEdit
   end try
   put the number of lines of tScript into tTotal
   put xtrLinesGiven(pInput, "code") into tCode
   put (xtrArg(pInput, "delete") is true) into tDelete
   put xtrHandlerArg(pInput) into tName
   set the itemDelimiter to tab
   if tName is not empty then
      put xtaHandlers(tScript) into tHandlers
      put xtaHandlersNamed(tHandlers, tName) into tMatches
      if the number of lines of tMatches > 1 then
         put "the script of" && tLabel && "has more than one handler named" && quote & tName & quote & \
               " (" & xtaHandlerIndex(tMatches) & "). Change one by its lines: from_line, to_line and old_text." into tEdit["problem"]
         return tEdit
      end if
      if item 5 of tMatches is not empty then
         -- (where it ends is a guess, and what is after it would go too)
         put "the handler" && tName && "of the script of" && tLabel && "begins at line" && item 3 of tMatches && "and has no line that ends it (end" && tName & \
               "). Change it by its lines: from_line, to_line and old_text." into tEdit["problem"]
         return tEdit
      end if
      if tMatches is not empty then
         put item 3 of tMatches into tFrom
         put item 4 of tMatches into tTo
         put xtaHandlerText(tScript, tMatches) into tEdit["was"]
      end if
      if tDelete then
         if tMatches is empty then
            put "the script of" && tLabel && "has no handler named" && quote & tName & quote & "." into tEdit["problem"]
            return tEdit
         end if
         -- An empty line after it goes with it
         if tTo < tTotal and word 1 to -1 of line tTo + 1 of tScript is empty then
            put xtrWithout(tScript, tFrom, tTo + 1) into tNew
         else
            put xtrWithout(tScript, tFrom, tTo) into tNew
         end if
         put "Deleted the handler" && tName && "from the script of" && tLabel into tEdit["what"]
         put "Delete the handler" && tName && "from the script of" && tLabel into tEdit["ask"]
      else
         if word 1 to -1 of tCode is empty then
            put "give the handler's new text as code (the whole handler, from its first line to its end line), " & \
                  "or delete: true to delete it." into tEdit["problem"]
            return tEdit
         end if
         put xtaHandlers(tCode) into tCodeHandlers
         if the number of lines of tCodeHandlers is not 1 or toLower(item 2 of tCodeHandlers) is not toLower(tName) or item 5 of tCodeHandlers is not empty \
               or item 3 of tCodeHandlers is not 1 or item 4 of tCodeHandlers is not the number of lines of tCode then
            put "code must be the one handler" && tName & ", whole, from its first line to its end line, and nothing else. " & \
                  "To add other handlers, edit them one at a time; to change other lines, use from_line, to_line and old_text." into tEdit["problem"]
            return tEdit
         end if
         if tMatches is empty then
            -- (after one empty line, whether the script ends with one or not)
            put tScript into tNew
            repeat while word 1 to -1 of line -1 of tNew is empty and tNew is not empty
               delete line -1 of tNew
            end repeat
            if the last char of tNew is return then
               delete the last char of tNew
            end if
            if tNew is not empty then
               put return & return after tNew
            end if
            put tCode after tNew
            put "Added the handler" && tName && "to the script of" && tLabel into tEdit["what"]
            put "Add the handler" && tName && "to the script of" && tLabel into tEdit["ask"]
         else
            put xtrReplacing(tScript, tFrom, tTo, tCode) into tNew
            put "Replaced the handler" && tName && "in the script of" && tLabel into tEdit["what"]
            put "Change the handler" && tName && "in the script of" && tLabel into tEdit["ask"]
         end if
      end if
      put tName into tEdit["handler"]
   else
      put xtrArg(pInput, "from_line") into tFrom
      put xtrArg(pInput, "to_line") into tTo
      if tFrom is empty and tTo is empty then
         put "name the handler, or give from_line, to_line and old_text." into tEdit["problem"]
         return tEdit
      end if
      if tFrom is not an integer or tTo is not an integer or tFrom < 1 or tTo < tFrom or tTo > tTotal then
         put "from_line and to_line are line numbers of the script (it has" && tTotal && \
               "lines), with to_line not before from_line." into tEdit["problem"]
         return tEdit
      end if
      if xtaJsonType(xtaJsonMember(pInput, "old_text")) is not "string" then
         put "give old_text, lines" && tFrom && "to" && tTo && "as you read them (without their numbers), " & \
               "so that a script changed since is not changed in the wrong place." into tEdit["problem"]
         return tEdit
      end if
      put xtrLinesGiven(pInput, "old_text") into tOld
      put line tFrom to tTo of tScript into tCurrent
      if not xtrSameText(tOld, tCurrent) then
         put "lines" && tFrom && "to" && tTo && "of the script of" && tLabel && \
               "do not read as old_text (the script changed, or the lines are not those). They read:" & return & \
               xtaNumberedLines(tScript, tFrom, tTo) & "Read the script again (read_script) and send the edit again." into tEdit["problem"]
         return tEdit
      end if
      if tDelete then
         put empty into tCode
      else if xtaJsonType(xtaJsonMember(pInput, "code")) is not "string" then
         put "give the new lines as code (an empty string deletes the lines), or delete: true." into tEdit["problem"]
         return tEdit
      end if
      put tFrom && "to" && tTo && "of the script of" && tLabel into tLines
      -- (code that is a line end alone is an empty line, not nothing)
      put (tCode is empty and not tDelete and xtrArg(pInput, "code") is not empty) into tEmptyLine
      if tCode is empty and not tEmptyLine then
         put xtrWithout(tScript, tFrom, tTo) into tNew
         put "Deleted lines" && tLines into tEdit["what"]
         put "Delete lines" && tLines into tEdit["ask"]
      else
         put xtrReplacing(tScript, tFrom, tTo, tCode) into tNew
         put "Replaced lines" && tLines && "with" && max(1, the number of lines of tCode) && "line(s)" into tEdit["what"]
         put "Change lines" && tLines into tEdit["ask"]
      end if
   end if
   put tFrom into tEdit["from"]
   put tTo into tEdit["to"]
   put tScript into tEdit["old"]
   put tNew into tEdit["new"]
   put xtrEditProblems(tScript, tNew, pFound["stack"]) into tLines
   if tLines is not empty then
      replace return with return & "  - " in tLines
      put "with this edit, the script would have mistakes (line numbers are those of the whole script after the edit):" & \
            return & "  - " & tLines into tEdit["problem"]
      return tEdit
   end if

   -- The whole script, set by a batch of one change, made and kept in the
   -- journal as make_changes makes a change. The batch is parsed with no script, and the script put into it
   -- after: a long script is not written as JSON and read back.
   if word 1 of the name of pFound["object"] is "stack" then
      put xtaJsonString("stack") into tId
   else
      put the short id of pFound["object"] into tId
   end if
   put xtaJsonParse("{" & xtaJsonString("changes") & ":[{" & xtaJsonString("action") & ":" & xtaJsonString("set") & "," & \
         xtaJsonString("object") & ":" & tId & "," & xtaJsonString("script") & ":" & xtaJsonString("-") & "}]}") into tEdit["batch"]
   put tNew into tEdit["batch"]["members"]["changes"]["items"][1]["members"]["script"]["value"]
   put pFound["stack"] into tEdit["stack"]
   put true into tEdit["ok"]
   return tEdit
end xtaScriptEditPlan

-- What is wrong with the script pNew that was not wrong with it before the
-- edit, when it was pOld (pStack: the stack it is in): one per line, "line
-- N: what", or empty. The whole has to compile; the rest that is looked for
-- in code of a model's (a variable that is not declared, a line outside any
-- handler, a handler defined twice) is asked of what the edit put there
-- alone. Old scripts have such things, and the engine allows them: up to
-- 0.2.10 one variable not declared, anywhere in a script, kept edit_script
-- from changing any other handler of it. In a handler that had undeclared
-- variables before the edit, they are let be: the model was not asked to
-- clean it up.
private function xtrEditProblems pOld, pNew, pStack
   local tNow, tBefore, tIssue, tText, tKnown, tOut, tOldClean, tMore
   put xtaCheckScript(pNew, empty, pStack) into tNow
   if tNow["ok"] is true or word 1 to -1 of pNew is empty then
      return empty
   end if
   if tNow["compiles"] is not true then
      return tNow["issues"]
   end if
   -- What the scan finds: what there was as often before is left out
   put xtaCheckScript(pOld, empty, pStack) into tBefore
   put tBefore["compiles"] into tOldClean
   repeat for each line tIssue in tBefore["issues"]
      add 1 to tKnown[xtrIssueText(tIssue)]
      if tIssue contains kUndeclaredMark then
         put false into tOldClean
      end if
   end repeat
   put tNow["statements"] - tBefore["statements"] into tMore
   repeat for each line tIssue in tNow["issues"]
      if tIssue contains kUndeclaredMark then
         -- (all was declared before, so what is not now is this edit's: a
         -- declaration taken away, say, that other handlers need)
         if tOldClean then
            put tIssue & return after tOut
         end if
         next repeat
      end if
      put xtrIssueText(tIssue) into tText
      if tKnown[tText] > 0 then
         subtract 1 from tKnown[tText]
         next repeat
      end if
      if tIssue contains kOutsideMark then
         subtract 1 from tMore
      end if
      put tIssue & return after tOut
   end repeat
   if tMore > 0 then
      -- (only the first three such lines are named, and those were there)
      put "it has" && xtrCounted(tMore, "more line", "more lines") && "outside any handler than before, and the engine ignores such a line" & return after tOut
   end if
   if not tOldClean then
      put xtrUndeclaredNow(pOld, pNew, tBefore["topLines"], tNow["topLines"], pStack) after tOut
   end if
   if the last char of tOut is return then
      delete the last char of tOut
   end if
   return tOut
end xtrEditProblems

private function xtrCounted pNumber, pOne, pMany
   if pNumber is 1 then
      return pNumber && pOne
   end if
   return pNumber && pMany
end xtrCounted

-- The names that are not declared in pNew because of the edit that made it
-- of pOld, a script that had such names already: one issue per line, each
-- with a return. pOldLines and pNewLines are what each declares outside its
-- handlers, and where (xtaCheckScript's "topLines"). The compiler names the first in a script and no other, so
-- the handlers are looked at one by one, each with what the script declares
-- above it. One that the edit left as it was is looked at only when a name
-- in it was declared above it before, and is not now.
private function xtrUndeclaredNow pOld, pNew, pOldLines, pNewLines, pStack
   local tHandler, tHandlers, tText, tKey, tOlds, tNews, tMoved, tMovedNames, tName, tIndex
   local tSame, tIssue, tLineNo, tGone, tOldIssues, tLet, tOut, tFrom
   set the itemDelimiter to tab
   put xtaHandlers(pOld) into tHandlers
   repeat for each line tHandler in tHandlers
      put xtrHandlerKey(tHandler) into tKey
      add 1 to tOlds[tKey]["count"]
      put xtaHandlerText(pOld, tHandler) into tOlds[tKey]["texts"][tOlds[tKey]["count"]]
      put item 3 of tHandler into tOlds[tKey]["from"][tOlds[tKey]["count"]]
   end repeat
   put xtaHandlers(pNew) into tHandlers
   repeat for each line tHandler in tHandlers
      put true into tNews[xtrHandlerKey(tHandler)]
   end repeat
   -- (what the handlers that are gone had: one of them may be this one,
   -- under a new name)
   repeat for each key tKey in tOlds
      if tNews[tKey] is not true then
         repeat with tIndex = 1 to tOlds[tKey]["count"]
            put xtrUndeclaredIn(tOlds[tKey]["texts"][tIndex], xtrDeclaredAbove(pOldLines, tOlds[tKey]["from"][tIndex]), pStack) into tIssue
            if tIssue is not empty then
               put xtrUndeclaredName(tIssue) & return after tGone
            end if
         end repeat
      end if
   end repeat
   -- The names whose first declaration went, or comes later now
   repeat for each line tName in pOldLines
      if tMoved[item 1 of tName]["was"] is empty then
         put item 2 of tName into tMoved[item 1 of tName]["was"]
      end if
   end repeat
   repeat for each line tName in pNewLines
      if tMoved[item 1 of tName]["is"] is empty then
         put item 2 of tName into tMoved[item 1 of tName]["is"]
      end if
   end repeat
   repeat for each line tHandler in tHandlers
      put xtrHandlerKey(tHandler) into tKey
      put item 3 of tHandler into tFrom
      put xtaHandlerText(pNew, tHandler) into tText
      put 0 into tSame
      repeat with tIndex = 1 to tOlds[tKey]["count"]
         if xtrSameText(tText, tOlds[tKey]["texts"][tIndex]) then
            put tIndex into tSame
            exit repeat
         end if
      end repeat
      if tSame > 0 then
         -- As it was: does it still have what it had above it?
         put false into tMovedNames
         repeat for each key tName in tMoved
            if tMoved[tName]["was"] is not empty and tMoved[tName]["was"] < tOlds[tKey]["from"][tSame] \
                  and (tMoved[tName]["is"] is empty or tMoved[tName]["is"] > tFrom) and tName is in tText then
               put true into tMovedNames
               exit repeat
            end if
         end repeat
         if not tMovedNames then
            next repeat
         end if
      end if
      put xtrUndeclaredIn(tText, xtrDeclaredAbove(pNewLines, tFrom), pStack) into tIssue
      if tIssue is empty then
         next repeat
      end if
      -- What it, or one that it was, had already is let be
      put false into tLet
      repeat with tIndex = 1 to tOlds[tKey]["count"]
         if tSame > 0 and tIndex is not tSame then
            next repeat
         end if
         put xtrUndeclaredIn(tOlds[tKey]["texts"][tIndex], xtrDeclaredAbove(pOldLines, tOlds[tKey]["from"][tIndex]), pStack) into tOldIssues
         if tOldIssues is not empty and (tSame is 0 or xtrUndeclaredName(tOldIssues) is xtrUndeclaredName(tIssue)) then
            put true into tLet
            exit repeat
         end if
      end repeat
      if tOlds[tKey]["count"] is empty and xtrUndeclaredName(tIssue) is among the lines of tGone then
         put true into tLet
      end if
      if tLet then
         next repeat
      end if
      -- (its line is counted in the handler)
      if matchText(tIssue, "^line ([0-9]+)", tLineNo) then
         delete char 1 to the number of chars of ("line " & tLineNo) of tIssue
         put "line" && tLineNo + tFrom - 1 before tIssue
      end if
      put tIssue & return after tOut
   end repeat
   return tOut
end xtrUndeclaredNow

-- What makes a handler (a line of xtaHandlers') the same one after an edit:
-- its name, and whether it answers a command, a function or a property
-- ("on" and "command" are one, and "private" does not count)
private function xtrHandlerKey pHandler
   local tKind
   set the itemDelimiter to tab
   put toLower(the last word of item 1 of pHandler) into tKind
   if tKind is "on" then
      put "command" into tKind
   end if
   return tKind && toLower(item 2 of pHandler)
end xtrHandlerKey

-- Of pLines (xtaCheckScript's "topLines"), the names declared above the line pLineNo
private function xtrDeclaredAbove pLines, pLineNo
   local tLine, tNames
   set the itemDelimiter to tab
   repeat for each line tLine in pLines
      if item 2 of tLine < pLineNo then
         put item 1 of tLine & return after tNames
      end if
   end repeat
   return tNames
end xtrDeclaredAbove

-- The name that an issue of xtaCheckScript's says is not declared
private function xtrUndeclaredName pIssue
   local tName
   if matchText(pIssue, "near " & quote & "([^" & quote & "]*)" & quote, tName) then
      return tName
   end if
   return empty
end xtrUndeclaredName

-- An issue of xtaCheckScript's without its "line N:", to compare it with
-- those of a script whose lines have moved
private function xtrIssueText pIssue
   if pIssue begins with "line " then
      delete char 1 to offset(":", pIssue) of pIssue
   end if
   -- (a handler defined twice: "also at line 12")
   return replaceText(pIssue, "at line [0-9]+", "at line")
end xtrIssueText

-- The issue of xtaCheckScript's that says that the handler pHandler uses a
-- name that is not declared (pDeclared are declared outside it), or empty
private function xtrUndeclaredIn pHandler, pDeclared, pStack
   local tCheck, tIssue
   put xtaCheckScript(pHandler, pDeclared, pStack) into tCheck
   repeat for each line tIssue in tCheck["issues"]
      if tIssue contains kUndeclaredMark then
         return tIssue
      end if
   end repeat
   return empty
end xtrUndeclaredIn

-- The lines that the call's pInput gives as pName, with the engine's line
-- ends and without the one that may end the last line
private function xtrLinesGiven pInput, pName
   local tText
   put xtrArg(pInput, pName) into tText
   replace crlf with return in tText
   replace numToChar(13) with return in tText
   if the last char of tText is return then
      delete the last char of tText
   end if
   return tText
end xtrLinesGiven

-- The name of the handler that the call's pInput gives, as xtaHandlers has
-- it: getProp cItem[pKey] is cItem
private function xtrHandlerArg pInput
   local tName
   put word 1 to -1 of xtrArg(pInput, "handler") into tName
   if offset("[", tName) > 1 then
      delete char offset("[", tName) to -1 of tName
      put word 1 to -1 of tName into tName
   end if
   return tName
end xtrHandlerArg

private function xtrArg pInput, pName
   return xtaJsonText(xtaJsonMember(pInput, pName))
end xtrArg

-- pScript without lines pFrom to pTo
private function xtrWithout pScript, pFrom, pTo
   -- (told by the line numbers: what is before or after may be empty lines)
   if pFrom <= 1 and pTo >= the number of lines of pScript then
      return empty
   end if
   if pFrom <= 1 then
      return line pTo + 1 to -1 of pScript
   end if
   if pTo >= the number of lines of pScript then
      return line 1 to pFrom - 1 of pScript
   end if
   return line 1 to pFrom - 1 of pScript & return & line pTo + 1 to -1 of pScript
end xtrWithout

-- pScript with lines pFrom to pTo replaced by pCode
private function xtrReplacing pScript, pFrom, pTo, pCode
   local tOut
   if pFrom > 1 then
      put line 1 to pFrom - 1 of pScript & return into tOut
   end if
   put pCode after tOut
   if pTo < the number of lines of pScript then
      put return & line pTo + 1 to -1 of pScript after tOut
   end if
   return tOut
end xtrReplacing

-- Two texts the same, line for line, but for spaces at the ends of lines,
-- and with case counted
private function xtrSameText pA, pB
   local tLine, tA, tB
   set the caseSensitive to true
   repeat for each line tLine in pA
      put xtrTrimEnd(tLine) & return after tA
   end repeat
   repeat for each line tLine in pB
      put xtrTrimEnd(tLine) & return after tB
   end repeat
   return ("t" & tA) is ("t" & tB)
end xtrSameText

private function xtrTrimEnd pLine
   repeat while the number of chars of pLine > 0 and (the last char of pLine is space or the last char of pLine is tab)
      delete the last char of pLine
   end repeat
   return pLine
end xtrTrimEnd

--------------------------------------------------------------------------------
-- What is different between two scripts
--
-- For the user to see before a script is changed, and after. The lines at
-- the start and at the end that are the same are left aside; what is
-- between them is divided at the lines that are in each script just once
-- and come in the same order in both (a handler's first and last line are
-- nearly always such lines, so that a handler is compared with itself);
-- and what is between those is compared line against line. Lines are the
-- same when they are, case and spaces counted.

-- What pNew has that pOld has not, line by line, with pContext lines
-- around each change that are the same (3 when none is given). An array:
--    "added", "removed"   how many lines
--    "count"              how many entries there are in
--    "lines"              by number, in order, each an array:
--        "kind"   "-" for a line taken out, "+" for one put in, a space
--                 for one that is in both, and "@" before a part that
--                 does not follow on from the one above: "text" then says
--                 which line it begins at, and in which handler
--        "old", "new"     the line's number in each script
--        "text"
function xtaScriptDiff pOld, pNew, pContext
   local tA, tB, tACount, tBCount, tSteps, tStep, tKinds, tOlds, tNews, tCount, tIndex, tShown, tDiff, tNear, tOut, tEntry, tHandlers, tLastShown
   if pContext is not an integer then
      put 3 into pContext
   end if
   xtrToLines pOld, tA, tACount
   xtrToLines pNew, tB, tBCount
   xtrDiffPart tA, 1, tACount, tB, 1, tBCount, tSteps
   put xtrTakenOutFirst(tSteps) into tSteps

   -- Which of the lines that are the same are near enough to a change
   put 0 into tDiff["added"]
   put 0 into tDiff["removed"]
   set the itemDelimiter to comma
   put 0 into tCount
   repeat for each line tStep in tSteps
      add 1 to tCount
      put item 1 of tStep into tKinds[tCount]
      put item 2 of tStep into tOlds[tCount]
      put item 3 of tStep into tNews[tCount]
   end repeat
   put -1 - pContext into tNear
   repeat with tIndex = 1 to tCount
      switch tKinds[tIndex]
         case "-"
            add 1 to tDiff["removed"]
            put tIndex into tNear
            break
         case "+"
            add 1 to tDiff["added"]
            put tIndex into tNear
            break
      end switch
      if tIndex - tNear <= pContext then
         put true into tShown[tIndex]
      end if
   end repeat
   put tCount + pContext + 2 into tNear
   repeat with tIndex = tCount down to 1
      if tKinds[tIndex] is not "=" then
         put tIndex into tNear
      end if
      if tNear - tIndex <= pContext then
         put true into tShown[tIndex]
      end if
   end repeat

   put 0 into tOut
   put 0 into tLastShown
   repeat with tIndex = 1 to tCount
      if tShown[tIndex] is not true then
         next repeat
      end if
      if tIndex > tLastShown + 1 then
         -- Lines were left out before this one
         if tHandlers is empty then
            put xtaHandlers(pNew) into tHandlers
         end if
         put empty into tEntry
         put "@" into tEntry["kind"]
         put tOlds[tIndex] into tEntry["old"]
         put tNews[tIndex] into tEntry["new"]
         put xtrPlaceOf(tKinds, tOlds, tNews, tIndex, tCount, pOld, tHandlers) into tEntry["text"]
         add 1 to tOut
         put tEntry into tDiff["lines"][tOut]
      end if
      put tIndex into tLastShown
      put empty into tEntry
      if tKinds[tIndex] is "=" then
         put space into tEntry["kind"]
      else
         put tKinds[tIndex] into tEntry["kind"]
      end if
      put tOlds[tIndex] into tEntry["old"]
      put tNews[tIndex] into tEntry["new"]
      if tKinds[tIndex] is "-" then
         put char 2 to -1 of tA[tOlds[tIndex]] into tEntry["text"]
      else
         put char 2 to -1 of tB[tNews[tIndex]] into tEntry["text"]
      end if
      add 1 to tOut
      put tEntry into tDiff["lines"][tOut]
   end repeat
   put tOut into tDiff["count"]
   return tDiff
end xtaScriptDiff

-- The words before a part of a script that begins at step pIndex: its
-- first line's number, and the handler it is in, when that began before it
private function xtrPlaceOf @pKinds, @pOlds, @pNews, pIndex, pCount, pOld, pHandlers
   local tLineNo, tHandler
   if pNews[pIndex] is not empty then
      put pNews[pIndex] into tLineNo
   else
      -- A line that is taken out: where the lines are that come after it
      put pOlds[pIndex] into tLineNo
      put xtaHandlers(pOld) into pHandlers
   end if
   set the itemDelimiter to tab
   repeat for each line tHandler in pHandlers
      if tLineNo > item 3 of tHandler and tLineNo <= item 4 of tHandler then
         return "Line" && tLineNo & ", in" && item 1 of tHandler && item 2 of tHandler
      end if
   end repeat
   return "Line" && tLineNo
end xtrPlaceOf

-- The lines of pText into rLines, by number, each after a letter: compared
-- as text then, never as numbers ("1.0" is "1" for the engine)
private command xtrToLines pText, @rLines, @rCount
   local tLine
   put empty into rLines
   put 0 into rCount
   repeat for each line tLine in pText
      add 1 to rCount
      put "t" & tLine into rLines[rCount]
   end repeat
end xtrToLines

-- Adds to xSteps how lines pAFrom to pATo of pA become lines pBFrom to pBTo
-- of pB, one step per line: "=,old,new" for a line that is in both,
-- "-,old," for one taken out, and "+,,new" for one put in
private command xtrDiffPart @pA, pAFrom, pATo, @pB, pBFrom, pBTo, @xSteps
   local tTail, tIndex, tAnchors, tAnchor
   set the caseSensitive to true
   repeat while pAFrom <= pATo and pBFrom <= pBTo
      if pA[pAFrom] is not pB[pBFrom] then
         exit repeat
      end if
      put "=," & pAFrom & comma & pBFrom & return after xSteps
      add 1 to pAFrom
      add 1 to pBFrom
   end repeat
   put 0 into tTail
   repeat while pAFrom <= pATo and pBFrom <= pBTo
      if pA[pATo] is not pB[pBTo] then
         exit repeat
      end if
      subtract 1 from pATo
      subtract 1 from pBTo
      add 1 to tTail
   end repeat
   if pAFrom <= pATo and pBFrom <= pBTo then
      put xtrAnchors(pA, pAFrom, pATo, pB, pBFrom, pBTo) into tAnchors
   end if
   if tAnchors is not empty then
      repeat for each line tAnchor in tAnchors
         xtrDiffPart pA, pAFrom, item 1 of tAnchor - 1, pB, pBFrom, item 2 of tAnchor - 1, xSteps
         put "=," & tAnchor & return after xSteps
         put item 1 of tAnchor + 1 into pAFrom
         put item 2 of tAnchor + 1 into pBFrom
      end repeat
      xtrDiffPart pA, pAFrom, pATo, pB, pBFrom, pBTo, xSteps
   else if pAFrom <= pATo and pBFrom <= pBTo and (pATo - pAFrom + 1) * (pBTo - pBFrom + 1) <= kMaxPairs then
      xtrDiffPairs pA, pAFrom, pATo, pB, pBFrom, pBTo, xSteps
   else
      repeat with tIndex = pAFrom to pATo
         put "-," & tIndex & comma & return after xSteps
      end repeat
      repeat with tIndex = pBFrom to pBTo
         put "+,," & tIndex & return after xSteps
      end repeat
   end if
   repeat with tIndex = 1 to tTail
      put "=," & pATo + tIndex & comma & pBTo + tIndex & return after xSteps
   end repeat
end xtrDiffPart

-- The lines that are in both of these parts, just once in each, and in the
-- same order in both, as many as there can be: "old,new", one per line. An
-- empty line, or one of spaces, says nothing of where it belongs.
private function xtrAnchors @pA, pAFrom, pATo, @pB, pBFrom, pBTo
   local tInA, tInB, tAtB, tIndex, tOlds, tNews, tCount, tPiles, tTops, tBack, tLow, tHigh, tMiddle, tAt, tOut
   set the caseSensitive to true
   repeat with tIndex = pAFrom to pATo
      add 1 to tInA[pA[tIndex]]
   end repeat
   repeat with tIndex = pBFrom to pBTo
      add 1 to tInB[pB[tIndex]]
      put tIndex into tAtB[pB[tIndex]]
   end repeat
   put 0 into tCount
   repeat with tIndex = pAFrom to pATo
      if tInA[pA[tIndex]] is 1 and tInB[pA[tIndex]] is 1 and word 1 of (char 2 to -1 of pA[tIndex]) is not empty then
         add 1 to tCount
         put tIndex into tOlds[tCount]
         put tAtB[pA[tIndex]] into tNews[tCount]
      end if
   end repeat
   -- The longest row of them whose places in pB go up: each is put on the
   -- first pile whose top comes after it, and remembers the top of the
   -- pile before
   put 0 into tPiles
   repeat with tIndex = 1 to tCount
      put 1 into tLow
      put tPiles + 1 into tHigh
      repeat while tLow < tHigh
         put (tLow + tHigh) div 2 into tMiddle
         if tNews[tTops[tMiddle]] < tNews[tIndex] then
            put tMiddle + 1 into tLow
         else
            put tMiddle into tHigh
         end if
      end repeat
      put tIndex into tTops[tLow]
      if tLow > 1 then
         put tTops[tLow - 1] into tBack[tIndex]
      end if
      put max(tPiles, tLow) into tPiles
   end repeat
   if tPiles is 0 then
      return empty
   end if
   put tTops[tPiles] into tAt
   repeat while tAt is not empty
      put tOlds[tAt] & comma & tNews[tAt] & return before tOut
      put tBack[tAt] into tAt
   end repeat
   return tOut
end xtrAnchors

-- As xtrDiffPart, for two small parts: with as few lines taken out and put
-- in as there can be. tLeft has, for each pair of lines, how many lines
-- the parts from there on have in common.
private command xtrDiffPairs @pA, pAFrom, pATo, @pB, pBFrom, pBTo, @xSteps
   local tLeft, tI, tJ, tWidth
   set the caseSensitive to true
   put pBTo - pBFrom + 2 into tWidth
   repeat with tI = pATo down to pAFrom
      repeat with tJ = pBTo down to pBFrom
         if pA[tI] is pB[tJ] then
            put tLeft[(tI + 1) * tWidth + tJ - pBFrom + 1] + 1 into tLeft[tI * tWidth + tJ - pBFrom]
         else
            put max(0, tLeft[(tI + 1) * tWidth + tJ - pBFrom], tLeft[tI * tWidth + tJ - pBFrom + 1]) into tLeft[tI * tWidth + tJ - pBFrom]
         end if
      end repeat
   end repeat
   put pAFrom into tI
   put pBFrom into tJ
   repeat while tI <= pATo and tJ <= pBTo
      if pA[tI] is pB[tJ] then
         put "=," & tI & comma & tJ & return after xSteps
         add 1 to tI
         add 1 to tJ
      else if max(0, tLeft[(tI + 1) * tWidth + tJ - pBFrom]) >= max(0, tLeft[tI * tWidth + tJ - pBFrom + 1]) then
         put "-," & tI & comma & return after xSteps
         add 1 to tI
      else
         put "+,," & tJ & return after xSteps
         add 1 to tJ
      end if
   end repeat
   repeat with tI = tI to pATo
      put "-," & tI & comma & return after xSteps
   end repeat
   repeat with tJ = tJ to pBTo
      put "+,," & tJ & return after xSteps
   end repeat
end xtrDiffPairs

-- pSteps, with the lines taken out before those put in wherever no line
-- that is in both is between them, as anyone reads a change
private function xtrTakenOutFirst pSteps
   local tStep, tOut, tIn
   repeat for each line tStep in pSteps
      switch char 1 of tStep
         case "+"
            put tStep & return after tIn
            break
         case "-"
            put tStep & return after tOut
            break
         default
            put tIn & tStep & return after tOut
            put empty into tIn
      end switch
   end repeat
   return tOut & tIn
end xtrTakenOutFirst
