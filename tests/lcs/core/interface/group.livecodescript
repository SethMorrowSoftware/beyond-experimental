script "CoreInterfaceGroup"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestGroupSelection
   create stack "Test"
   set the defaultStack to "Test"

   select empty
   get "ThisIsNotEmpty"
   group
   TestAssert "Group empty selection sets it to empty", it is empty

   create button "A"
   create button "B"
   select button "A" and button "B"
   set the name of the templateGroup to "NewGroup"
   get "ThisIsNotEmpty"
   group
   TestAssert "Group selection sets it to new group", the short name of it is "NewGroup"

   delete stack "Test"
end TestGroupSelection

private command __ErrorOfCopy pFrom, pTo
   local tError
   try
      do "copy" && pFrom && "to" && pTo
   catch tError
   end try
   return tError
end __ErrorOfCopy

-- A group can hold a copy of anything but of what it is in. (It crashed)
on TestCopyGroupIntoItself
   create stack "Test"
   set the defaultStack to "Test"

   create group "outer"
   create group "inner" in group "outer"
   create button "b" in group "inner"

   __ErrorOfCopy "group outer", "group outer"
   TestAssert "to itself", TestErrorMatches(the result, "EE_CLIPBOARD_BADDEST")
   __ErrorOfCopy "group outer", "group inner"
   TestAssert "to a group in it", TestErrorMatches(the result, "EE_CLIPBOARD_BADDEST")
   TestAssertIs "groups", the number of groups of group "outer", 1
   TestAssertIs "buttons", the number of buttons of group "inner", 1

   copy group "inner" to group "outer"
   TestAssertIs "beside itself", the number of groups of group "outer", 2
   TestAssertIs "with what is in it", the number of buttons of group "outer", 2
   copy group "outer" to this card
   TestAssertIs "to the card", the number of groups of this card, 6

   delete stack "Test"
end TestCopyGroupIntoItself

on TestGroupByScript
   create stack "Test"
   set the defaultStack to "Test"

   create button "A"
   create button "B"
   set the name of the templateGroup to "NewGroup"
   get "ThisIsNotEmpty"
   group button "A" and button "B"
   TestAssert "Group objects sets it to new group", the short name of it is "NewGroup"

   delete stack "Test"
end TestGroupByScript

on TestGroupUndo_Bug20642
   create stack "Test"
   set the defaultStack to "Test"

   repeat for each item tControlType in "button,graphic,image,scrollbar,eps,player,field,group"
      do format("create %s \"A\"", tControlType)
      select control "A"
      group
      select it
      delete
      undo
      TestAssert format("Undo grouped %s deletion does not crash", tControlType), the short name of control "A" is "A"
      delete the first group
   end repeat
end TestGroupUndo_Bug20642

-- A new group goes below a group that was there before it, and above other objects.
-- (The layers of LiveCode 9.6.3, which scripts can depend on.)
on TestGroupLayer
   create stack "Test"
   set the defaultStack to "Test"

   create button "A"
   create button "B"
   group button "B"
   set the name of last group to "First"
   TestAssertIs "Layer of a group above a button", the layer of group "First", 2
   create button "C"
   group button "C"
   set the name of the owner of button "C" to "Second"
   TestAssertIs "Layer of the next group", the layer of group "Second", 2
   TestAssertIs "Layer of the group before it", the layer of group "First", 4

   delete stack "Test"
end TestGroupLayer
