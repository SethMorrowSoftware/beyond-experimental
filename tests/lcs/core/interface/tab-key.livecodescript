script "CoreInterfaceTabKey"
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

-- The Tab key takes the keyboard from one control to the next, through the groups,
-- and Shift-Tab takes it back. The control that loses it and the one that gets it are
-- told. A handler of what they are told can delete or ungroup what comes next, or the
-- group, the card or the stack they are in: these ended the engine. (0.2.9 for Linux)

-- What was told, and where the keyboard was after each key
local sTold

-- The message, with the name of the control, for which something is done once
local sWhen, sWhat

-- Settings that are not the stack's
local sSettings

on Told pMessage, pName
   if word 1 of pName is "card" then
      put "card" into pName
   end if
   put pMessage && pName & "; " after sTold
   if pMessage && pName is sWhen then
      put empty into sWhen
      set the defaultStack to "Tab Key"
      do sWhat
   end if
end Told

private command _Field pName, pTop
   set the defaultStack to "Tab Key"
   create field pName
   set the rect of field pName to 10,pTop,100,pTop + 24
end _Field

-- The fields a and off, the group g of the fields g1 and g2, the field hidden, the group
-- n of the field n3 and the group m of the fields m1 and m2, and the fields disabled and z.
-- Fields only: a button takes no part in this on a Mac
private command _Make
   local tScript, tMessage
   _Unmake
   set the relayerGroupedControls to false
   set the selectGroupedControls to true
   create stack "Tab Key"
   set the defaultStack to "Tab Key"
   set the rect of stack "Tab Key" to 100,100,600,500
   _Field "a", 10
   _Field "off", 40
   _Field "g1", 70
   _Field "g2", 100
   group field "g1" and field "g2"
   set the name of it to "g"
   _Field "hidden", 130
   _Field "m1", 160
   _Field "m2", 190
   group field "m1" and field "m2"
   set the name of it to "m"
   _Field "n3", 220
   group group "m" and field "n3"
   set the name of it to "n"
   _Field "disabled", 250
   _Field "z", 280
   set the traversalOn of field "off" to false
   set the visible of field "hidden" to false
   set the disabled of field "disabled" to true
   -- (These two are told focusIn and focusOut, and the others openField and exitField)
   set the lockText of field "g2" to true
   set the traversalOn of field "g2" to true
   set the lockText of field "m1" to true
   set the traversalOn of field "m1" to true
   create card
   _Field "other", 10
   go card 1
   select empty
   choose browse tool
   -- (In front, so that they can delete the stack)
   repeat for each item tMessage in "openField,exitField,closeField,focusIn,focusOut"
      put "on" && tMessage & return & "send" && quote & "Told" && tMessage & "," & quote && \
            "& the short name of the target to" && the long id of me & return & \
            "pass" && tMessage & return & "end" && tMessage & return after tScript
   end repeat
   create stack "Tab Key Told"
   create button "Told" in card 1 of stack "Tab Key Told"
   set the script of button "Told" of stack "Tab Key Told" to tScript
   insert script of button "Told" of stack "Tab Key Told" into front
   set the defaultStack to "Tab Key"
end _Make

