script "TestXTalkAssistantScripts"
-- OXT-Beyond: tests of the library that reads, searches and changes scripts
-- in parts, for the xTalk Assistant and the xTalk MCP Bridge
-- (ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant-scripts.livecodescript),
-- loaded with the core and the build library as the plugins load it. What
-- the bridge's tools say with it is tested in tests/lcs/mcpbridge/tools,
-- and what the assistant's do in plugin, beside this file. Here: that a
-- part of a script is what was asked for, that an edit changes the lines it
-- names and no other, and that what is different between two scripts is
-- told whole, in order and with the lines' numbers.

constant kUserStack = "xtaTestScripts"

on TestSetup
   local tFolder
   put TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant" into tFolder
   start using stack (tFolder & "/xtalkassistant-core.livecodescript")
   start using stack (tFolder & "/xtalkassistant-build.livecodescript")
   start using stack (tFolder & "/xtalkassistant-scripts.livecodescript")
end TestSetup

on TestTeardown
   if there is a stack kUserStack then
      delete stack kUserStack
   end if
end TestTeardown

-- A stack with a button "Go", whose script is pScript
private function TestStackWith pScript
   lock messages
   create invisible stack kUserStack
   create button "Go" in card 1 of stack kUserStack
   unlock messages
   set the script of button "Go" of card 1 of stack kUserStack to pScript
   return the long id of stack kUserStack
end TestStackWith

-- The script of the button "Go" of pStack, without the return the engine
-- ends a script with
private function TestScriptOf pStack
   local tScript
   put the script of button "Go" of pStack into tScript
   if the last char of tScript is return then
      delete the last char of tScript
   end if
   return tScript
end TestScriptOf

-- What a tool is given for the button "Go" of pStack
private function TestFound pStack
   return xtaScriptObject("", the short id of button "Go" of pStack, pStack)
end TestFound

-- A call's input: pText with quotes for its backquotes
private function TestInput pText
   replace "`" with quote in pText
   return xtaJsonParse(pText)
end TestInput

-- pText with a new line wherever it has a bar
private function TestLines pText
   replace "|" with return in pText
   return pText
end TestLines

-- What xtaScriptDiff finds, as text: a line for each entry, with its kind,
-- the two numbers and the text
private function TestDiffText pOld, pNew, pContext
   local tDiff, tIndex, tText
   put xtaScriptDiff(TestLines(pOld), TestLines(pNew), pContext) into tDiff
   repeat with tIndex = 1 to tDiff["count"]
      put tDiff["lines"][tIndex]["kind"] & tDiff["lines"][tIndex]["old"] & slash & tDiff["lines"][tIndex]["new"] & ":" & \
            tDiff["lines"][tIndex]["text"] & "|" after tText
   end repeat
   return "+" & tDiff["added"] && "-" & tDiff["removed"] && tText
end TestDiffText

private function TestSame pA, pB
   set the caseSensitive to true
   return ("t" & pA) is ("t" & pB)
end TestSame

--------------------------------------------------------------------------------
-- The object, and reading

on TestTheObjectAToolNames
   local tStack, tFound
   put TestStackWith(TestLines("on mouseUp|end mouseUp")) into tStack
   put TestFound(tStack) into tFound
   TestAssert "a control by its id", tFound["object"] is the long id of button "Go" of tStack and tFound["stack"] is tStack \
         and tFound["label"] begins with ("the button" && quote & "Go" & quote) and tFound["problem"] is empty
   put xtaScriptObject(kUserStack, "stack", empty) into tFound
   TestAssert "the stack itself", tFound["object"] is tStack and tFound["label"] is ("the stack" && quote & kUserStack & quote)
   put xtaScriptObject("", 0, tStack) into tFound
   TestAssert "no object has the id 0", tFound["object"] is empty and tFound["problem"] contains "whole number from 1" and tFound["noStack"] is not true
   put xtaScriptObject("", 98765, tStack) into tFound
   TestAssert "an id that is not there", tFound["object"] is empty and tFound["problem"] contains "no card or control with the id 98765"
   put xtaScriptObject("xtaTestNoSuchStack", "", tStack) into tFound
   TestAssert "a stack that is not there is said to be the problem", tFound["noStack"] is true and tFound["problem"] is not empty
