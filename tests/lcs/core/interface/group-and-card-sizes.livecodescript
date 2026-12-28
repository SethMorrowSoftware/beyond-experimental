script "CoreInterfaceGroupAndCardSizes"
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
What a group and a card say of the size of what is on them, and the margins and the
backSize of a group.
*/

on TestSetup
   create invisible stack "GroupAndCardSizes"
   set the defaultStack to "GroupAndCardSizes"
   set the rect of stack "GroupAndCardSizes" to 100,100,500,400
   create button "A"
   set the rect of button "A" to 20,30,120,60
   create field "B"
   set the rect of field "B" to 50,100,250,160
end TestSetup

on TestTeardown
   if there is a stack "GroupAndCardSizes" then delete stack "GroupAndCardSizes"
end TestTeardown

private command __AssertFormatted pWhat, pOf, pRect
   TestAssertIs pWhat & ": formattedRect", the formattedRect of pOf, pRect
   TestAssertIs pWhat & ": formattedLeft", the formattedLeft of pOf, item 1 of pRect
   TestAssertIs pWhat & ": formattedTop", the formattedTop of pOf, item 2 of pRect
   TestAssertIs pWhat & ": formattedWidth", the formattedWidth of pOf, item 3 of pRect - item 1 of pRect
   TestAssertIs pWhat & ": formattedHeight", the formattedHeight of pOf, item 4 of pRect - item 2 of pRect
end __AssertFormatted

on TestCard
   local tMiddle
   __AssertFormatted "the rect of all controls", the long id of card 1 of stack "GroupAndCardSizes", "20,30,250,160"
   set the visible of field "B" of card 1 of stack "GroupAndCardSizes" to false
   __AssertFormatted "of those that are visible", the long id of card 1 of stack "GroupAndCardSizes", "20,30,120,60"
   set the defaultStack to "GroupAndCardSizes"
   create card "Empty"
   put "200,150" into tMiddle
   -- (On a phone a stack is as large as the screen, whatever its rect was set to)
   if the platform is among the items of "android,iphone" then
      put the width of stack "GroupAndCardSizes" div 2 & "," & the height of stack "GroupAndCardSizes" div 2 into tMiddle
   end if
   __AssertFormatted "of none, the middle", the long id of card "Empty", tMiddle & "," & tMiddle
end TestCard

on TestGroup
   set the defaultStack to "GroupAndCardSizes"
   group button "A" and field "B"
   set the name of the last group to "G"
   TestAssertIs "its margins", the margins of group "G", 4
   __AssertFormatted "with its margins", the long id of group "G", "16,26,254,164"
   TestAssertIs "backSize", the backSize of group "G", "238,138"
end TestGroup

on TestMarginsOfAGroup
   set the defaultStack to "GroupAndCardSizes"
   group button "A" and field "B"
   set the name of the last group to "G"
   set the leftMargin of group "G" to 11
   set the topMargin of group "G" to 13
   set the rightMargin of group "G" to 12
   set the bottomMargin of group "G" to 14
   TestAssertIs "all of them", the margins of group "G", "11,13,12,14"
   TestAssertIs "its rect", the rect of group "G", "9,17,262,174"
   __AssertFormatted "its formattedRect", the long id of group "G", "9,17,262,174"
end TestMarginsOfAGroup

on TestBackSize
   local tError
   set the defaultStack to "GroupAndCardSizes"
   group button "A" and field "B"
   set the name of the last group to "G"
   set the backSize of group "G" to 300,200
   TestAssertIs "set", the backSize of group "G", "300,200"
   TestAssertIs "the rect has its size", the width of group "G" & "," & the height of group "G", "300,200"
   try
      set the backSize of group "G" to "wide"
   catch tError
   end try
   TestAssert "no size", TestErrorMatches(tError, "EE_PROPERTY_CANTSETOBJECT")
   TestAssertIs "it stays", the backSize of group "G", "300,200"
end TestBackSize

on TestLockUpdatesAndShowPict
   set the defaultStack to "GroupAndCardSizes"
   create group "G"
   TestAssertIs "lockUpdates", the lockUpdates of group "G", false
   set the lockUpdates of group "G" to true
   TestAssertIs "lockUpdates set", the lockUpdates of group "G", true
   set the lockUpdates of group "G" to false
   TestAssertIs "lockUpdates set back", the lockUpdates of group "G", false
   -- HyperCard's word: a picture is always shown here
   set the showPict of group "G" to false
   TestAssertIs "showPict of a group", the showPict of group "G", true
   set the showPict of card 1 to false
   TestAssertIs "showPict of a card", the showPict of card 1, true
end TestLockUpdatesAndShowPict
