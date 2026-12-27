script "CoreExecutionThereIs"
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

/*
"there is a ..." and "there is not a ...", of an object, a file, a folder and a process,
and what the compiler says when a part of it is missing.
*/

local sFolder

on TestTeardown
   if exists(stack "There Is") then delete stack "There Is"
   if sFolder is not empty then
      TestRemoveFolder sFolder
      put empty into sFolder
   end if
end TestTeardown

-- Both, which have to say the opposite of each other
private command _AssertThereIs pWhat, pIsThere
   set the defaultStack to "There Is"
   TestAssertIs "there is a" && pWhat, value("there is a" && pWhat), pIsThere
   TestAssertIs "there is not a" && pWhat, value("there is not a" && pWhat), not pIsThere
   TestAssertIs "there is no" && pWhat, value("there is no" && pWhat), not pIsThere
end _AssertThereIs

on TestThereIsAnObject
   create invisible stack "There Is"
   create button "Here" in card 1 of stack "There Is"
   create field "Text" in card 1 of stack "There Is"
   put "a,b,c" into field "Text" of card 1 of stack "There Is"
   _AssertThereIs "button" && quote & "Here" & quote, true
   _AssertThereIs "button 1", true
   _AssertThereIs "button 2", false
   _AssertThereIs "button" && quote & "Elsewhere" & quote, false
   _AssertThereIs "field 1 of this card", true
   _AssertThereIs "card 1", true
   _AssertThereIs "card 2", false
   _AssertThereIs "stack" && quote & "There Is" & quote, true
   _AssertThereIs "stack" && quote & "There Is Not" & quote, false
   _AssertThereIs "group 1 of card 1 of stack" && quote & "There Is Not" & quote, false
   -- (a part of a text in an object asks for the object)
   _AssertThereIs "item 2 of field 1", true
   _AssertThereIs "item 9 of field 1", true
   _AssertThereIs "item 2 of field 2", false
end TestThereIsAnObject

on TestThereIsAFile
   TestSkipIfNot "write"
   create invisible stack "There Is"
   put TestMakeFolder() into sFolder
   put "a" into url ("binfile:" & sFolder & "/a.txt")
   local tFile, tFolder, tNone
   put quote & sFolder & "/a.txt" & quote into tFile
   put quote & sFolder & quote into tFolder
   put quote & sFolder & "/none" & quote into tNone

   _AssertThereIs "file" && tFile, true
   _AssertThereIs "file" && tFolder, false
   _AssertThereIs "file" && tNone, false
   _AssertThereIs "folder" && tFolder, true
   _AssertThereIs "folder" && tFile, false
   _AssertThereIs "folder" && tNone, false
   _AssertThereIs "directory" && tFolder, true
   _AssertThereIs "directory" && tFile, false
   -- The name ends where an operator comes, unless it is in brackets
   _AssertThereIs "file (" & tFolder && "&" && quote & "/a.txt" & quote & ")", true
   TestAssertIs "without brackets", value("there is a file" && tFolder && "&" && quote & "/a.txt" & quote), "false/a.txt"

   -- A url is asked for as a folder is, as in every engine before
   _AssertThereIs "url" && tFolder, true
   _AssertThereIs "url" && tFile, false
   _AssertThereIs "url" && quote & "file:" & sFolder & "/a.txt" & quote, false
end TestThereIsAFile

on TestThereIsAProcess
   TestSkipIfNot "desktop"
   create invisible stack "There Is"
   local tProcess
   if the platform is "Win32" then
      put "cmd.exe" into tProcess
   else
      put "/bin/cat" into tProcess
   end if
   -- It is one that this engine has opened, by the name that it was opened with
   _AssertThereIs "process" && quote & tProcess & quote, false
   open process tProcess for binary update
   _AssertThereIs "process" && quote & tProcess & quote, true
   _AssertThereIs "process" && quote & "another" & quote, false
   close process tProcess
end TestThereIsAProcess

on _AFileWithoutAName
   get there is a file (1 / 0)
end _AFileWithoutAName

on _AButtonWithoutANumber
   get there is a button (1 / 0)
end _AButtonWithoutANumber

on TestThereIsWithAnError
   local tError, tCodes, tLine
   try
      _AFileWithoutAName
   catch tError
   end try
   repeat for each line tLine in line 1 to 4 of tError
      put item 1 of tLine & space after tCodes
   end repeat
   -- (divided by zero, in brackets, in "there is", in "get")
   TestAssertIs "a file whose name cannot be worked out is an error", tCodes, "153 239 591 223 "
   put "no error" into tError
   try
      _AButtonWithoutANumber
   catch tError
   end try
   TestAssertIs "a button that cannot be looked for is not there", tError, "no error"
end TestThereIsWithAnError

-- What is wrong with a statement: number, line and column of each error
private function _ErrorsOf pStatement
   local tErrors, tLine, tShort
   lock messages
   create invisible stack "There Is"
   set the script of stack "There Is" to "on x" & return & pStatement & return & "end x"
   put the result into tErrors
   delete stack "There Is"
   unlock messages
   repeat for each line tLine in tErrors
      if tShort is not empty then put space after tShort
      put tLine after tShort
   end repeat
   return tShort
end _ErrorsOf

on TestThereIsIncomplete
   TestAssertIs "without is", _ErrorsOf("get there a button 1"), "417,2,5 147,2,5 166,2,5 165,2,5"
   TestAssertIs "without an object", _ErrorsOf("get there is a"), "418,2,11 147,2,11 166,2,11 165,2,11"
   TestAssertIs "not, without an object", _ErrorsOf("get there is not a"), "418,2,14 147,2,14 166,2,14 165,2,14"
   TestAssertIs "a file without a name", _ErrorsOf("get there is a file"), \
         "114,2,14 416,2,14 147,2,14 166,2,14 165,2,14"
   TestAssertIs "a card without a number", _ErrorsOf("get there is a card"), \
         "114,2,14 43,2,14 418,2,14 147,2,14 166,2,14 165,2,14"
   TestAssertIs "of what is no object", _ErrorsOf("get there is a nonsense 1"), "173,2,16,1 165,2,16,1"
   TestAssertIs "with all that it needs", _ErrorsOf("get there is a button 1 and there is not a card 2"), empty
   TestAssertIs "in brackets", _ErrorsOf("get (there is a file " & quote & "a" & quote & ")"), empty
end TestThereIsIncomplete