end TestTheObjectAToolNames

on TestReadingPartOfAScript
   local tStack, tRead
   put TestStackWith(TestLines("local sA||on mouseUp|  beep|end mouseUp||function two|  return 2|end two|")) into tStack
   put xtaReadScript(TestFound(tStack), TestInput("{`handler`:`TWO`}")) into tRead
   TestDiagnostic tRead["text"]
   TestAssert "a handler by its name", tRead["ok"] is true and tRead["text"] contains TestLines("7: function two|8:   return 2|9: end two")
   TestAssert "and nothing else of the script", not (tRead["text"] contains "beep")
   TestAssert "with the lines it is", tRead["ranges"] is ("7,9" & return)
   put xtaReadScript(TestFound(tStack), TestInput("{`from_line`:2,`to_line`:4}")) into tRead
   TestAssert "lines, the empty one at the start too", tRead["ok"] is true and tRead["text"] contains TestLines("Lines 2 to 4:|2: |3: on mouseUp|4:   beep")
   TestAssert "it says there is more", tRead["text"] contains "read on with from_line 5"
   put xtaReadScript(TestFound(tStack), TestInput("{`from_line`:5,`to_line`:6}")) into tRead
   TestAssert "an empty line at the end of the part is there", tRead["text"] contains TestLines("5: end mouseUp|6: |(3 more lines")
   put xtaReadScript(TestFound(tStack), TestInput("{}")) into tRead
   TestAssert "the whole, with its handlers first", tRead["text"] contains TestLines("Its handlers:|- on mouseUp, lines 3 to 5|- function two, lines 7 to 9|Lines 1 to 9:|1: local sA")
   put xtaReadScript(TestFound(tStack), TestInput("{`handler`:`three`}")) into tRead
   TestAssert "a handler that is not there: those that are", tRead["ok"] is false and tRead["text"] contains "- on mouseUp, lines 3 to 5"
   put xtaReadScript(TestFound(tStack), TestInput("{`from_line`:40}")) into tRead
   TestAssert "past the end", tRead["ok"] is false and tRead["text"] contains "has 9 lines"
end TestReadingPartOfAScript

on TestALongScriptIsReadInWholeLines
   local tStack, tScript, tIndex, tRead, tNext, tAll, tLine, tParts
   repeat with tIndex = 1 to 1200
      put "on number" & tIndex & return & "  -- " & tIndex & " of a script that is too long for one answer" & return & "end number" & tIndex & return after tScript
   end repeat
   put TestStackWith(tScript) into tStack
   put 1 into tNext
   put 0 into tParts
   repeat while tNext is not empty and tParts < 40
      add 1 to tParts
      put xtaReadScript(TestFound(tStack), TestInput("{`from_line`:" & tNext & "}")) into tRead
      repeat for each line tLine in tRead["text"]
         if word 1 of tLine is (tNext & ":") then
            put char (offset(":", tLine) + 2) to -1 of tLine & return after tAll
            add 1 to tNext
         end if
      end repeat
      if tNext is not tRead["to"] + 1 then
         exit repeat
      end if
      if tRead["to"] is 3600 then
         put empty into tNext
      end if
   end repeat
   TestAssert "its parts follow on from each other", tNext is empty and tParts > 3
   TestAssert "and are the script", TestSame(tAll, tScript)
end TestALongScriptIsReadInWholeLines

--------------------------------------------------------------------------------
-- An edit

