script "CoreInterfaceDragSettings"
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
What a script says about a drag and drop, and what it finds when nothing is
dragged. (Drags with the system's mouse are in tools/ci/drag_drop_check.py.)
*/

constant kSettings = "dragAction,allowableDragActions,dragImage"

local sBefore

on TestSetup
   local tName
   repeat for each item tName in kSettings
      do "put the" && tName && "into sBefore[tName]"
   end repeat
end TestSetup

on TestTeardown
   local tName
   repeat for each item tName in kSettings
      do "set the" && tName && "to sBefore[tName]"
   end repeat
end TestTeardown

private function _ErrorOf pScript
   local tError
   try
      do pScript
   catch tError
   end try
   return line 1 of tError
end _ErrorOf

on TestTheActionOfADrag
   local tAction
   repeat for each item tAction in "none,move,copy,link"
      set the dragAction to tAction
      TestAssert "the dragAction is what was set:" && tAction, the dragAction is tAction
      TestAssert "the acceptDrop says whether there is one:" && tAction, the acceptDrop is (tAction is not "none")
   end repeat

   set the acceptDrop to true
   TestAssert "what accepts a drop copies", the dragAction is "copy"
   set the acceptDrop to false
   TestAssert "what does not has no action", the dragAction is "none"

   set the dragAction to "link"
   TestAssert "another word is an error", _ErrorOf("set the dragAction to" && quote & "throw" & quote) is not empty
   TestAssert "and leaves the action", the dragAction is "link"
end TestTheActionOfADrag

on TestWhatIsAllowed
   local tCase
   set the itemDelimiter to ":"
   -- what is set, and how it is given back
   repeat for each word tCase in ": move:move copy:copy link:link copy,move:move,copy link,copy,move:move,copy,link"
      set the allowableDragActions to item 1 of tCase
      TestAssert "the allowableDragActions" && item 1 of tCase, the allowableDragActions is item 2 of tCase
   end repeat
end TestWhatIsAllowed

on TestTheImageOfADrag
   set the dragImage to 1234
   TestAssert "the dragImage is what was set", the dragImage is 1234
   set the dragImage to 0
   TestAssert "none is 0", the dragImage is 0
   TestAssert "a word is an error", _ErrorOf("set the dragImage to" && quote & "Picture" & quote) is not empty
end TestTheImageOfADrag

-- (Up to 0.2.10 an offset came back as what was in memory.)
on TestThePlaceInTheImage
   local tOffset
   set the dragImage to 1234
   repeat for each line tOffset in "3,4" & return & "0,0" & return & "-10,250" & return & "32000,-32000"
      set the dragImageOffset to tOffset
      TestAssert "the dragImageOffset is what was set:" && tOffset, the dragImageOffset is tOffset
   end repeat

   set the dragImageOffset to empty
   TestAssert "empty leaves it", the dragImageOffset is "32000,-32000"
   set the dragImage to 0
   TestAssert "without an image there is none", the dragImageOffset is empty
   set the dragImage to 1234
   TestAssert "but it was kept", the dragImageOffset is "32000,-32000"
   set the dragImageOffset to "0,0"
end TestThePlaceInTheImage

on TestNothingIsDragged
   TestAssert "no dragSource", the dragSource is empty
   TestAssert "no dragDestination", the dragDestination is empty
   TestAssert "no dropChunk", the dropChunk is empty
   TestAssert "a dragSource that is not there has no name", _ErrorOf("get the name of the dragSource") is not empty
   TestAssert "nor has a dragDestination", _ErrorOf("get the name of the dragDestination") is not empty
   TestAssert "and nothing can be put into the dropChunk", _ErrorOf("put 1 into the dropChunk") is not empty
end TestNothingIsDragged
