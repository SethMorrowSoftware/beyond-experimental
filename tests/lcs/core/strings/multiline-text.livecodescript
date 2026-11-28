script "CoreStringsMultilineText"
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

-- Multi-line text (the idea from bwmilby on the OpenXTalk forum,
-- 2026-11-27): three quotes that end their line open it, and a line whose
-- first characters, after spaces and tabs, are three quotes closes it. The
-- text is the lines between, joined by return, with the closing line's
-- indentation taken from each. Three quotes at the end of a line were
-- always an error before, a quote the line ends inside, and they are read
-- only where what holds them did not compile without them, so every
-- script that compiled before compiles as it did. The tests at the end
-- hold the old meanings.

constant kHelp = """
Usage: tool [options]
  -v   verbose
"""

constant kA = 1, kIndented = """
   indented
     more
   """, kB = 2

local sTabbed = """
	one
	two
	"""

on TestText
   local tText
   put """
      Line 1
      Line 2
      """ into tText
   TestAssert "joined with return", tText is "Line 1" & return & "Line 2"
   TestAssert "no return after the last line", the last char of tText is "2"
   put """
      """ into tText
   TestAssert "no lines is empty", tText is empty
   put """
      one

      three
      """ into tText
   TestAssert "an empty line", tText is "one" & return & return & "three"
end TestText

on TestIndentation
   TestAssert "the closing line's indentation is taken", kIndented is "indented" & return & "  more"
   TestAssert "none at the left edge", kHelp is "Usage: tool [options]" & return & "  -v   verbose"
   TestAssert "tabs", sTabbed is "one" & return & "two"
   local tText
   put """
         deeper
      """ into tText
   TestAssert "more than the closing line's is kept", tText is "   deeper"
   TestAssert "a line of spaces shorter than it is empty", \
         __Value("function probeValue" & return & "return " & __Quotes() & return & \
         "      a" & return & "  " & return & "      b" & return & "      " & __Quotes() & return & \
         "end probeValue") is "a" & return & return & "b"
end TestIndentation

on TestLinesAreText
   local tText
   put """
      on mouseUp -- not a comment
      end mouseUp # nor this
      a \
      /* " ' [[1 + 1]] ?>
      """ into tText
   TestAssert "a handler's first line", line 1 of tText is "on mouseUp -- not a comment"
   TestAssert "a handler's last line", line 2 of tText is "end mouseUp # nor this"
   TestAssert "a backslash", line 3 of tText is "a \"
   TestAssert "quotes and brackets", line 4 of tText is "/*" && quote && "'" && "[[1 + 1]] ?>"
   TestAssert "four lines", the number of lines of tText is 4
end TestLinesAreText

on TestTopLevel
   TestAssert "a constant", the number of lines of kHelp is 2
   TestAssert "beside other constants", kA is 1 and kB is 2
   TestAssert "a local", line 2 of sTabbed is "two"
end TestTopLevel

on TestWhereAnExpressionGoes
   local tText
   put """
      a
      """ & "b" into tText
   TestAssert "the statement goes on after it", tText is "ab"
   put [ """
      one
      """, "two" ] into tText
   TestAssert "in a literal array", tText[1] is "one" and tText[2] is "two"
   TestAssert "a parameter", __Joined("""
      x
      """, "y") is "x+y"
   TestAssert "a comparison", "z" is """
      z
      """
   TestAssert "merge", merge("""
      [[1 + 1]] and [[toUpper("b")]]
      """) is "2 and B"
   constant kInHandler = """
      h
      """
   TestAssert "a handler's constant", kInHandler is "h"
end TestWhereAnExpressionGoes

on TestLineEndings
   local tScript
   put "function probeValue" & numToChar(13) & numToChar(10) & "return " & __Quotes() & numToChar(13) & numToChar(10) & \
         "a" & numToChar(13) & numToChar(10) & "b" & numToChar(13) & numToChar(10) & __Quotes() & numToChar(13) & numToChar(10) & \
         "end probeValue" into tScript
   TestAssert "CR LF lines are joined by return", __Value(tScript) is "a" & return & "b"
   replace numToChar(10) with empty in tScript
   TestAssert "CR lines are joined by return", __Value(tScript) is "a" & return & "b"