on TestAnEditOfAHandler
   local tStack, tScript, tEdit, tPlan
   put TestLines("local sA||on mouseUp|  beep|end mouseUp||function two|  return 2|end two") into tScript
   put TestStackWith(tScript) into tStack
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`mouseUp`,`code`:`on mouseUp pButton\n  put pButton\nend mouseUp\n`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "a handler in place of the one of its name", tEdit["ok"] is true and \
         TestSame(tEdit["new"], TestLines("local sA||on mouseUp pButton|  put pButton|end mouseUp||function two|  return 2|end two"))
   TestAssert "what the script was, and the handler", TestSame(line 1 to -1 of tEdit["old"], tScript) and tEdit["handler"] is "mouseUp" \
         and TestSame(tEdit["was"], TestLines("on mouseUp|  beep|end mouseUp"))
   TestAssert "as a question asks it, and as it is told", tEdit["ask"] begins with "Change the handler mouseUp in the script of the button" \
         and tEdit["what"] begins with "Replaced the handler mouseUp in the script of the button"
   -- Nothing is changed until the batch is applied
   TestAssert "nothing is changed yet", TestSame(TestScriptOf(tStack), tScript)
   put xtaBuildPlan(tEdit["batch"], tEdit["stack"]) into tPlan
   TestDiagnostic tPlan["problems"]
   get xtaBuildApply(tPlan)
   TestAssert "the batch sets the script", tPlan["ok"] is true and TestSame(TestScriptOf(tStack), tEdit["new"])

   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`three`,`code`:`on three\nend three`}")) into tEdit
   TestAssert "one the script has not goes to its end", tEdit["ok"] is true and tEdit["new"] ends with TestLines("end two||on three|end three") \
         and tEdit["was"] is empty and tEdit["ask"] begins with "Add the handler three to the script of"
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`mouseUp`,`delete`:true}")) into tEdit
   TestAssert "one deleted goes with the empty line after it", TestSame(tEdit["new"], TestLines("local sA||function two|  return 2|end two")) \
         and tEdit["ask"] begins with "Delete the handler mouseUp from the script of"
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`mouseUp`,`code`:`on mouseUp\nend mouseUp\non more\nend more`}")) into tEdit
   TestAssert "code with two handlers is refused", tEdit["ok"] is false and tEdit["problem"] contains "code must be the one handler mouseUp" and tEdit["batch"] is empty
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`mouseUp`}")) into tEdit
   TestAssert "and none at all", tEdit["ok"] is false and tEdit["problem"] contains "give the handler's new text as code"
   xtaBuildCleanup
end TestAnEditOfAHandler

on TestAnEditOfLines
   local tStack, tScript, tEdit
   put TestLines("local sA||on mouseUp|  beep|end mouseUp") into tScript
   put TestStackWith(tScript) into tStack
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:1,`to_line`:1,`old_text`:`local sA  `,`code`:`local sA, sC`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "lines that read as told, but for spaces at their ends", tEdit["ok"] is true \
         and TestSame(tEdit["new"], TestLines("local sA, sC||on mouseUp|  beep|end mouseUp")) and tEdit["handler"] is empty
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:1,`to_line`:1,`old_text`:`local SA`,`code`:`local sB`}")) into tEdit
   TestAssert "lines that read otherwise, even in their case, are left", tEdit["ok"] is false and tEdit["problem"] contains "1: local sA"
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:1,`to_line`:2,`old_text`:`local sA\n`,`code`:``}")) into tEdit
   TestAssert "an empty code deletes them", tEdit["ok"] is true and TestSame(tEdit["new"], TestLines("on mouseUp|  beep|end mouseUp"))
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:1,`to_line`:1,`code`:`x`}")) into tEdit
   TestAssert "no old_text, no edit", tEdit["ok"] is false and tEdit["problem"] contains "give old_text"
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:4,`to_line`:9,`old_text`:`x`,`code`:`x`}")) into tEdit
   TestAssert "past the end", tEdit["ok"] is false and tEdit["problem"] contains "it has 5 lines"
end TestAnEditOfLines

