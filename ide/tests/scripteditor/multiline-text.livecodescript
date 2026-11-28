script "ScriptEditorMultilineText"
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

-- OXT-Beyond: the Script Editor's formatter and multi-line text. The lines
-- of a text are the user's words, so formatting leaves the body and the
-- closer's line as they are written, and formats the code around them as
-- the one line the opener's line and the rest of the closer's make. Words
-- in a body that look like code ("end if", "on foo") change no indent.
-- An opener with no closer is an error, and its lines stay code. The
-- snippets are built with __Q() for the three quotes, so this file reads
-- the same to an engine without multi-line text.

local sStack

on TestSetup
   local tBehavior
   put TestGetIDERepositoryPath() & "/Toolset/palettes/script editor/behaviors/revsecommoneditorbehavior.livecodescript" into tBehavior
   put the name of stack tBehavior into sStack
end TestSetup

private function __Q
   return quote & quote & quote
end __Q

-- pLines with "Q" standing for three quotes and "|" for a line break
private function __Snippet pLines
   replace "Q" with __Q() in pLines
   replace "|" with return in pLines
   return pLines & return
end __Snippet

private function __Format pScript
   local tResult
   dispatch "scriptFormatSnippet" to sStack with pScript
   put the result into tResult
   -- as the indentation tests do: the snippet's last return may go
   if the last char of tResult is not return then
      put return after tResult
   end if
   return tResult
end __Format

private command __AssertFormats pDescription, pInput, pExpected
   local tResult
   put __Format(__Snippet(pInput)) into tResult
   TestAssert pDescription, tResult is __Snippet(pExpected)
   if tResult is not __Snippet(pExpected) then
      TestDiagnostic tResult
   end if
end __AssertFormats

on TestBodyAndCloserKeptAsWritten
   __AssertFormats "body and closer lines are kept as written", \
         "on mouseUp|put Q|     keep this|  end if| -- not a comment|   Q into tText|put tText|end mouseUp", \
         "on mouseUp|   put Q|     keep this|  end if| -- not a comment|   Q into tText|   put tText|end mouseUp"
end TestBodyAndCloserKeptAsWritten

on TestCodeAroundText
   __AssertFormats "the opener's line and the closer's rest are one line of code", \
         "on mouseUp|if tText is Q|a| Q then|beep|end if|end mouseUp", \
         "on mouseUp|   if tText is Q|a| Q then|      beep|   end if|end mouseUp"
end TestCodeAroundText

on TestHandlerWordsInText
   __AssertFormats "handler words in a body start or end nothing", \
         "on mouseUp|put Q|end mouseUp|on foo|Q into t|put t|end mouseUp", \
         "on mouseUp|   put Q|end mouseUp|on foo|Q into t|   put t|end mouseUp"
end TestHandlerWordsInText

on TestTextsInARow
   __AssertFormats "a closer's line can open the next text", \
         "on mouseUp|put Q|a|Q & Q|b|Q into t|if t then|beep|end if|end mouseUp", \
         "on mouseUp|   put Q|a|Q & Q|b|Q into t|   if t then|      beep|   end if|end mouseUp"
end TestTextsInARow

on TestTextAtTheTopLevel
   __AssertFormats "a text outside any handler", \
         "constant kText = Q|  on foo|  Q|on foo|put kText|end foo", \
         "constant kText = Q|  on foo|  Q|on foo|   put kText|end foo"
end TestTextAtTheTopLevel

on TestUnclosedOpenerIsCode
   __AssertFormats "an opener with no closer leaves its lines code", \
         "on mouseUp|put Q|if x then|beep|end if|end mouseUp", \
         "on mouseUp|   put Q|   if x then|      beep|   end if|end mouseUp"
end TestUnclosedOpenerIsCode

on TestQuotesInCommentsAndStrings
   __AssertFormats "three quotes in a line comment open nothing", \
         "on mouseUp|-- Q|if x then|Q|end if|end mouseUp", \
         "on mouseUp|   -- Q|   if x then|      Q|   end if|end mouseUp"
   __AssertFormats "three quotes in a block comment open nothing", \
         "on mouseUp|/* Q|*/|if x then|Q|end if|end mouseUp", \
         "on mouseUp|   /* Q|   */|   if x then|      Q|   end if|end mouseUp"
   __AssertFormats "three quotes ending a string with more after them open nothing", \
         "on mouseUp|put " & quote & "a" & quote & " & " & quote & "Q" & quote & " into t|if x then|Q|end if|end mouseUp", \
         "on mouseUp|   put " & quote & "a" & quote & " & " & quote & "Q" & quote & " into t|   if x then|      Q|   end if|end mouseUp"
end TestQuotesInCommentsAndStrings

on TestScriptWithoutTextUnchanged
   -- the formatter's old path: no three quotes in a row anywhere
   __AssertFormats "a script with no text formats as before", \
         "on mouseUp|put " & quote & "a" & quote & quote & " into t|if t then|beep|end if|end mouseUp", \
         "on mouseUp|   put " & quote & "a" & quote & quote & " into t|   if t then|      beep|   end if|end mouseUp"
end TestScriptWithoutTextUnchanged
