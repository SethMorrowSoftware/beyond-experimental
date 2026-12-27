script "CoreInterfaceRelayerGroups"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- A group can go into another group, but not into itself: it would be its own
-- owner, and following the owners up to the card would never end. The tests of
-- relayer.livecodescript try each way to ask for that with one kind of group.
-- Here are the other kinds. An engine without the check crashes on most of them.
-- One whose location is locked hangs that engine, or, when its card is not the
-- one that is open, is gone with all that is in it.

private command __MakeGroup pKind, pOpen
   __DeleteStack
   create stack "RelayerGroups"
   set the defaultStack to "RelayerGroups"
   create button "First"
   create group "Group"
   if pKind is not "empty" then
      create button "In" in group "Group"
      create button "Too" in group "Group"
   end if
   create button "Last"
   switch pKind
      case "lockLoc"
         set the lockLoc of group "Group" to true
         break
      case "lockUpdates"
         set the lockUpdates of group "Group" to true
         break
      case "vScrollbar"
         set the vScrollbar of group "Group" to true
         set the lockLoc of group "Group" to true
         break
      case "boundingRect"
         set the boundingRect of group "Group" to "0,0,200,200"
         break
      case "hidden"
         hide group "Group"
         break
   end switch
   if not pOpen then
      create card
      go card 2
   end if
end __MakeGroup

private command __DeleteStack
   if there is a stack "RelayerGroups" then delete stack "RelayerGroups"
end __DeleteStack

-- Each control of card 1 with its owner, from the back to the front
private function __Controls
   local tControls, tControl
   repeat with tControl = 1 to the number of controls of card 1
      put the short name of control tControl of card 1 & "<" & \
            the short name of the owner of control tControl of card 1 & comma after tControls
   end repeat
   replace the short name of card 1 with "card" in tControls
   return char 1 to -2 of tControls
end __Controls

private command __PutIntoItself pWhere
   switch pWhere
      case "front"
         relayer group "Group" of card 1 to front of group "Group" of card 1
         break
      case "back"
         relayer group "Group" of card 1 to back of group "Group" of card 1
         break
      case "before"
         relayer group "Group" of card 1 before button "Too" of card 1
         break
      case "after"
         relayer group "Group" of card 1 after button "Too" of card 1
         break
   end switch
end __PutIntoItself

on TestTeardown
   __DeleteStack
end TestTeardown

on TestNoKindOfGroupGoesIntoItself
   local tKind, tCard, tWhere, tBefore, tError, tWhat
   -- the plain group is first: an engine without the check crashes on it, and
   -- does not hang until the test's time is up
   repeat for each item tKind in "plain,lockLoc,lockUpdates,vScrollbar,boundingRect,hidden,empty"
      repeat for each item tCard in "open,closed"
         repeat for each item tWhere in "front,back,before,after"
            if tKind is "empty" and tWhere is among the items of "before,after" then next repeat
            put tKind & "," && tWhere & "," && tCard && "card" into tWhat
            __MakeGroup tKind, tCard is "open"
            put __Controls() into tBefore
            put empty into tError
            try
               __PutIntoItself tWhere
            catch tError
            end try
            TestAssert "is an error:" && tWhat, TestErrorMatches(tError, "EE_RELAYER_ILLEGALMOVE")
            TestAssert "moves nothing:" && tWhat, __Controls() is tBefore
            relayer group "Group" of card 1 to front of card 1
            TestAssert "the group can still be moved:" && tWhat, \
                  item 1 to 3 of __Controls() is "First<card,Last<card,Group<card"
         end repeat
      end repeat
   end repeat
end TestNoKindOfGroupGoesIntoItself

on TestAGroupGoesIntoAnotherGroupAndOutOfIt
   create stack "RelayerGroups"
   set the defaultStack to "RelayerGroups"
   create group "A"
   create button "a1" in group "A"
   create group "C" in group "A"
   create button "c1" in group "C"
   create group "B"
   create button "b1" in group "B"
   TestAssert "to begin with", __Controls() is "A<card,a1<A,C<A,c1<C,B<card,b1<B"

   relayer group "B" to front of group "A"
   TestAssert "to front of a group", __Controls() is "A<card,a1<A,C<A,c1<C,B<A,b1<B"
   relayer group "B" to back of group "A"
   TestAssert "to back of the group that it is in", __Controls() is "A<card,B<A,b1<B,a1<A,C<A,c1<C"
   relayer group "B" to front of group "C"
   TestAssert "to front of a group in that group", __Controls() is "A<card,a1<A,C<A,c1<C,B<C,b1<B"
   relayer group "B" before button "c1"
   TestAssert "before a button of its group", __Controls() is "A<card,a1<A,C<A,B<C,b1<B,c1<C"
   relayer group "B" after button "a1"
   TestAssert "after a button of the group around it", __Controls() is "A<card,a1<A,B<A,b1<B,C<A,c1<C"
   relayer group "B" to front of owner
   TestAssert "to front of its owner", __Controls() is "A<card,a1<A,C<A,c1<C,B<A,b1<B"
   relayer group "B" before owner
   TestAssert "before its owner, out of the group", __Controls() is "B<card,b1<B,A<card,a1<A,C<A,c1<C"
   relayer group "A" to back of group "B"
   TestAssert "and the other group into it", __Controls() is "B<card,A<B,a1<A,C<A,c1<C,b1<B"
end TestAGroupGoesIntoAnotherGroupAndOutOfIt