-- An old script uses variables it does not declare, has lines outside its
-- handlers and a handler twice, and the engine takes it. An edit is held
-- to what it brings itself.
on TestAnEditOfAnOldScript
   local tStack, tScript, tEdit, tPlan
   put TestLines("put 1 into x||on mouseUp|  put 1 into tOne|  doIt|end mouseUp||on doIt|  beep|end doIt||on doIt|  beep 2|end doIt||on last|  beep|end last") into tScript
   put TestStackWith(tScript) into tStack
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`last`,`code`:`on last\n  beep 3\nend last`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "another handler of it is changed", tEdit["ok"] is true and TestSame(line -2 of tEdit["new"], "  beep 3")
   put xtaBuildPlan(tEdit["batch"], tEdit["stack"], true) into tPlan
   get xtaBuildApply(tPlan)
   TestAssert "and set", tPlan["ok"] is true and TestSame(TestScriptOf(tStack), tEdit["new"])
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:1,`to_line`:1,`old_text`:`put 1 into x`,`delete`:true}")) into tEdit
   TestAssert "lines that move the rest are no new mistakes", tEdit["ok"] is true
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`last`,`code`:`on last\n  put 3 into tThree\nend last`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "a variable that the new code does not declare is one, by its line in the whole script", tEdit["ok"] is false \
         and tEdit["problem"] contains "line 17," and tEdit["problem"] contains "tThree" and not (tEdit["problem"] contains "tOne")
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:4,`to_line`:4,`old_text`:`  put 1 into tOne`,`code`:`  put 2 into tOne`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "in a handler that had such a variable before, it is let be", tEdit["ok"] is true
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`from_line`:15,`to_line`:15,`old_text`:``,`code`:`put 2 into y`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "one more line outside the handlers is a mistake", tEdit["ok"] is false and tEdit["problem"] contains "line 15:" and not (tEdit["problem"] contains "line 1:")
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`last`,`code`:`on last\n  repeat 3 times\nend last`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "and so is what does not compile", tEdit["ok"] is false and tEdit["problem"] contains "with this edit, the script would have mistakes"

   -- What the script declares outside its handlers is declared
   put TestStackWith(TestLines("local sOne|constant kTwo = 2||on mouseUp|  put 1 into tOne|end mouseUp||on last|  beep|end last")) into tStack
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`last`,`code`:`on last\n  put kTwo into sOne\nend last`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "the script's own variables and constants are known", tEdit["ok"] is true
   xtaBuildCleanup
end TestAnEditOfAnOldScript

-- What comes of editing pScript (bars for its line ends) with pInput: the
-- script it would be, with bars, or "refused:" and why
private function TestEdited pScript, pInput
   local tEdit, tStack
   if there is a stack kUserStack then
      delete stack kUserStack
   end if
   put TestStackWith(TestLines(pScript)) into tStack
   put xtaScriptEditPlan(TestFound(tStack), TestInput(pInput)) into tEdit
   if tEdit["ok"] is not true then
      return "refused:" && tEdit["problem"]
   end if
   put tEdit["new"] into tEdit
   replace return with "|" in tEdit
   return tEdit
end TestEdited

-- The handlers xtaHandlers finds in pScript, as "name from-to" separated by
-- commas, with "?" after one whose end line is not found
private function TestHandlers pScript
   local tLine, tOut
   set the itemDelimiter to tab
   repeat for each line tLine in xtaHandlers(TestLines(pScript))
      put item 2 of tLine && item 3 of tLine & "-" & item 4 of tLine after tOut
      if item 5 of tLine is not empty then
         put "?" after tOut
      end if
      put ", " after tOut
   end repeat
   delete char -2 to -1 of tOut
   return tOut
end TestHandlers

private command TestAssertHandlers pWhat, pScript, pExpected
   local tFound
   replace "\t" with tab in pScript
   replace "`" with quote in pScript
   put TestHandlers(pScript) into tFound
   if tFound is not pExpected then
      TestDiagnostic pWhat & ":" && tFound
   end if
   TestAssert pWhat, tFound is pExpected
end TestAssertHandlers

-- Where a handler begins and ends, as the engine takes it. One read wrong
-- took the handlers after it along when it was replaced.
on TestWhereAHandlerEnds
   TestAssertHandlers "a property with a key", "getProp cFoo[pKey]|  return 1|end cFoo||setProp cFoo[pKey] pValue|  beep|end cFoo||on two|end two", "cFoo 1-3, cFoo 5-7, two 9-10"
   TestAssertHandlers "a comment right after the name", "on one|  beep|end one--done||on two--it|end two//||function three(a)|end three# x", "one 1-3, two 5-6, three 8-9"
   TestAssertHandlers "all on one line", "on one; beep; end one|on two|  beep; end two|on three|end three", "one 1-1, two 2-3, three 4-5"
   TestAssertHandlers "end in a string is not its end", "on one|  put `a; end one` & `; end one`|  beep -- ; end one|end one|on two|end two", "one 1-4, two 5-6"
   TestAssertHandlers "a name on the next line", "on \|  one|  beep|end one|private function \|   two pA|   return pA|end two", "one 1-4, two 5-8"
   TestAssertHandlers "a line that goes on is not a handler's first", "on one|  put 1 \|    after x|  beep|end one|on two|end two", "one 1-5, two 6-7"
   TestAssertHandlers "tabs and upper case", "On mouseUp|  beep|END\tMOUSEUP\t-- x|on two|end two", "mouseUp 1-3, two 4-5"
   TestAssertHandlers "one with no end line ends before the next", "on one|  beep|end onee||on two|end two", "one 1-4?, two 5-6"
   TestAssertHandlers "one that the script ends in", "on one|end one|on two|  beep", "one 1-2, two 3-4?"
   TestAssertHandlers "what is in a text over several lines is no code", "on one|  put ```|on two|end one|  ``` into x|end one|on three|end three", "one 1-6, three 7-8"
   TestAssert "the index says which has no end", xtaHandlerIndex(xtaHandlers(TestLines("on one|  beep|end onee||on two|end two"))) contains \
         "- on one, lines 1 to 4 (its end line is not found)"