end TestLineEndings

on TestUnicode
   local tText
   put "caf" & numToCodepoint(233) && numToCodepoint(8220) & numToCodepoint(128512) & numToCodepoint(8221) into tText
   TestAssert "characters beyond ASCII", __Value("function probeValue" & return & "return " & __Quotes() & return & \
         "  " & tText & return & "  " & __Quotes() & return & "end probeValue") is tText
end TestUnicode

on TestLineNumbersAfter
   -- An error after multi-line text is reported at its own line, at run
   -- time and as the script compiles
   local tScript
   put "function probeValue" & return & "local t" & return & "put " & __Quotes() & return & "a" & return & "b" & return & \
         __Quotes() & " into t" & return & "try" & return & "get 1 / 0" & return & "catch tError" & return & \
         "return item 2 of line 1 of tError" & return & "end try" & return & "end probeValue" into tScript
   TestAssert "at run time", __Value(tScript) is 8
   put "function probeValue" & return & "local t" & return & "put " & __Quotes() & return & "a" & return & \
         __Quotes() & " into t" & return & "put 1 into" & return & "end probeValue" into tScript
   TestAssert "as it compiles", item 2 of __CompileError(tScript) is 6
end TestLineNumbersAfter

on TestDoAndValue
   local tText
   do "put " & __Quotes() & return & "  done" & return & "  " & __Quotes() & " into tText"
   TestAssert "do", tText is "done"
   TestAssert "value", value(__Quotes() & return & "v" & return & __Quotes()) is "v"
end TestDoAndValue

on TestUnreadableText
   -- 268: missing quote, at the text's first line
   local tError
   put __CompileError("function probeValue" & return & "put " & __Quotes() & return & "no closing line" & return & "end probeValue") into tError
   TestAssert "no closing line", item 1 of tError is 268
   TestAssert "at its first line", item 2 of tError is 2
   put __CompileError("function probeValue" & return & "put " & __Quotes() & return & "a" & return & "  " & __Quotes() & " into t" & return & "end probeValue") into tError
   TestAssert "a line indented less than the closing line", item 1 of tError is 268
   put __CompileError("function probeValue" & return & "put " & __Quotes() && "-- x" & return & "a" & return & __Quotes() & " into t" & return & "end probeValue") into tError
   TestAssert "anything after the opening quotes", item 1 of tError is 268
end TestUnreadableText

on TestOldMeaningsKept
   -- Free text between handlers is skipped, as it always was
   TestAssert "three quotes between handlers", __Value(__Quotes() & return & "function probeValue" & return & \
         "return 1" & return & "end probeValue" & return & __Quotes()) is 1
   -- Three quotes that end a literal are no opening
   TestAssert "a literal and two quotes", item 1 of __CompileError("on probe" & return & "put " & quote & "abc" & __Quotes() & " into t" & return & "end probe") is 302
   -- merge works out what is in [[ ]] only if it compiles, and leaves it
   -- as it is otherwise: there it is not read
   local tMerged
   put "[[" & __Quotes() & return & "x" & return & __Quotes() & "]]" into tMerged
   TestAssert "in merge's brackets", merge(tMerged) is tMerged
end TestOldMeaningsKept

private function __Quotes
   return quote & quote & quote
end __Quotes

private function __Joined pA, pB
   return pA & "+" & pB
end __Joined

-- The error the script pScript gives as it compiles (the first line of
-- the result: the code, line and column), or empty
private function __CompileError pScript
   local tButton, tError
   lock messages
   create button "OXTTextProbe"
   put it into tButton
   set the script of tButton to pScript
   put line 1 of the result into tError
   delete tButton
   unlock messages
   return tError
end __CompileError

-- The value the function probeValue of the script pScript returns, or its
-- compile error
private function __Value pScript
   local tButton, tValue
   lock messages
   create button "OXTTextProbe"
   put it into tButton
   set the script of tButton to pScript
   if the result is empty then
      dispatch function "probeValue" to tButton
      put the result into tValue
   else
      put "error:" && line 1 of the result into tValue
   end if
   delete tButton
   unlock messages
   return tValue
end __Value
