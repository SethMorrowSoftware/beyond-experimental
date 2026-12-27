script "CoreInterfaceDialogsAsked"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
What "answer" and "ask" ask of the stack that shows them, and what they make
of its answer. The dialogs here are stacks of the test's own under the names
that the engine looks for: each notes what it was given in the dialogData,
says what the test wants in it, and closes itself as soon as it opens.
*/

local sOldFileSelector, sOldColorSelector, sOldPrintSelector, sStacks

on TestSetup
   put the systemFileSelector into sOldFileSelector
   put the systemColorSelector into sOldColorSelector
   put the systemPrintSelector into sOldPrintSelector
   set the systemFileSelector to false
   set the systemColorSelector to false
   set the systemPrintSelector to false
   put empty into sStacks
end TestSetup

on TestTearDown
   repeat for each line tName in sStacks
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
   put empty into sStacks
   set the systemFileSelector to sOldFileSelector
   set the systemColorSelector to sOldColorSelector
   set the systemPrintSelector to sOldPrintSelector
   set the dialogData to empty
end TestTearDown

-- A dialog under this name that gives this answer
private command __MakeDialog pName, pAnswer
   if there is a stack pName then
      -- (one that is in use, as in the IDE, answers for itself)
      TestSkip "a dialog of the test's own", pName && "is there already"
      return false
   end if
   create stack pName
   set the script of stack pName to "on openCard" & return & \
         "set the cGiven of this stack to the dialogData" & return & \
         "set the cMode of this stack to the mode of this stack" & return & \
         "set the dialogData to the cAnswer of this stack" & return & \
         "close this stack" & return & \
         "end openCard"
   set the cAnswer of stack pName to pAnswer
   put pName & return after sStacks
   return true
end __MakeDialog

-- What a dialog is given, with "|" where the engine puts a null
private function __Readable pGiven
   replace numToChar(0) with "|" in pGiven
   replace return with "/" in pGiven
   return pGiven
end __Readable

private function __Given pName
   return __Readable(the cGiven of stack pName)
end __Given

on TestAnswerFiles
   TestSkipIfNot "desktop"
   local tName, tResult, tSomewhere
   put "File Selector" into tName
   -- (on Windows a path without a drive is on the drive of the current folder)
   put "/somewhere" into tSomewhere
   if the platform is "Win32" then put char 1 to 2 of the folder before tSomewhere
   __MakeDialog tName, "/somewhere/a.txt"
   if not the result then
      exit TestAnswerFiles
   end if

   answer file "Which one?"
   put the result into tResult
   TestAssertIs "answer file", __Given(tName), "answer file||Which one?|||"
   TestAssertIs "its answer", it & "," & tResult, "/somewhere/a.txt,"

   answer file "Which one?" with "/somewhere" titled "Open it"
   TestAssertIs "with a folder and a title", __Given(tName), "answer file|Open it|Which one?||" & tSomewhere & "|"

   answer file "Which one?" with "/somewhere" with filter "Text files,*.txt"
   TestAssertIs "with a filter", __Given(tName), "answer file||Which one?|Text files,*.txt|" & tSomewhere & "|"

   answer file "Which one?" with type "Text|txt|TEXT" or type "All|*|"
   TestAssertIs "with types", __Given(tName), "answer file||Which one?|||Text|txt|TEXT/All|*|"

   answer files "Which ones?"
   TestAssertIs "answer files", __Given(tName), "answer files||Which ones?|||"
   answer files "Which ones?" with type ("Text|txt" & return & "All|*")
   TestAssertIs "answer files with types", __Given(tName), "answer files||Which ones?|||Text|txt/All|*"

   answer folder "Where?"
   TestAssertIs "answer folder", __Given(tName), "answer folder||Where?||"
   answer folder "Where?" with "/somewhere" titled "Choose"
   TestAssertIs "with a folder and a title of its own", __Given(tName), "answer folder|Choose|Where?||" & tSomewhere
   TestAssertIs "how it is shown", the cMode of stack tName, 5

   -- nothing chosen
   set the cAnswer of stack tName to empty
   repeat for each item tCommand in "answer file,answer folder,answer files"
      put "as it was" into it
      do tCommand && quote & "Which?" & quote & return & "put the result into tResult"
      TestAssertIs tCommand && "with nothing chosen", it & "," & tResult, ",Cancel"
   end repeat
   put "as it was" into it
   answer file "Which one?" with type "Text|txt|TEXT"
   put the result into tResult
   TestAssertIs "answer file with a type and nothing chosen", it & "," & tResult, ",Cancel"
end TestAnswerFiles

on TestAskFiles
   TestSkipIfNot "desktop"
   local tName, tResult
   put "File Selector" into tName
   __MakeDialog tName, "/somewhere/a.txt"
   if not the result then
      exit TestAskFiles
   end if

   ask file "Save as?"
   put the result into tResult
   TestAssertIs "ask file", __Given(tName), "ask file||Save as?|||"
   TestAssertIs "its answer", it & "," & tResult, "/somewhere/a.txt,"
   ask file "Save as?" with "b.txt" titled "Save it"
   TestAssertIs "with a name and a title", __Given(tName), "ask file|Save it|Save as?||b.txt|"
   ask file "Save as?" with "b.txt" with filter "Text files,*.txt"
   TestAssertIs "with a filter", __Given(tName), "ask file||Save as?|Text files,*.txt|b.txt|"
   ask file "Save as?" with "b.txt" with type "Text|txt|TEXT" or type "All|*|"
   TestAssertIs "with types", __Given(tName), "ask file||Save as?||b.txt|Text|txt|TEXT/All|*|"
   TestAssertIs "its answer with types", it, "/somewhere/a.txt"
