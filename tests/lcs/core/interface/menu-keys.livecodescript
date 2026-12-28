script "CoreInterfaceMenuKeys"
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

-- The shortcut keys: those of the items of a menu, the accelKey of a button, and the
-- letter that is underlined in the name of a menu

local sLog

on _MenuKeysTell pWhat
   put pWhat & comma after sLog
end _MenuKeysTell

on TestSetup
   local tName
   create stack "Menu Keys"
   set the defaultStack to "Menu Keys"
   create card "Two"
   go card 1
   create group "Bar"
   repeat for each item tName in "File,Edit"
      create button tName in group "Bar"
      set the style of button tName of group "Bar" to "menu"
      set the menuMode of button tName of group "Bar" to "pulldown"
      -- (As the menus of a menu bar are. With a border it is the system's own menu on a Mac)
      set the showBorder of button tName of group "Bar" to false
      set the script of button tName of group "Bar" to _Script(tName, "menuPick", "the params")
   end repeat
   put "New/N" & return & "Open/O" & return & "Print/shift command P|print" & return & "Zoom/option T" & return & "(Off/D" into button "File" of group "Bar"
   put "Undo/Z" & return & "More" & return & tab & "Deep/K" into button "Edit" of group "Bar"
   create button "Go"
   set the script of button "Go" to _Script("Go", "mouseUp", "the params")
end TestSetup

on TestTeardown
   local tName
   repeat for each item tName in "Menu Keys,Menu Keys Two"
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
end TestTeardown

-- A script that tells of a message
private function _Script pName, pMessage, pWhat
   local tScript
   put "on" && pMessage && "pFirst" & return into tScript
   put "send" && quote & "_MenuKeysTell" && pName & ":" & quote && "& pFirst to" && the long id of me & return after tScript
   put "end" && pMessage after tScript
   return tScript
end _Script

-- What is told when a key is typed. (The commandKey is Control where there is no Command key)
private function _Typed pKey, pWith
   put empty into sLog
   set the defaultStack to "Menu Keys"
   switch pWith
      case "command"
         type pKey with commandKey
         break
      case "command shift"
         type pKey with commandKey, shiftKey
         break
      case "option"
         type pKey with optionKey
         break
      default
         type pKey
   end switch
   return sLog
end _Typed

on TestItemsOfAMenu
   TestAssertIs "an item", _Typed("n", "command"), "File:New,"
   TestAssertIs "the next one", _Typed("o", "command"), "File:Open,"
   TestAssertIs "one of another menu", _Typed("z", "command"), "Edit:Undo,"
   TestAssertIs "one of a menu in a menu", _Typed("k", "command"), "Edit:More|Deep,"
   TestAssertIs "with the option key", _Typed("t", "option"), "File:Zoom,"
   TestAssertIs "with the wrong modifier", _Typed("t", "command"), empty
   TestAssertIs "with shift, and its tag", _Typed("P", "command shift"), "File:print,"
   TestAssertIs "without shift", _Typed("p", "command"), empty
   TestAssertIs "one that is disabled", _Typed("d", "command"), empty
   TestAssertIs "no modifier", _Typed("n"), empty
end TestItemsOfAMenu

on TestItemsThatChange
   set the defaultStack to "Menu Keys"
   put "Renew/R" into button "File" of group "Bar"
   TestAssertIs "a new item", _Typed("r", "command"), "File:Renew,"
   TestAssertIs "one that is gone", _Typed("n", "command"), empty
   TestAssertIs "one of the other menu", _Typed("z", "command"), "Edit:Undo,"
   set the defaultStack to "Menu Keys"
   delete button "File" of group "Bar"
   TestAssertIs "of a menu that is gone", _Typed("r", "command"), empty
   TestAssertIs "of the other one", _Typed("z", "command"), "Edit:Undo,"
   put empty into button "Edit" of group "Bar"
   TestAssertIs "of a menu that is empty", _Typed("z", "command"), empty
end TestItemsThatChange

on TestAccelKey
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to "g"
   TestAssertIs "no modifier is asked for", _Typed("g", "command"), empty
   set the defaultStack to "Menu Keys"
   set the accelMods of button "Go" to "command"
   TestAssertIs "the key", _Typed("g", "command"), "Go:1,"
   TestAssertIs "with another modifier", _Typed("g", "option"), empty
   TestAssertIs "with shift", _Typed("G", "command shift"), empty
   set the defaultStack to "Menu Keys"
   set the accelMods of button "Go" to "command,shift"
   TestAssertIs "with shift, when it asks for it", _Typed("G", "command shift"), "Go:1,"
   set the defaultStack to "Menu Keys"
   set the accelMods of button "Go" to "command"
   set the accelKey of button "Go" to "h"
   TestAssertIs "the key it had", _Typed("g", "command"), empty
   TestAssertIs "the key it has", _Typed("h", "command"), "Go:1,"
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to empty
   TestAssertIs "no key", _Typed("h", "command"), empty
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to "h"
   TestAssertIs "a key again", _Typed("h", "command"), "Go:1,"
   delete button "Go" of stack "Menu Keys"
   TestAssertIs "of a button that is gone", _Typed("h", "command"), empty
end TestAccelKey

on TestAccelKeyThatHasAName
   set the defaultStack to "Menu Keys"
   set the accelMods of button "Go" to empty
   set the accelKey of button "Go" to "Escape"
   TestAssertIs "Escape", _Typed(numToChar(27)), "Go:1,"
   TestAssertIs "Tab", _Typed(tab), empty
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to "Tab"
   TestAssertIs "Escape no longer", _Typed(numToChar(27)), empty
   TestAssertIs "Tab now", _Typed(tab), "Go:1,"
end TestAccelKeyThatHasAName

on TestTheFirstOfTwo
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to "n"
   set the accelMods of button "Go" to "command"
   TestAssertIs "the menu had the key first", _Typed("n", "command"), "File:New,"
   delete button "File" of group "Bar" of stack "Menu Keys"
   TestAssertIs "the button has it then", _Typed("n", "command"), "Go:1,"
end TestTheFirstOfTwo

on TestCards
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" to "g"
   set the accelMods of button "Go" to "command"
   go card 2
   TestAssertIs "a menu of the card that was left", _Typed("n", "command"), empty
   TestAssertIs "a button of it", _Typed("g", "command"), empty
   set the defaultStack to "Menu Keys"
   set the accelKey of button "Go" of card 1 to "h"
   TestAssertIs "a key that is given to a button of a card that is not open", _Typed("h", "command"), "Go:1,"
   set the defaultStack to "Menu Keys"
   go card 1
   TestAssertIs "a menu of the card that is open again", _Typed("n", "command"), "File:New,"
   TestAssertIs "a button of it", _Typed("h", "command"), "Go:1,"
end TestCards

on TestStacks
   -- (On a Mac a key is for the stack that has the keyboard, which is the first one here)
   local tThere
   put "There:1," into tThere
   if the platform is "MacOS" then put empty into tThere
   create stack "Menu Keys Two"
   set the defaultStack to "Menu Keys Two"
   create button "There"
   set the script of button "There" to _Script("There", "mouseUp")
   set the accelKey of button "There" to "g"
   set the accelMods of button "There" to "command"
   TestAssertIs "a button of another stack", _Typed("g", "command"), tThere
   close stack "Menu Keys Two"
   TestAssertIs "of one that is closed", _Typed("g", "command"), empty
   go stack "Menu Keys Two"
   TestAssertIs "of one that is open again", _Typed("g", "command"), tThere
   delete stack "Menu Keys Two"
   TestAssertIs "of one that is gone", _Typed("g", "command"), empty
   TestAssertIs "the keys of the first stack", _Typed("n", "command"), "File:New,"
end TestStacks

-- The menu of the button opens too where the mouse is in a stack, as it always is on a phone.
-- It is left again, or it had the next key
private function _TypedForAMenu pKey, pWith
   local tTold
   put _Typed(pKey, pWith) into tTold
   if the menuObject is not empty then
      type numToChar(27)
   end if
   return tTold
end _TypedForAMenu

on TestUnderlinedLetter
   set the defaultStack to "Menu Keys"
   set the script of button "File" of group "Bar" to _Script("File", "mouseDown")
   set the mnemonic of button "File" of group "Bar" to 1
   TestAssertIs "its letter", _TypedForAMenu("f", "option"), "File:1,"
   TestAssertIs "with shift", _TypedForAMenu("F", "option"), "File:1,"
   set the defaultStack to "Menu Keys"
   set the mnemonic of button "File" of group "Bar" to 3
   TestAssertIs "the letter it had", _TypedForAMenu("f", "option"), empty
   TestAssertIs "the letter it has", _TypedForAMenu("l", "option"), "File:1,"
   set the defaultStack to "Menu Keys"
   set the mnemonic of button "File" of group "Bar" to 0
   TestAssertIs "no letter", _TypedForAMenu("l", "option"), empty
end TestUnderlinedLetter

on TestAButtonThatHadAKey
   -- (A button that comes to where one was that had a key, and was deleted without one)
   local i, tWrong
   repeat with i = 1 to 20
      set the defaultStack to "Menu Keys"
      create button ("Had" && i)
      set the accelKey of button ("Had" && i) to "g"
      set the accelKey of button ("Had" && i) to empty
   end repeat
   repeat with i = 1 to 20
      delete button ("Had" && i) of stack "Menu Keys"
   end repeat
   wait 0 milliseconds with messages
   create stack "Menu Keys Two"
   put 0 into tWrong
   repeat with i = 1 to 20
      set the defaultStack to "Menu Keys Two"
      create button ("Has" && i)
      set the script of button ("Has" && i) to _Script("Has", "mouseUp")
      set the accelKey of button ("Has" && i) to numToChar(96 + i)
      set the accelMods of button ("Has" && i) to "command"
   end repeat
   close stack "Menu Keys"
   repeat with i = 1 to 20
      put empty into sLog
      set the defaultStack to "Menu Keys Two"
      type numToChar(96 + i) with commandKey
      if sLog is not "Has:1," then
         add 1 to tWrong
      end if
   end repeat
   TestAssertIs "keys that do nothing", tWrong, 0
end TestAButtonThatHadAKey

-- The menu bar gets mouseDown before one of its shortcuts is used. A handler of that can
-- delete what has the keyboard, which the key was sent to first. (It is a front script: a
-- menu can't delete its own card)
on TestDeleteWhatHasTheKeyboard
   -- (A phone shows no menu bar, so none gets that mouseDown)
   TestSkipIf "platform", "android,iphone"
   local tWhat, tDelete
   create invisible stack "Menu Keys Two"
   create button "Front" in card 1 of stack "Menu Keys Two"
   repeat for each item tWhat in "field 'Typed' of card 1,card 1,stack"
      if there is a stack "Menu Keys" then delete stack "Menu Keys"
      TestSetup
      set the menubar of stack "Menu Keys" to "Bar"
      create field "Typed" in card 1 of stack "Menu Keys"
      put "delete" && tWhat && "of stack 'Menu Keys'" into tDelete
      replace "stack of stack" with "stack" in tDelete
      replace "'" with quote in tDelete
      set the script of button "Front" of card 1 of stack "Menu Keys Two" to \
            "on mouseDown" & return & \
            "put empty into button" && quote & "File" & quote && "of card 1 of stack" && quote & "Menu Keys" & quote & return & \
            tDelete & return & "wait 0 milliseconds with messages" & return & "end mouseDown"
      insert the script of button "Front" of card 1 of stack "Menu Keys Two" into front
      set the defaultStack to "Menu Keys"
      focus on field "Typed"
      type "n" with commandKey
      remove the script of button "Front" of card 1 of stack "Menu Keys Two" from front
      wait 0 milliseconds with messages
      if tWhat is "stack" then
         TestAssert "the stack is gone", there is no stack "Menu Keys"
      else
         TestAssert tWhat && "is gone", there is no field "Typed" of card 1 of stack "Menu Keys"
      end if
   end repeat
end TestDeleteWhatHasTheKeyboard
