script "GeometryLibraryResizeCache"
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

-- OXT-Beyond: the Geometry Manager (revgeometrylibrary, in the back
-- scripts) makes its cache again on every resizeStack (OpenXTalk Lite 0.96,
-- "geometry fix"), but only on a card that uses it. OpenXTalk Lite made it
-- on every card of every stack resized, so a stack that never used the
-- Geometry Manager got its cache's properties, saved with it, as
-- LiveCode Community never did. A card that uses it lays out as before,
-- and a resize elsewhere still leaves no stale size behind (what the
-- Lite fix was for).

constant kPlain = "TestGeometryPlainStack"
constant kGeo = "TestGeometryManagedStack"

on TestSetup
   create invisible stack kPlain
   set the rect of stack kPlain to 100,100,500,400
   set the defaultStack to kPlain
   create button "Button"
   create field "Field"

   create invisible stack kGeo
   set the rect of stack kGeo to 100,100,500,400
   set the defaultStack to kGeo
   create field "Managed"
   set the rect of field "Managed" to 10,10,300,50
   -- its right edge kept 100 pixels from the card's right edge
   set the cREVGeometry["Master"] of field "Managed" to true
   set the cREVGeometry["Master,scaleRight"] of field "Managed" to true
   set the cREVGeometry["Master,scaleRightObjectRef"] of field "Managed" to "card"
   set the cREVGeometry["Master,scaleRightObjectSide"] of field "Managed" to "right"
   set the cREVGeometry["Master,scaleRightAbsolute"] of field "Managed" to true
end TestSetup

on TestTeardown
   if there is a stack kPlain then delete stack kPlain
   if there is a stack kGeo then delete stack kGeo
end TestTeardown

private command __Resize pStack, pWidth
   local tOldWidth, tHeight
   put the width of stack pStack into tOldWidth
   put the height of stack pStack into tHeight
   set the defaultStack to pStack
   set the width of stack pStack to pWidth
   send "resizeStack" && pWidth & comma & tHeight & comma & tOldWidth & comma & tHeight to this card of stack pStack
end __Resize

on TestAStackWithoutItGetsNoCache
   __Resize kPlain, 600
   __Resize kPlain, 300
   TestAssert "no cache on the card", "cREVGeometryCache" is not among the lines of the customPropertySets of this card of stack kPlain
   TestAssert "no cache ids on the card", "cREVGeometryCacheIDs" is not among the lines of the customPropertySets of this card of stack kPlain
   TestAssert "no cache on the stack", "cREVGeometryCache" is not among the lines of the customPropertySets of stack kPlain
end TestAStackWithoutItGetsNoCache

on TestACardThatUsesItFollowsTheCard
   -- a resize elsewhere, as in use, then the setting measured as the
   -- Property Inspector measures it
   __Resize kPlain, 400
   set the defaultStack to kGeo
   send "revCacheGeometry true" to this card of stack kGeo
   TestAssert "measured", the cREVGeometry["Master,scaleRightDistance"] of field "Managed" of stack kGeo is -100
   TestAssert "the cache is made", "cREVGeometryCache" is among the lines of the customPropertySets of this card of stack kGeo
   __Resize kGeo, 600
   TestAssert "wider", the right of field "Managed" of stack kGeo is 500
   __Resize kGeo, 350
   TestAssert "narrower", the right of field "Managed" of stack kGeo is 250
end TestACardThatUsesItFollowsTheCard

on TestAResizeElsewhereLeavesNoStaleSize
   -- the Lite 0.96 fix, kept: another stack resized from 640 wide left
   -- that width behind in LiveCode Community, and a setting made after it
   -- was measured from it rather than from this card's own 400
   __Resize kPlain, 640
   __Resize kPlain, 700
   set the defaultStack to kGeo
   send "revCacheGeometry true" to this card of stack kGeo
   TestAssert "measured from this card", the cREVGeometry["Master,scaleRightDistance"] of field "Managed" of stack kGeo is -100
   __Resize kGeo, 600
   TestAssert "and laid out from it", the right of field "Managed" of stack kGeo is 500
end TestAResizeElsewhereLeavesNoStaleSize