end TestWhereAHandlerEnds

on TestAnEditLeavesTheHandlersAfterItAlone
   TestAssert "after a property with a key", TestEdited("getProp cFoo[pKey]|  return 1|end cFoo||on two|  beep|end two", "{`handler`:`cFoo[pKey]`,`code`:`getProp cFoo[pKey]\n  return 2\nend cFoo`}") \
         is "getProp cFoo[pKey]|  return 2|end cFoo||on two|  beep|end two"
   TestAssert "after an end with a comment at it", TestEdited("on one|  beep|end one--done||on two|  beep|end two", "{`handler`:`one`,`code`:`on one\n  beep 2\nend one`}") \
         is "on one|  beep 2|end one||on two|  beep|end two"
   get TestEdited("on one|  beep|end onee||on two|  beep|end two", "{`handler`:`one`,`code`:`on one\n  beep 2\nend one`}")
   TestDiagnostic it
   TestAssert "one with no end line is not replaced by its name", it begins with "refused:" and it contains "begins at line 1" and it contains "from_line"
   TestAssert "but by its lines", TestEdited("on one|  beep|end onee||on two|  beep|end two", "{`from_line`:3,`to_line`:3,`old_text`:`end onee`,`code`:`end one`}") \
         is "on one|  beep|end one||on two|  beep|end two"
end TestAnEditLeavesTheHandlersAfterItAlone

-- An edit is held to the mistakes it brings: a variable that other handlers
-- need and that is not declared any more is one, wherever they are
on TestAnEditThatTakesADeclarationAwayIsRefused
   local tCount, tMax
   put "local sCount||on up|  add 1 to sCount|end up||function howMany|  return sCount|end howMany" into tCount
   get TestEdited(tCount, "{`from_line`:1,`to_line`:1,`old_text`:`local sCount`,`delete`:true}")
   TestDiagnostic it
   TestAssert "a script local that is used", it begins with "refused:" and it contains "sCount"
   put "constant kMax = 5||on up|  if 3 > kMax then beep|end up" into tMax
   TestAssert "a constant under a new name", TestEdited(tMax, "{`from_line`:1,`to_line`:1,`old_text`:`constant kMax = 5`,`code`:`constant kMost = 5`}") begins with "refused:"
   TestAssert "in a script that has other undeclared names, too", TestEdited(tCount & "||on old|  put 1 into tOne|end old", \
         "{`from_line`:1,`to_line`:1,`old_text`:`local sCount`,`delete`:true}") begins with "refused:"
   TestAssert "a name used above where it is declared", TestEdited("on one|  beep|end one||local sX||on two|  put 5 into sX|end two", \
         "{`handler`:`one`,`code`:`on one\n  put sX + 1 into sX\nend one`}") begins with "refused:"
   TestAssert "a declaration that nothing needs can go", TestEdited("local sNone||on up|  beep|end up", \
         "{`from_line`:1,`to_line`:1,`old_text`:`local sNone`,`delete`:true}") is "|on up|  beep|end up"
end TestAnEditThatTakesADeclarationAwayIsRefused