end TestAskFiles

on TestAskQuestion
   TestSkipIfNot "desktop"
   local tName, tResult
   put "Ask Dialog" into tName
   __MakeDialog tName, "my answer"
   if not the result then
      exit TestAskQuestion
   end if
   ask "Who are you?"
   put the result into tResult
   TestAssertIs "ask", __Given(tName), "ask plain||Who are you?||false"
   TestAssertIs "its answer", it & "," & tResult, "my answer,"
   ask question "Who are you?" with "Somebody" titled "Name"
   TestAssertIs "with an answer and a title", __Given(tName), "ask question|Name|Who are you?|Somebody|false"
   ask password "Say it"
   TestAssertIs "ask password", __Given(tName), "ask password||Say it|"
   ask password clear "Say it"
   TestAssertIs "ask password clear", __Given(tName), "ask clear||Say it|"
end TestAskQuestion

on TestAnswerColor
   TestSkipIfNot "desktop"
   local tName, tResult
   put "Color Chooser" into tName
   __MakeDialog tName, "10,20,30"
   if not the result then
      exit TestAnswerColor
   end if
   answer color
   put the result into tResult
   TestAssertIs "answer color", __Given(tName), "answer color||"
   -- (the engine takes the answer of a dialog that is a stack for
   -- "Cancel", whatever it is, since LiveCode 7)
   TestAssertBroken "the color that was chosen", it is "10,20,30" and tResult is empty, \
         "answer color loses what a Color Chooser stack answers"
   answer color with "255,0,128" titled "Which?"
   TestAssertIs "with a color and a title", __Given(tName), "answer color|Which?|255,0,128"
   set the cAnswer of stack tName to empty
   answer color
   put the result into tResult
   TestAssertIs "nothing chosen", it & "," & tResult, ",Cancel"
end TestAnswerColor

on TestAnswerPrinter
   TestSkipIfNot "desktop"
   local tResult
   __MakeDialog "Print Dialog", empty
   if not the result then
      exit TestAnswerPrinter
   end if
   answer printer
   put the result into tResult
   TestAssertIs "answer printer", __Given("Print Dialog"), "answer printer"
   TestAssertIs "an empty answer is a yes", it & "," & tResult, ","
   set the cAnswer of stack "Print Dialog" to "cancelled"
   answer printer
   put the result into tResult
   TestAssertIs "any other is none", it & "," & tResult, "cancelled,Cancel"

   __MakeDialog "Page Setup Dialog", empty
   if not the result then
      exit TestAnswerPrinter
   end if
   answer page setup
   put the result into tResult
   TestAssertIs "answer page setup", __Given("Page Setup Dialog"), "answer pagesetup"
   TestAssertIs "an empty answer of it", it & "," & tResult, ","
   set the cAnswer of stack "Page Setup Dialog" to "cancelled"
   answer page setup
   put the result into tResult
   TestAssertIs "any other answer of it", it & "," & tResult, "cancelled,Cancel"
end TestAnswerPrinter

on TestAnswerNotify
   TestSkipIfNot "desktop"
   local tName, tResult
   put "Answer Dialog" into tName
   __MakeDialog tName, "Yes"
   if not the result then
      exit TestAnswerNotify
   end if
   answer "Go on?" with "No" or "Yes" titled "A question"
   put the result into tResult
   TestAssertIs "answer", __Given(tName), "answer plain|A question|Go on?|No/Yes|false"
   TestAssertIs "its answer", it & "," & tResult, "Yes,"
   repeat for each item tKind in "error,information,program,question,warning"
      do "answer" && tKind && quote & "Go on?" & quote
      TestAssertIs tKind, __Given(tName), "answer" && tKind & "||Go on?||false"
   end repeat
   -- (words that are written from right to left say so)
   answer numToCodepoint(0x5E9) & numToCodepoint(0x5DC)
   TestAssertIs "from right to left", item -1 of replaceText(__Given(tName), "\|", comma), "true"
   set the cAnswer of stack tName to empty
   answer "Go on?"
   put the result into tResult
   TestAssertIs "nothing chosen", it & "," & tResult, ",Cancel"
end TestAnswerNotify

on TestADialogThatIsNotThere
   -- the engine finds no stack: "it" is what it would have asked, which
   -- a script sees in a standalone that was made without the dialogs
   TestSkipIfNot "desktop"
   if there is a stack "Ask Dialog" then
      TestSkip "no Ask Dialog", "it is there"
      exit TestADialogThatIsNotThere
   end if
   local tResult
   put "as it was" into it
   ask "Who are you?"
   put the result into tResult
   TestAssertIs "ask", __Readable(it), "ask plain||Who are you?||false"
   TestAssertIs "and no cancel", tResult, empty
end TestADialogThatIsNotThere