private command _Unmake
   if there is a stack "Tab Key Told" then
      remove script of button "Told" of stack "Tab Key Told" from front
      delete stack "Tab Key Told"
   end if
   if there is a stack "Tab Key" then
      -- (While a group is edited the stack can't be deleted)
      set the defaultStack to "Tab Key"
      stop editing
      delete stack "Tab Key"
   end if
   choose browse tool
end _Unmake

on TestSetup
   put the selectGroupedControls & comma & the relayerGroupedControls into sSettings
end TestSetup

on TestTeardown
   put empty into sWhen
   _Unmake
   set the selectGroupedControls to item 1 of sSettings
   set the relayerGroupedControls to item 2 of sSettings
end TestTeardown

private function _Focused
   if there is no stack "Tab Key" then
      return "no stack"
   end if
   set the defaultStack to "Tab Key"
   if word 1 of the name of the focusedObject is not "field" then
      return "nothing"
   end if
   return the short name of the focusedObject
end _Focused

-- What is told when the keys (t for Tab, s for Shift-Tab) are pressed with the keyboard at
-- pStart, and pWhat is done at pWhen
private function _Keys pStart, pKeys, pWhen, pWhat
   local tKey
   _Make
   focus on field pStart
   put empty into sTold
   put pWhen into sWhen
   put pWhat into sWhat
   repeat for each word tKey in pKeys
      if there is a stack "Tab Key" then
         set the defaultStack to "Tab Key"
         if tKey is "s" then
            type tab with shiftKey
         else
            type tab
         end if
      end if
      put ">" && _Focused() & "; " after sTold
   end repeat
   return word 1 to -1 of sTold
end _Keys

-- Each line: where the keyboard is, the keys, what is told when something is done, what is
-- done, and all that is told
private command _Check pLines
   local tLine, tTold
   set the itemDelimiter to "|"
   repeat for each line tLine in pLines
      replace "'" with quote in tLine
      put _Keys(word 1 to -1 of item 1 of tLine, item 2 of tLine, \
            word 1 to -1 of item 3 of tLine, word 1 to -1 of item 4 of tLine) into tTold
      TestAssertIs "from" && word 1 to -1 of item 1 of tLine & "," && word 1 to -1 of item 2 of tLine & \
            ":" && word 1 to -1 of item 4 of tLine && "at" && word 1 to -1 of item 3 of tLine, \
            tTold, word 1 to -1 of item 5 of tLine
   end repeat
end _Check

-- Through the groups, past those that take no part, and from the last to the first
on TestTabGoesFromFieldToField
   local tLines
   put "a | t t t t t t t | - | get 1 | " & \
         "exitField a; openField g1; > g1; exitField g1; focusIn g2; > g2; focusOut g2; focusIn m1; > m1; focusOut m1; openField m2; > m2; exitField m2; openField n3; > n3; exitField n3; openField z; > z; exitField z; openField a; > a;" & return after tLines
   put "a | s s s s s s s | - | get 1 | " & \
         "exitField a; openField z; > z; exitField z; openField n3; > n3; exitField n3; openField m2; > m2; exitField m2; focusIn m1; > m1; focusOut m1; focusIn g2; > g2; focusOut g2; openField g1; > g1; exitField g1; openField a; > a;" & return after tLines
   _Check tLines
end TestTabGoesFromFieldToField

-- The next one that is left gets the keyboard
on TestHandlerDeletesTheNextOne
   local tLines
   put "a | t t | exitField a | delete group 'g' | " & \
         "exitField a; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g1 | t t | exitField g1 | delete field 'g2' | " & \
         "exitField g1; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "a | s s | exitField a | delete field 'z' | " & \
         "exitField a; openField n3; > n3; exitField n3; openField m2; > m2;" & return after tLines
   put "g2 | s s | focusOut g2 | delete field 'g1' | " & \
         "focusOut g2; openField a; > a; exitField a; openField z; > z;" & return after tLines
   put "m1 | t t | focusOut m1 | delete field 'm2' | " & \
         "focusOut m1; openField n3; > n3; exitField n3; openField z; > z;" & return after tLines
   put "m2 | s s | exitField m2 | delete field 'm1' | " & \
         "exitField m2; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   put "m2 | t t | exitField m2 | delete field 'n3' | " & \
         "exitField m2; openField z; > z; exitField z; openField a; > a;" & return after tLines
   put "z | t t | exitField z | delete field 'a' | " & \
         "exitField z; openField g1; > g1; exitField g1; focusIn g2; > g2;" & return after tLines
   put "z | s s | exitField z | delete group 'n' | " & \
         "exitField z; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   _Check tLines
end TestHandlerDeletesTheNextOne

on TestHandlerDeletesTheGroup
   local tLines
   put "g1 | t t | exitField g1 | delete group 'g' | " & \
         "exitField g1; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g2 | t t | focusOut g2 | delete group 'g' | " & \
         "focusOut g2; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g1 | s s | exitField g1 | delete group 'g' | " & \
         "exitField g1; openField a; > a; exitField a; openField z; > z;" & return after tLines
   put "g2 | s s | focusOut g2 | delete group 'g' | " & \
         "focusOut g2; openField a; > a; exitField a; openField z; > z;" & return after tLines
   put "m1 | t t | focusOut m1 | delete group 'm' | " & \
         "focusOut m1; openField n3; > n3; exitField n3; openField z; > z;" & return after tLines
   put "m2 | t t | exitField m2 | delete group 'm' | " & \
         "exitField m2; openField n3; > n3; exitField n3; openField z; > z;" & return after tLines
   put "m2 | t t | exitField m2 | delete group 'n' | " & \
         "exitField m2; openField z; > z; exitField z; openField a; > a;" & return after tLines
   put "m1 | s s | focusOut m1 | delete group 'n' | " & \
         "focusOut m1; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   put "n3 | s s | exitField n3 | delete group 'm' | " & \
         "exitField n3; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   put "n3 | s s | exitField n3 | delete group 'n' | " & \
         "exitField n3; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   _Check tLines
end TestHandlerDeletesTheGroup

-- (In 0.2.9 the keyboard went to a field that was not on the card any more)
on TestHandlerTakesTheGroupOffTheCard
   local tLines
   put "a | t t | exitField a | remove group 'g' from this card | " & \
         "exitField a; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g1 | t t | exitField g1 | remove group 'g' from this card | " & \
         "exitField g1; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g2 | t t | focusOut g2 | remove group 'g' from this card | " & \
         "focusOut g2; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g2 | s s | focusOut g2 | remove group 'g' from this card | " & \
         "focusOut g2; openField a; > a; exitField a; openField z; > z;" & return after tLines
   _Check tLines
end TestHandlerTakesTheGroupOffTheCard

-- When it is only the field nobody has the keyboard, until the next key
on TestHandlerOfTheNextOneDeletesIt
   local tLines
   put "a | t t | openField g1 | delete field 'g1' | " & \
         "exitField a; openField g1; > nothing; openField a; > a;" & return after tLines
   put "a | t t | openField g1 | delete group 'g' | " & \
         "exitField a; openField g1; > nothing; openField a; > a;" & return after tLines
   put "g1 | t t | focusIn g2 | delete group 'g' | " & \
         "exitField g1; focusIn g2; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g2 | s s | openField g1 | delete group 'g' | " & \
         "focusOut g2; openField g1; openField a; > a; exitField a; openField z; > z;" & return after tLines
   put "m1 | t t | openField m2 | delete group 'm' | " & \
         "focusOut m1; openField m2; openField n3; > n3; exitField n3; openField z; > z;" & return after tLines
   put "m1 | t t | openField m2 | delete group 'n' | " & \
         "focusOut m1; openField m2; openField z; > z; exitField z; openField a; > a;" & return after tLines
   put "m2 | t t | openField n3 | delete group 'n' | " & \
         "exitField m2; openField n3; openField z; > z; exitField z; openField a; > a;" & return after tLines
   put "n3 | s s | openField m2 | delete group 'n' | " & \
         "exitField n3; openField m2; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   _Check tLines
end TestHandlerOfTheNextOneDeletesIt

-- The field that was to have the keyboard has it, though it is no longer in the group
on TestHandlerUngroupsTheGroup
   local tLines
   put "a | t t | exitField a | ungroup group 'g' | " & \
         "exitField a; openField g1; > g1; exitField g1; focusIn g2; > g2;" & return after tLines
   put "g1 | t t | exitField g1 | ungroup group 'g' | " & \
         "exitField g1; focusIn g2; > g2; focusOut g2; openField a; > a;" & return after tLines
   put "g2 | t t | focusOut g2 | ungroup group 'g' | " & \
         "focusOut g2; focusIn m1; > m1; focusOut m1; openField m2; > m2;" & return after tLines
   put "g2 | s s | focusOut g2 | ungroup group 'g' | " & \
         "focusOut g2; openField g1; > g1; exitField g1; openField z; > z;" & return after tLines
   put "m1 | t t | focusOut m1 | ungroup group 'n' | " & \
         "focusOut m1; openField m2; > m2; exitField m2; openField n3; > n3;" & return after tLines
   put "m1 | s s | focusOut m1 | ungroup group 'n' | " & \
         "focusOut m1; focusIn g2; > g2; focusOut g2; openField g1; > g1;" & return after tLines
   put "m2 | s s | exitField m2 | ungroup group 'n' | " & \
         "exitField m2; focusIn m1; > m1; focusOut m1; openField z; > z;" & return after tLines
   put "n3 | s s | exitField n3 | ungroup group 'n' | " & \
         "exitField n3; openField m2; > m2; exitField m2; focusIn m1; > m1;" & return after tLines
   put "z | s s | exitField z | ungroup group 'n' | " & \
         "exitField z; openField n3; > n3; exitField n3; openField m2; > m2;" & return after tLines
   _Check tLines
end TestHandlerUngroupsTheGroup

-- The other card is there then, and the next key begins with its first field
on TestHandlerDeletesTheCard
   local tLines
   put "a | t t | exitField a | delete this card | " & \
         "exitField a; > nothing; openField other; > other;" & return after tLines
   put "a | t t | openField g1 | delete this card | " & \
         "exitField a; openField g1; exitField g1; > nothing; openField other; > other;" & return after tLines
   put "g1 | t t | exitField g1 | delete this card | " & \
         "exitField g1; > nothing; openField other; > other;" & return after tLines
   put "g1 | t t | focusIn g2 | delete this card | " & \
         "exitField g1; focusIn g2; focusOut g2; > nothing; openField other; > other;" & return after tLines
   put "g2 | s t | focusOut g2 | delete this card | " & \
         "focusOut g2; > nothing; openField other; > other;" & return after tLines
   put "m1 | t t | openField m2 | delete this card | " & \
         "focusOut m1; openField m2; exitField m2; > nothing; openField other; > other;" & return after tLines
   put "m2 | t t | exitField m2 | delete this card | " & \
         "exitField m2; > nothing; openField other; > other;" & return after tLines
   put "n3 | s t | openField m2 | delete this card | " & \
         "exitField n3; openField m2; exitField m2; > nothing; openField other; > other;" & return after tLines
   _Check tLines
end TestHandlerDeletesTheCard

on TestHandlerDeletesTheStack
   local tLines
   put "a | t t | exitField a | delete this stack | " & \
         "exitField a; focusOut card; > no stack; > no stack;" & return after tLines
   put "g1 | t t | exitField g1 | delete this stack | " & \
         "exitField g1; > no stack; > no stack;" & return after tLines
   put "g1 | t t | focusIn g2 | delete this stack | " & \
         "exitField g1; focusIn g2; focusOut g2; > no stack; > no stack;" & return after tLines
   put "m2 | t t | exitField m2 | delete this stack | " & \
         "exitField m2; > no stack; > no stack;" & return after tLines
   put "m1 | s t | focusOut m1 | delete this stack | " & \
         "focusOut m1; > no stack; > no stack;" & return after tLines
   _Check tLines
end TestHandlerDeletesTheStack

on TestHandlerEditsTheGroup
   local tLines
   put "m1 | s | focusOut m1 | start editing group 'n' | " & \
         "focusOut m1; focusOut card; > nothing;" & return after tLines
   _Check tLines
end TestHandlerEditsTheGroup