-- What an old script had already does not stand in the way
on TestWhatAnOldScriptHadIsLetBe
   local tOld
   put "on doIt|  put 1 into tOne|end doIt" into tOld
   TestAssert "another handler, where one is defined twice", TestEdited(tOld & "||on doIt|  beep|end doIt||on last|  beep|end last", \
         "{`handler`:`last`,`code`:`on last\n  beep 3\nend last`}") ends with "beep 3|end last"
   TestAssert "the other way round, too", TestEdited("on doIt|  beep|end doIt||" & tOld & "||on last|  beep|end last", \
         "{`handler`:`last`,`code`:`on last\n  beep 3\nend last`}") ends with "beep 3|end last"
   TestAssert "on made command", TestEdited(tOld, "{`handler`:`doIt`,`code`:`command doIt\n  put 1 into tOne\nend doIt`}") is "command doIt|  put 1 into tOne|end doIt"
   TestAssert "a handler given another name", TestEdited(tOld, \
         "{`from_line`:1,`to_line`:3,`old_text`:`on doIt\n  put 1 into tOne\nend doIt`,`code`:`on doThat\n  put 1 into tOne\nend doThat`}") is "on doThat|  put 1 into tOne|end doThat"
   get TestEdited(tOld & "||on last|  beep|end last", "{`handler`:`last`,`code`:`on last\n  put 2 into tTwo\nend last`}")
   TestAssert "but another name in another handler is the edit's", it begins with "refused:" and it contains "tTwo"
   get TestEdited("put 1 into x|put 2 into x|put 3 into x||on last|  beep|end last", "{`from_line`:7,`to_line`:7,`old_text`:`end last`,`code`:`end last\n\nput 77 into zz`}")
   TestDiagnostic it
   TestAssert "so is a fourth line outside any handler", it begins with "refused:" and it contains "1 more line outside any handler than before"
end TestWhatAnOldScriptHadIsLetBe

-- A stack imported from HyperCard may have a handler with the name of a
-- command, which other stacks may not
on TestAnEditInAHyperCardStack
   local tStack, tScript, tEdit
   put TestLines("on doMenu pItem|  pass doMenu|end doMenu||on two|  beep|end two") into tScript
   put TestStackWith("on two" & return & "end two") into tStack
   set the hyperTalkCompatible of tStack to true
   set the script of button "Go" of tStack to tScript
   if the result is not empty then
      TestSkip "a handler named doMenu", "this engine takes none:" && line 1 of the result
      exit TestAnEditInAHyperCardStack
   end if
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`two`,`code`:`on two\n  beep 2\nend two`}")) into tEdit
   TestDiagnostic tEdit["problem"]
   TestAssert "another handler of it is edited", tEdit["ok"] is true
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`doMenu`,`code`:`on doMenu pItem\n  beep\n  pass doMenu\nend doMenu`}")) into tEdit
   TestAssert "and that one", tEdit["ok"] is true
   set the hyperTalkCompatible of tStack to false
   put xtaScriptEditPlan(TestFound(tStack), TestInput("{`handler`:`two`,`code`:`on two\n  beep 2\nend two`}")) into tEdit
   TestAssert "in any other stack the engine says no", tEdit["ok"] is not true
end TestAnEditInAHyperCardStack

on TestAnEditOfEmptyLines
   local tScript
   put "|-- a|-- b|on one|  beep|end one||" into tScript
   TestAssert "an empty first line stays", TestEdited(tScript, "{`from_line`:2,`to_line`:2,`old_text`:`-- a`,`delete`:true}") begins with "|-- b|on one"
   TestAssert "a line made an empty one", TestEdited(tScript, "{`from_line`:2,`to_line`:2,`old_text`:`-- a`,`code`:`\n`}") begins with "||-- b|on one"
   TestAssert "no text at all takes the line away", TestEdited(tScript, "{`from_line`:2,`to_line`:2,`old_text`:`-- a`,`code`:``}") begins with "|-- b|on one"
end TestAnEditOfEmptyLines

-- One handler can be longer than what a call gives at once
on TestALongHandlerIsReadInParts
   local tStack, tScript, tLine, tRead, tTo
   put "on one" & return into tScript
   repeat with tLine = 1 to 2000
      put "   put" && quote & "a line of some length, number" && tLine & quote && "into tText" & return after tScript
   end repeat
   put "end one" & return & "on two" & return & "end two" after tScript
   put TestStackWith(tScript) into tStack
   put xtaReadScript(TestFound(tStack), TestInput("{`handler`:`one`}")) into tRead
   put item 2 of line 1 of tRead["ranges"] into tTo
   TestDiagnostic the number of chars of tRead["text"] && tTo
   TestAssert "not all of it", tRead["ok"] is true and tTo < 2002 and the number of chars of tRead["text"] < the number of chars of tScript
   TestAssert "it says where to go on", tRead["text"] contains ("It goes on to line 2002: read on with from_line" && tTo + 1)
end TestALongHandlerIsReadInParts

on TestSearchingScripts
   local tStack, tFound, tPattern
   put TestStackWith(TestLines("on mouseUp|  doThing 1|end mouseUp||on doThing|end doThing")) into tStack
   put xtaSearchPattern(TestInput("{`text`:`DOTHING`}")) into tPattern
   put xtaSearchScripts(tPattern, tStack) into tFound
   TestDiagnostic tFound["text"]
   TestAssert "each line, with where it is", tFound["count"] is 3 and tFound["text"] contains "line 2 (in on mouseUp): doThing 1" \
         and tFound["text"] contains "line 5 (in on doThing, defines it)"
   put xtaSearchPattern(TestInput("{`text`:``}")) into tPattern
   TestAssert "nothing to find", tPattern["problem"] is "Give the text to find."
   put xtaSearchPattern(TestInput("{`text`:`(`,`regex`:true}")) into tPattern
   TestAssert "a pattern that cannot be read", tPattern["problem"] contains "not a regular expression"
end TestSearchingScripts

--------------------------------------------------------------------------------
-- What is different

on TestWhatIsDifferent
   TestAssert "nothing", TestDiffText("a|b", "a|b") is "+0 -0 "
   TestAssert "nothing, twice nothing", TestDiffText("", "") is "+0 -0 "
   TestAssert "a line for another", TestDiffText("a|b|c", "a|x|c") is "+1 -1  1/1:a|-2/:b|+/2:x| 3/3:c|"
   TestAssert "a line put in", TestDiffText("a|c", "a|b|c") is "+1 -0  1/1:a|+/2:b| 2/3:c|"
   TestAssert "a line taken out", TestDiffText("a|b|c", "a|c") is "+0 -1  1/1:a|-2/:b| 3/2:c|"
   TestAssert "a new script", TestDiffText("", "a||b") is "+3 -0 +/1:a|+/2:|+/3:b|"
   TestAssert "a script emptied", TestDiffText("a|b", "") is "+0 -2 -1/:a|-2/:b|"
   -- All that is taken out of one place comes before what is put in there
   TestAssert "the old lines first, then the new", TestDiffText("a|b|c|d", "a|x|y|d") is "+2 -2  1/1:a|-2/:b|-3/:c|+/2:x|+/3:y| 4/4:d|"
end TestWhatIsDifferent

on TestLinesAreComparedAsText
   TestAssert "a case is a difference", TestDiffText("put 1 into tA", "put 1 into ta") begins with "+1 -1"
   TestAssert "so is how a number is written", TestDiffText("1.0", "1") begins with "+1 -1"
   TestAssert "and the spaces before a line", TestDiffText("  beep", "   beep") begins with "+1 -1"
   TestAssert "a tab is not lost", TestDiffText("a", "a" & tab & "b") is ("+1 -1 -1/:a|+/1:a" & tab & "b|")
end TestLinesAreComparedAsText

on TestAChangeIsShownWithTheLinesAroundIt
   local tOld, tNew, tText
   put "on a|  1|  2|  3|  4|  5|  6|  7|  8|  9|end a||on b|  10|end b" into tOld
   put tOld into tNew
   replace "  8" with "  80" in tNew
   put TestDiffText(tOld, tNew) into tText
   TestDiagnostic tText
   TestAssert "three lines before and after, and where they are", \
         tText is "+1 -1 @6/6:Line 6, in on a| 6/6:  5| 7/7:  6| 8/8:  7|-9/:  8|+/9:  80| 10/10:  9| 11/11:end a| 12/12:|"
   TestAssert "one line, when that is asked", TestDiffText(tOld, tNew, 1) is "+1 -1 @8/8:Line 8, in on a| 8/8:  7|-9/:  8|+/9:  80| 10/10:  9|"
   -- Two changes far apart, the second in no handler
   put "local sX||" before tNew
   put tNew & "||local sY" into tNew
   put TestDiffText(tOld, tNew, 1) into tText
   TestDiagnostic tText
   TestAssert "each part with its place", tText is "+5 -1 +/1:local sX|+/2:| 1/3:on a|@8/10:Line 10, in on a| 8/10:  7|-9/:  8|+/11:  80| 10/12:  9|@15/17:Line 17, in on b| 15/17:end b|+/18:|+/19:local sY|"
end TestAChangeIsShownWithTheLinesAroundIt

-- A handler is compared with itself: one put in before others that are
-- alike is not told as changes in each of them
on TestAHandlerPutInIsOneChange
   local tOld, tNew
   put "on a|  beep|  exit to top|end a||on b|  beep|  exit to top|end b" into tOld
   put "on a|  beep|  exit to top|end a||on x|  beep|  exit to top|end x||on b|  beep|  exit to top|end b" into tNew
   TestAssert "five lines put in, none taken out", TestDiffText(tOld, tNew, 0) is "+5 -0 @/6:Line 6|+/6:on x|+/7:  beep|+/8:  exit to top|+/9:end x|+/10:|"
end TestAHandlerPutInIsOneChange

-- Whatever two scripts are, both can be read back from what is told
on TestBothScriptsComeBackFromWhatIsDifferent
   local tRound, tOld, tNew, tLine, tDiff, tIndex, tA, tB, tBad, tWrong
   set the randomSeed to 20261227
   put 0 into tBad
   put 0 into tWrong
   repeat with tRound = 1 to 400
      put empty into tOld
      put "z" & return into tNew
      repeat random(9) times
         put any item of "a,b,c,A, ,  a,1,1.0" & return after tOld
      end repeat
      repeat for each line tLine in tOld
         switch random(5)
            case 1
               break
            case 2
               put tLine & return & any item of "a,b,c,A, ,  a,1,1.0" & return after tNew
               break
            default
               put tLine & return after tNew
         end switch
      end repeat
      put xtaScriptDiff(tOld, tNew, 100) into tDiff
      put empty into tA
      put empty into tB
      repeat with tIndex = 1 to tDiff["count"]
         put tDiff["lines"][tIndex] into tLine
         if tLine["kind"] is not "+" then
            put tLine["text"] & return after tA
            if tLine["old"] is not the number of lines of tA then
               add 1 to tWrong
            end if
         end if
         if tLine["kind"] is not "-" then
            put tLine["text"] & return after tB
            if tLine["new"] is not the number of lines of tB then
               add 1 to tWrong
            end if
         end if
      end repeat
      if not (TestSame(tA, tOld) and TestSame(tB, tNew)) or \
            the number of lines of tNew - the number of lines of tOld is not tDiff["added"] - tDiff["removed"] then
         add 1 to tBad
      end if
   end repeat
   TestAssert "both scripts, 400 times", tBad is 0
   TestAssert "each line by its own number", tWrong is 0
end TestBothScriptsComeBackFromWhatIsDifferent

-- Two long parts with nothing in common are not compared line with line
on TestLongScriptsAreComparedSoonEnough
   local tOld, tNew, tIndex, tStart, tDiff, tMore
   repeat with tIndex = 1 to 2500
      put "x" & tIndex & return after tOld
      put "y" & tIndex & return after tNew
   end repeat
   repeat with tIndex = 1 to 1000
      put "on h" & tIndex & return & "  beep" & return & "end h" & tIndex & return after tMore
   end repeat
   put the milliseconds into tStart
   put xtaScriptDiff(tOld & tMore, tNew & tMore) into tDiff
   put the milliseconds - tStart into tStart
   TestDiagnostic tStart && "ms"
   TestAssert "all of one for all of the other", tDiff["added"] is 2500 and tDiff["removed"] is 2500 and tDiff["count"] is 5003
   -- (about a tenth of a second here; a machine that is busy takes longer)
   TestAssert "in a few seconds at most", tStart < 8000
end TestLongScriptsAreComparedSoonEnough
