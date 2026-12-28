script "CoreInterfaceAcceleratedRendering"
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
In a stack with acceleratedRendering the engine keeps pictures of its objects, and puts
together from them what the window shows (engine/src/tilecache.cpp, and the layers in
redraw.cpp). After a change the window must show what it shows when none of them is kept,
and what it shows without acceleratedRendering.

Most of the tests make some objects, change them with one statement after the other, and
look at the window after each of them. LiveCode 9.6.3 fails nearly all of them somewhere.

What changes by chance in such a stack is in shown-at-once.livecodescript.
*/

constant kWidth = 200
constant kHeight = 160

local sDifference

on TestSetup
   TestSkipIfNot "ui"
   -- (As in shown-at-once.livecodescript)
   TestSkipIfNot "platform", "Linux"
end TestSetup

----------------------------------------------------------------

private command _Begin
   if there is a stack "Accelerated" then delete stack "Accelerated"
   create invisible stack "Accelerated"
   set the defaultStack to "Accelerated"
   set the rect of this stack to 100, 100, 100 + kWidth, 100 + kHeight
   set the backgroundColor of this card to "white"
   set the acceleratedRendering of this stack to true
   show stack "Accelerated"
   wait 50 milliseconds with messages
end _Begin

-- What the screen shows of the window
private function _Screen
   local tImage, tPicture
   wait 0 milliseconds with messages
   import snapshot from rect (globalLoc("0,0"), globalLoc(kWidth & comma & kHeight))
   put it into tImage
   put the imageData of tImage into tPicture
   delete tImage
   return tPicture
end _Screen

-- Whether two pictures of the window look the same, and in sDifference where they do not.
-- (A shadow can have pixels of a slightly other colour when only a part of it is drawn.)
private function _LooksLike pShown, pDrawn
   local tLeft, tTop, tRight, tBottom, tAt, tCount, tFar
   if pShown is pDrawn then return true
   put kWidth into tLeft
   put kHeight into tTop
   put -1 into tRight
   put -1 into tBottom
   put 0 into tCount
   repeat with tRow = 0 to kHeight - 1
      put tRow * kWidth * 4 into tAt
      if byte tAt + 1 to tAt + kWidth * 4 of pShown is byte tAt + 1 to tAt + kWidth * 4 of pDrawn then next repeat
      repeat with tColumn = 0 to kWidth - 1
         put (tRow * kWidth + tColumn) * 4 into tAt
         put 0 into tFar
         repeat with tColor = 2 to 4
            put max(tFar, abs(byteToNum(byte tAt + tColor of pShown) - byteToNum(byte tAt + tColor of pDrawn))) into tFar
         end repeat
         if tFar <= 16 then next repeat
         add 1 to tCount
         put min(tLeft, tColumn) into tLeft
         put max(tRight, tColumn) into tRight
         put min(tTop, tRow) into tTop
         put tRow into tBottom
      end repeat
   end repeat
   put tCount && "pixels in" && tLeft & comma & tTop & comma & (tRight + 1) & comma & (tBottom + 1) into sDifference
   return tCount is 0
end _LooksLike

-- Looks at the window after a change
private command _Look pWhat
   local tShown, tAnew, tIsRight
   put _Screen() into tShown
   -- another colour of the card has all of it drawn anew
   lock screen
   set the backgroundColor of this card to "255,255,254"
   set the backgroundColor of this card to "white"
   unlock screen
   put _Screen() into tAnew
   put _LooksLike(tShown, tAnew) into tIsRight
   if not tIsRight then TestDiagnostic "not as drawn anew:" && sDifference
   set the acceleratedRendering of this stack to false
   if not _LooksLike(tAnew, _Screen()) then
      TestDiagnostic "not as without acceleratedRendering:" && sDifference
      put false into tIsRight
   end if
   set the acceleratedRendering of this stack to true
   wait 0 milliseconds with messages
   TestAssert pWhat, tIsRight
end _Look

-- Does what a line says and looks at the window. (A ' stands for a quote and a ; for the
-- end of a statement.)
private command _Do pWhat, pLine
   local tStatements
   put pLine into tStatements
   replace "'" with quote in tStatements
   replace ";" with return in tStatements
   do tStatements
   _Look pWhat & ":" && pLine
end _Do

-- Has the window drawn as it is, with a wait for it
private command _Draw
   get _Screen()
end _Draw

private command _MakeGraphic pName, pRect, pColor, pMode, pGroup
   if pGroup is empty then create graphic pName
   else create graphic pName in pGroup
   set the style of graphic pName to "rectangle"
   set the filled of graphic pName to true
   set the antialiased of graphic pName to false
   set the backgroundColor of graphic pName to pColor
   set the rect of graphic pName to pRect
   if pMode is not empty then set the layerMode of graphic pName to pMode
end _MakeGraphic

private command _SetGlow pObject, pColor
   local tGlow
   put pColor into tGlow["color"]
   put 255 into tGlow["opacity"]
   put 12 into tGlow["size"]
   put 200 into tGlow["spread"]
   set the outerGlow of pObject to tGlow
end _SetGlow

----------------------------------------------------------------

-- What a script makes, copies and takes away is seen, or not seen any more
on TestNewObjects
   local tWhat
   put "new objects" into tWhat
   _Begin
   _MakeGraphic "A", "20,20,120,120", "red"
   _Look "the first object of a card"
   _MakeGraphic "B", "60,60,160,140", "blue"
   _Look "the second object of a card"
   _Do tWhat, "clone graphic 'A'"
   _Do tWhat, "set the name of last graphic to 'C'; set the rect of graphic 'C' to 90,10,150,90"
   _Do tWhat, "set the layer of graphic 'C' to 1"
   _Do tWhat, "set the layer of graphic 'C' to 2"
   _Do tWhat, "set the layer of graphic 'C' to 3"
   _Do tWhat, "hide graphic 'C'"
   _Do tWhat, "show graphic 'C'"
   _Do tWhat, "delete graphic 'C'"
   _Do tWhat, "undo"
   _Do tWhat, "copy graphic 'B' to this card"
   _Do tWhat, "delete last graphic"
   _Do tWhat, "group graphic 'A' and graphic 'B'"
   _Do tWhat, "clone last group"
   _Do tWhat, "set the layer of last group to 1"
   _Do tWhat, "ungroup group 1"
   _Do tWhat, "delete last group"
end TestNewObjects

-- A static object is drawn together with the static ones next to it. One that moves can be
-- between them.
on TestAnObjectBetweenTwoLayers
   local tWhat
   put "between two layers" into tWhat
   _Begin
   _MakeGraphic "Below", "20,20,120,120", "red"
   _MakeGraphic "Moves", "50,50,70,70", "yellow", "dynamic"
   _Look "one object that moves, and one below it"
   lock screen
   _MakeGraphic "New", "40,40,100,100", "blue"
   set the layer of graphic "New" to 2
   unlock screen
   _Look "a new object between them"
   _Do tWhat, "set the layer of graphic 'New' to 1"
   _Do tWhat, "set the layer of graphic 'New' to 3"
   _Do tWhat, "set the layer of graphic 'New' to 2"
   _Do tWhat, "delete graphic 'Below'"
   _Do tWhat, "set the rect of graphic 'New' to 10,10,110,110"
   _Do tWhat, "delete graphic 'New'"
   _Do tWhat, "delete graphic 'Moves'"
end TestAnObjectBetweenTwoLayers

on TestAnotherLayerMode
   local tWhat
   put "another layerMode" into tWhat
   _Begin
   _MakeGraphic "Below", "20,20,120,120", "red"
   _MakeGraphic "Other", "50,50,70,70", "yellow"
   _MakeGraphic "Above", "60,60,170,130", "cyan"
   _Do tWhat, "set the layerMode of graphic 'Other' to 'dynamic'"
   _Do tWhat, "set the loc of graphic 'Other' to 150,120"
   _Do tWhat, "set the layerMode of graphic 'Other' to 'static'"
   _Do tWhat, "set the loc of graphic 'Other' to 20,120"
   _Do tWhat, "set the layerMode of graphic 'Other' to 'dynamic'; set the loc of graphic 'Other' to 60,60"
   _Do tWhat, "set the layerMode of graphic 'Other' to 'static'; set the loc of graphic 'Other' to 100,60"
   _Do tWhat, "set the ink of graphic 'Other' to 'blendMultiply'"
   _Do tWhat, "set the loc of graphic 'Other' to 60,60"
   _Do tWhat, "set the ink of graphic 'Other' to 'srcCopy'"
end TestAnotherLayerMode

-- What reaches out of an object, such as a glow, is a part of its picture. The sizes let it
-- end before, at and behind the edge of a tile, which is 32 pixels wide.
on TestGlowAtTheEdgeOfATile
   local tWhat, tObject
   repeat for each item tMode in "static,dynamic"
      _Begin
      _MakeGraphic "Alone", "40,40,70,70", "blue", tMode
      create group "Group"
      set the lockLoc of group "Group" to true
      set the rect of group "Group" to 20, 20, 130, 130
      _MakeGraphic "Inside", "40,40,70,70", "blue", empty, "group" && quote & "Group" & quote
      set the layerMode of group "Group" to tMode
      repeat for each item tName in "Alone,Inside"
         put the long id of graphic tName into tObject
         set the visible of graphic "Alone" to (tName is "Alone")
         repeat with tSize = 34 to 58 step 8
            put tMode && tName && tSize into tWhat
            set the rect of tObject to 40, 40, 40 + tSize, 40 + tSize
            _SetGlow tObject, "red"
            _Look tWhat && "with a glow"
            _SetGlow tObject, "0,200,0"
            _Look tWhat && "with a glow of another color"
            set the backgroundColor of tObject to "gray"
            _Look tWhat && "with a glow and another color"
            set the loc of tObject to 75, 75
            _Look tWhat && "with a glow, moved"
         end repeat
         set the outerGlow of tObject to empty
         _Look tMode && tName && "without its glow"
      end repeat
   end repeat
end TestGlowAtTheEdgeOfATile

on TestButtonsAndFields
   local tWhat
   repeat for each item tMode in "static,dynamic"
      put tMode && "button" into tWhat
      _Begin
      _MakeGraphic "Below", "0,60,200,100", "240,240,200"
      create button "Thing"
      set the layerMode of button "Thing" to tMode
      set the rect of button "Thing" to 40, 40, 97, 97
      _Do tWhat, "set the borderWidth of button 'Thing' to 4"
      _Do tWhat, "set the hilite of button 'Thing' to true"
      _Do tWhat, "set the style of button 'Thing' to 'rectangle'"
      _Do tWhat, "set the hilite of button 'Thing' to false"
      _Do tWhat, "set the shadow of button 'Thing' to 6; set the shadow of button 'Thing' to true"
      _Do tWhat, "set the shadowOffset of button 'Thing' to 12"
      _Do tWhat, "set the backgroundColor of button 'Thing' to 'yellow'"
      _Do tWhat, "set the shadow of button 'Thing' to false"
      delete button "Thing"

      put tMode && "field" into tWhat
      create field "Thing"
      set the layerMode of field "Thing" to tMode
      set the rect of field "Thing" to 60, 20, 125, 120
      _Do tWhat, "put 'one,two two,three' into field 'Thing'; replace comma with return in field 'Thing'"
      _Do tWhat, "set the vScrollbar of field 'Thing' to true"
      _Do tWhat, "set the rect of field 'Thing' to 55,30,115,110"
      _Do tWhat, "set the vScrollbar of field 'Thing' to false"
      _Do tWhat, "set the style of field 'Thing' to 'transparent'"
      _Do tWhat, "set the style of field 'Thing' to 'shadow'"
      _Do tWhat, "set the style of field 'Thing' to 'rectangle'"
      _Do tWhat, "put ' and more' after line 2 of field 'Thing'"
      _Do tWhat, "set the backgroundColor of line 1 to 2 of field 'Thing' to 'yellow'"
   end repeat
end TestButtonsAndFields

-- With the look of GTK, a scrollbarWidth of 16 becomes that of the theme when the field
-- gets its next rect, also when that has only moved
on TestScrollbarOfAFieldThatMoves
   _Begin
   create field "Thing"
   put "one" & return & "two" & return & "three" & return & "four" & return & "five" into field "Thing"
   set the vScrollbar of field "Thing" to true
   set the rect of field "Thing" to 20, 20, 110, 80
   set the layerMode of field "Thing" to "dynamic"
   _Do "scrollbar", "set the scrollbarWidth of field 'Thing' to 16"
   _Do "scrollbar", "set the loc of field 'Thing' to 120,70"
   _Do "scrollbar", "set the loc of field 'Thing' to 100,90"
end TestScrollbarOfAFieldThatMoves

----------------------------------------------------------------

private command _MakeGroup pMode, pInsideMode, pOpaque, pFrom
   local tCorner
   create group "Group"
   set the lockLoc of group "Group" to true
   set the margins of group "Group" to 0
   set the rect of group "Group" to 40, 40, 140, 120
   if pOpaque then
      set the backgroundColor of group "Group" to "200,220,255"
      set the opaque of group "Group" to true
   end if
   repeat with tNumber = 1 to 5
      put 40 + pFrom + 24 * (tNumber - 1) into tCorner
      _MakeGraphic "In" & tNumber, (tCorner, tCorner, tCorner + 30, tCorner + 25), \
            item tNumber of "red,green,blue,magenta,orange", pInsideMode, the long id of group "Group"
   end repeat
   set the layerMode of group "Group" to pMode
end _MakeGroup

private command _ChangeGroup pMode
   local tWhat
   repeat for each item tInside in "static,dynamic"
      put pMode && "group," && tInside && "objects" into tWhat
      _Begin
      _MakeGraphic "Below", "0,70,200,90", "240,240,200"
      _MakeGroup pMode, tInside, false, 5
      _MakeGraphic "Above", "100,30,120,130", "orange"
      _Look tWhat
      _Do tWhat, "set the backgroundColor of graphic 'In2' to 'yellow'"
      _Do tWhat, "set the loc of graphic 'In2' to 70,100"
      _Do tWhat, "set the loc of graphic 'In2' to 130,60"
      _Do tWhat, "hide graphic 'In1'"
      _Do tWhat, "show graphic 'In1'"
      _Do tWhat, "set the loc of group 'Group' to 110,100"
      _Do tWhat, "hide group 'Group'"
      _Do tWhat, "show group 'Group'"
      _Do tWhat, "set the rect of group 'Group' to 40,40,110,120"
      _Do tWhat, "set the rect of group 'Group' to 40,40,150,120"
      _Do tWhat, "delete graphic 'In2'"
      _Do tWhat, "clone graphic 'In1'"
      _Do tWhat, "set the relayerGroupedControls to true; set the layer of graphic 'In1' to 4"
      _Do tWhat, "set the layer of graphic 'In1' to 3; set the relayerGroupedControls to false"
      _Do tWhat, "set the layer of group 'Group' to 1"
      _Do tWhat, "set the layer of group 'Group' to top"
      _Do tWhat, "set the backgroundColor of group 'Group' to 'pink'; set the opaque of group 'Group' to true"
      _Do tWhat, "set the opaque of group 'Group' to false"
      _Do tWhat, "set the borderWidth of group 'Group' to 4; set the showBorder of group 'Group' to true"
      _Do tWhat, "set the showBorder of group 'Group' to false"
      _Do tWhat, "set the showName of group 'Group' to true"
      _Do tWhat, "set the showName of group 'Group' to false"
      _Do tWhat, "set the vScrollbar of group 'Group' to true"
      _Do tWhat, "set the vScroll of group 'Group' to 12"
      _Do tWhat, "set the vScrollbar of group 'Group' to false"
      _SetGlow the long id of group "Group", "red"
      _Look tWhat & ": a glow"
      _Do tWhat, "set the outerGlow of group 'Group' to empty"
      _Do tWhat, "set the ink of group 'Group' to 'blendMultiply'"
      _Do tWhat, "set the ink of group 'Group' to 'srcCopy'"
      _Do tWhat, "set the blendLevel of group 'Group' to 50"
      _Do tWhat, "set the blendLevel of group 'Group' to 0"
      _Do tWhat, "set the layerClipRect of group 'Group' to 60,50,110,100"
      _Do tWhat, "set the layerClipRect of group 'Group' to 40,60,90,90"
      _Do tWhat, "set the layerClipRect of group 'Group' to empty"
      _Do tWhat, "ungroup group 'Group'"
      _Do tWhat, "group graphic 'In1' and graphic 'In3'"
      _Do tWhat, "delete last group"
   end repeat
end _ChangeGroup

on TestStaticGroup
   _ChangeGroup "static"
end TestStaticGroup

on TestDynamicGroup
   _ChangeGroup "dynamic"
end TestDynamicGroup

on TestScrollingGroup
   _ChangeGroup "scrolling"
end TestScrollingGroup

on TestContainerGroup
   _ChangeGroup "container"
end TestContainerGroup

-- What is kept of a group lasts while it is hidden
on TestChangesInAHiddenGroup
   local tWhat, tStatement
   repeat for each item tMode in "static,dynamic,scrolling,container"
      repeat for each item tInside in "static,dynamic"
         put tMode && "group," && tInside && "objects, while it is hidden" into tWhat
         _Begin
         _MakeGroup tMode, tInside, false, 0
         repeat for each line tStatement in \
               "set the backgroundColor of graphic 'In2' to 'yellow'" & return & \
               "hide graphic 'In1'" & return & \
               "show graphic 'In1'" & return & \
               "set the loc of graphic 'In1' to 110,60" & return & \
               "delete graphic 'In1'" & return & \
               "set the backgroundColor of group 'Group' to 'yellow'"
            _Draw
            hide group "Group"
            _Draw
            replace "'" with quote in tStatement
            do tStatement
            _Draw
            show group "Group"
            replace quote with "'" in tStatement
            _Look tWhat & ":" && tStatement
         end repeat
      end repeat
   end repeat
end TestChangesInAHiddenGroup

private command _ScrollGroup pMode
   local tWhat, tScroll
   repeat for each item tOpaque in "false,true"
      -- The content can begin away from the corner of the group
      repeat for each item tFrom in "0,15"
         put pMode && "group, opaque" && tOpaque & ", content from" && tFrom into tWhat
         _Begin
         _MakeGroup pMode, "static", tOpaque, tFrom
         _Look tWhat
         repeat for each item tScroll in "5,16,60,0"
            _Do tWhat, "set the vScroll of group 'Group' to" && tScroll
            _Do tWhat, "set the hScroll of group 'Group' to" && tScroll
         end repeat
         repeat for each item tScroll in "5,16,60,20,0"
            set the hScroll of group "Group" to tScroll
            set the vScroll of group "Group" to tScroll
            _Draw
         end repeat
         _Look tWhat & ": there and back"
         _Do tWhat, "set the loc of graphic 'In1' to 55,75"
         _Do tWhat, "set the loc of graphic 'In1' to 30,30"
         _Do tWhat, "set the vScroll of group 'Group' to 20"
         _Do tWhat, "set the loc of graphic 'In1' to 60,60"
         _Do tWhat, "set the rect of group 'Group' to 40,40,170,150"
         _Do tWhat, "set the rect of group 'Group' to 40,40,100,100"
         _Do tWhat, "set the rect of group 'Group' to 20,20,190,150"
         _Do tWhat, "delete graphic 'In1'"
         _Do tWhat, "delete graphic 'In5'"
         _Do tWhat, "set the rect of group 'Group' to 10,10,195,158"
         _Do tWhat, "set the opaque of group 'Group' to not the opaque of group 'Group'"
         _Do tWhat, "set the lockLoc of group 'Group' to false; set the loc of graphic 'In2' to 100,100"
         _Do tWhat, "set the loc of graphic 'In2' to 50,50"
      end repeat
   end repeat
end _ScrollGroup

on TestScrollOfADynamicGroup
   _ScrollGroup "dynamic"
end TestScrollOfADynamicGroup

on TestScrollOfAScrollingGroup
   _ScrollGroup "scrolling"
end TestScrollOfAScrollingGroup

on TestScrollOfAContainerGroup
   _ScrollGroup "container"
end TestScrollOfAContainerGroup

private command _MakeGroupInAGroup pOuter, pInner, pInside
   _Begin
   _MakeGraphic "Below", "10,10,190,60", "200,220,255"
   create group "Outer"
   create group "Inner" in group "Outer"
   _MakeGraphic "Leaf", "40,40,140,120", "200,100,50", pInside, the long id of group "Inner"
   create button "Button" in group "Inner"
   set the style of button "Button" to "rectangle"
   set the rect of button "Button" to 60, 60, 120, 90
   set the layerMode of button "Button" to pInside
   create field "Field" in group "Outer"
   put "Outside the inner one" into field "Field"
   set the rect of field "Field" to 30, 20, 110, 45
   set the lockLoc of group "Inner" to true
   set the rect of group "Inner" to 50, 50, 130, 110
   set the lockLoc of group "Outer" to true
   set the rect of group "Outer" to 35, 30, 120, 100
   _MakeGraphic "Above", "100,90,180,140", "120,200,120"
   set the layerMode of group "Outer" to pOuter
   set the layerMode of group "Inner" to pInner
   _Draw
end _MakeGroupInAGroup

private command _ChangeGroupInAGroup pOuter
   local tWhat
   repeat for each item tInner in "static,dynamic,scrolling,container"
      repeat for each item tInside in "static,dynamic"
         put pOuter && "outer group," && tInner && "inner one," && tInside && "objects" into tWhat
         _MakeGroupInAGroup pOuter, tInner, tInside
         _Look tWhat
         _Do tWhat, "set the hScroll of group 'Outer' to 10"
         _Do tWhat, "set the vScroll of group 'Inner' to 10"
         _Do tWhat, "set the loc of group 'Outer' to 100,80"
         _Do tWhat, "set the loc of group 'Inner' to 90,70"
         _Do tWhat, "set the backgroundColor of graphic 'Leaf' to 'blue'"
         _Do tWhat, "hide group 'Inner'"
         _Do tWhat, "hide group 'Outer'"
         _Do tWhat, "set the label of button 'Button' to 'Other'; show group 'Inner'"
         _Do tWhat, "show group 'Outer'"
         _Do tWhat, "set the layerClipRect of group 'Outer' to 60,60,110,110"
         _Do tWhat, "set the layerClipRect of group 'Inner' to 70,50,100,90"
         _Do tWhat, "set the layerClipRect of group 'Outer' to empty"
         _Do tWhat, "set the layerClipRect of group 'Inner' to empty"
         _Do tWhat, "set the textSize of group 'Outer' to 20"
         _Do tWhat, "set the opaque of group 'Outer' to true"
         _Do tWhat, "set the blendLevel of group 'Inner' to 50"
         _Do tWhat, "set the blendLevel of group 'Outer' to 50"
         _Do tWhat, "set the blendLevel of group 'Inner' to 0; set the blendLevel of group 'Outer' to 0"
         _Do tWhat, "set the relayerGroupedControls to true; set the layer of button 'Button' to 1"
         _Do tWhat, "delete group 'Inner' of group 'Outer'"
      end repeat
   end repeat
end _ChangeGroupInAGroup

on TestGroupInAStaticGroup
   _ChangeGroupInAGroup "static"
end TestGroupInAStaticGroup

on TestGroupInADynamicGroup
   _ChangeGroupInAGroup "dynamic"
end TestGroupInADynamicGroup

on TestGroupInAScrollingGroup
   _ChangeGroupInAGroup "scrolling"
end TestGroupInAScrollingGroup

on TestGroupInAContainerGroup
   _ChangeGroupInAGroup "container"
end TestGroupInAContainerGroup

-- A group whose content begins away from its corner, with its scrollbars, that moves
on TestScrolledGroupThatMoves
   local tWhat
   repeat for each item tMode in "static,dynamic,scrolling,container"
      repeat for each item tLeft in "132,90,20"
         put tMode && "group with scrollbars, from" && tLeft into tWhat
         _Begin
         _MakeGraphic "Under", "60,50,130,100", "200,90,90"
         create button "Inside"
         set the rect of button "Inside" to 80, 80, 150, 104
         group graphic "Under" and button "Inside"
         set the name of last group to "Group"
         set the lockLoc of group "Group" to true
         set the rect of group "Group" to 50, 40, 135, 105
         set the hScrollbar of group "Group" to true
         set the vScrollbar of group "Group" to true
         set the layerMode of group "Group" to tMode
         set the topLeft of group "Group" to tLeft, -16
         _Look tWhat
         _Do tWhat, "set the boundingRect of group 'Group' to 60,50,190,150"
         _Do tWhat, "set the topLeft of group 'Group' to 35,-16"
         _Do tWhat, "set the unboundedVScroll of group 'Group' to true"
         _Do tWhat, "set the topLeft of group 'Group' to 35,20"
         _Do tWhat, "set the threeD of group 'Group' to true"
         _Do tWhat, "set the topLeft of group 'Group' to 60,30"
      end repeat
   end repeat
end TestScrolledGroupThatMoves

----------------------------------------------------------------

private command _MakeObject pKind, pRect
   switch pKind
      case "field"
         create field "Thing"
         put "Some words that are long" & return & "and a second line" & return & "third line" into field "Thing"
         break
      case "scale"
      case "progress"
      case "scrollbar"
         create scrollbar "Thing"
         set the style of scrollbar "Thing" to pKind
         set the showValue of scrollbar "Thing" to true
         break
      case "image"
         create image "Thing"
         set the lockLoc of image "Thing" to true
         break
      case "graphic"
         _MakeGraphic "Thing", pRect, "100,200,50"
         set the label of graphic "Thing" to "Before before before"
         set the showName of graphic "Thing" to true
         break
      default
         create button "Thing"
         if pKind is among the items of "tabbed,option,comboBox" then
            set the style of button "Thing" to "menu"
            set the menuMode of button "Thing" to pKind
            set the text of button "Thing" to "One" & return & "Two" & return & "Three"
         else
            set the style of button "Thing" to pKind
         end if
         if pKind is not "tabbed" then set the label of button "Thing" to "Before before before"
   end switch
   set the rect of control "Thing" to pRect
   if pKind is "image" then
      local tData
      repeat with tPixel = 1 to the width of image "Thing" * the height of image "Thing"
         put numToByte(255) & numToByte((tPixel * 7) mod 256) & numToByte((tPixel * 31) mod 256) & \
               numToByte((tPixel * 101) mod 256) after tData
      end repeat
      set the imageData of image "Thing" to tData
   end if
end _MakeObject

constant kKinds = "standard,rectangle,checkbox,tabbed,option,comboBox,field,scale,progress,scrollbar,image,graphic"

-- What is kept of an object that is partly outside the window is right when it comes in
on TestObjectsThatComeIn
   repeat for each item tKind in kKinds
      _Begin
      _MakeObject tKind, "50,40,130,80"
      set the layerMode of control "Thing" to "dynamic"
      repeat for each line tPlace in "-37,60" & return & "60,-21" & return & "160,61" & return & "60,140"
         set the topLeft of control "Thing" to tPlace
         _Look tKind && "at" && tPlace
         set the topLeft of control "Thing" to 50, 40
         _Look tKind && "that comes in from" && tPlace
      end repeat
   end repeat
end TestObjectsThatComeIn

-- Labels and icons, and the tabs of a tabbed button, are drawn at places that are rounded.
-- Left of the window and above it, too, they are where they are when the object is in it.
on TestLabelsBesideTheWindow
   local tIcon, tTop, tPlaces, tInside
   _Begin
   _MakeObject "image", "160,130,180,150"
   put the id of image "Thing" into tIcon
   set the name of image "Thing" to "Icon"
   repeat for each item tKind in "rectangle,icon,tabbed"
      if there is a button "Thing" then delete button "Thing"
      if tKind is "tabbed" then
         _MakeObject "tabbed", "50,40,150,75"
      else
         _MakeObject "rectangle", "50,40,150,75"
         set the label of button "Thing" to "gypq"
         if tKind is "icon" then
            set the icon of button "Thing" to tIcon
            set the showIcon of button "Thing" to true
         end if
      end if
      repeat with tHeight = 34 to 35
         set the height of button "Thing" to tHeight
         repeat with tTop = -9 to -6
            set the topLeft of button "Thing" to 20, 10
            put _Part(20, 10 - tTop, 120, tHeight + tTop) into tInside
            set the topLeft of button "Thing" to 20, tTop
            TestAssert tKind && tHeight && "high looks the same at" && tTop, \
                  _Part(20, 0, 120, tHeight + tTop) is tInside
         end repeat
         repeat for each item tLeft in "-23,-6"
            set the topLeft of button "Thing" to 20, 10
            put _Part(20 - tLeft, 10, 100 + tLeft, tHeight) into tInside
            set the topLeft of button "Thing" to tLeft, 10
            TestAssert tKind && tHeight && "high looks the same at the left" && tLeft, \
                  _Part(0, 10, 100 + tLeft, tHeight) is tInside
         end repeat
      end repeat
   end repeat
end TestLabelsBesideTheWindow

-- A part of what the screen shows of the window
private function _Part pLeft, pTop, pWidth, pHeight
   local tPicture, tPart
   put _Screen() into tPicture
   if pLeft + pWidth > kWidth then put kWidth - pLeft into pWidth
   repeat with tRow = pTop to pTop + pHeight - 1
      put byte (tRow * kWidth + pLeft) * 4 + 1 to (tRow * kWidth + pLeft + pWidth) * 4 of tPicture after tPart
   end repeat
   return tPart
end _Part

----------------------------------------------------------------

-- Inks are drawn as they are without acceleratedRendering. Not in this list: the inks of
-- before LiveCode 2.7 but srcCopy, clear and transparent, and blendDst. The accelerated window works out what
-- they mean, where the plain one draws the object, or nothing.
constant kInks = "srcCopy,transparent,blendClear,blendSrcOver,blendDstOver,blendSrcIn,blendDstIn,blendSrcOut,blendDstOut,blendSrcAtop,blendDstAtop,blendXor,blendPlus,blendMultiply,blendScreen,blendOverlay,blendDarken,blendLighten,blendDodge,blendBurn,blendHardLight,blendSoftLight,blendDifference,blendExclusion"

on TestInks
   repeat for each item tKind in "graphic,rectangle,image"
      _Begin
      _MakeGraphic "A", "20,20,120,120", "200,100,50"
      _MakeGraphic "B", "20,90,170,130", "50,100,200"
      _MakeObject tKind, "50,50,150,110"
      repeat for each item tInk in kInks
         set the ink of control "Thing" to tInk
         _Look tKind && "with the ink" && tInk
         repeat for each item tLevel in "40,100"
            set the blendLevel of control "Thing" to tLevel
            _Look tKind && "with the ink" && tInk && "and the blendLevel" && tLevel
         end repeat
         set the blendLevel of control "Thing" to 0
      end repeat
   end repeat
end TestInks

-- The edges of what is black, which are partly transparent. (The ink transparent left them out.
-- Whether a label shows that depends on the font: its letters have to reach out of the button.)
on TestBlackEdges
   repeat for each item tInk in kInks
      _Begin
      _MakeGraphic "Below", "20,20,120,120", "200,100,50"
      create graphic "Thing"
      set the style of graphic "Thing" to "oval"
      set the filled of graphic "Thing" to true
      set the antialiased of graphic "Thing" to true
      set the backgroundColor of graphic "Thing" to "black"
      set the rect of graphic "Thing" to 40, 40, 150, 90
      set the ink of graphic "Thing" to tInk
      _Look "a black oval with the ink" && tInk
   end repeat
end TestBlackEdges

-- The layerMode container is for groups. Another object is drawn right with it, too
on TestContainerThatIsNoGroup
   local tWhat
   repeat for each item tInk in "srcCopy,blendSrcOver,blendMultiply,blendClear,blendDifference"
      repeat for each item tKind in "graphic,rectangle,field"
         repeat for each item tUnder in "static,dynamic"
            put tKind && "with" && tInk && "over a" && tUnder && "object" into tWhat
            _Begin
            _MakeGraphic "Below", "20,20,120,120", "yellow", tUnder
            _MakeObject tKind, "60,60,150,140"
            set the layerMode of control "Thing" to "container"
            set the ink of control "Thing" to tInk
            _Look tWhat
            _MakeGraphic "Above", "100,30,170,100", "blue", "dynamic"
            _Look tWhat && "and below one that moves"
            _Do tWhat, "set the loc of graphic 'Above' to 90,110"
            _Do tWhat, "set the loc of control 'Thing' to 70,90"
            _Do tWhat, "set the loc of graphic 'Below' to 130,60"
            _Do tWhat, "set the loc of graphic 'Below' to 80,90"
         end repeat
      end repeat
   end repeat
end TestContainerThatIsNoGroup

----------------------------------------------------------------

-- The handles of a selected object, and of a polygon whose points are edited
on TestHandles
   local tWhat, tColor
   put the selectionHandleColor into tColor
   set the selectGroupedControls to true
   repeat for each item tHandles in "selected,edited"
      put tHandles && "polygon" into tWhat
      _Begin
      _MakePolygon tHandles
      _Look tWhat
      _Do tWhat, "set the selectionHandleColor to 'red'"
      _Do tWhat, "set the lockLoc of graphic 'Thing' to true"
      _Do tWhat, "set the lockLoc of graphic 'Thing' to false"
      _Do tWhat, "hide graphic 'Thing'"
      _Do tWhat, "show graphic 'Thing'"
      _Do tWhat, "set the left of graphic 'Thing' to 100"
      _Do tWhat, "delete graphic 'Thing'"
      _MakePolygon tHandles
      group graphic "Thing"
      set the name of last group to "Group"
      if tHandles is "selected" then set the selected of graphic "Thing" to true
      _Look tWhat && "in a group"
      _Do tWhat, "hide group 'Group'"
      _Do tWhat, "show group 'Group'"
      _Do tWhat, "set the left of group 'Group' to 100"
      _Do tWhat, "set the lockLoc of group 'Group' to true; set the rect of group 'Group' to 100,50,160,80"
      _Do tWhat, "set the hScroll of group 'Group' to 20"
      _Do tWhat, "set the vScroll of group 'Group' to 10"
      _Do tWhat, "delete group 'Group'"
   end repeat
   set the selectionHandleColor to tColor
   set the selectGroupedControls to false
end TestHandles

private command _MakePolygon pHandles
   create graphic "Thing"
   set the style of graphic "Thing" to "polygon"
   set the points of graphic "Thing" to "60,50" & return & "120,60" & return & "90,100"
   if pHandles is "edited" then set the editMode of graphic "Thing" to "polygon"
   else set the selected of graphic "Thing" to true
end _MakePolygon

----------------------------------------------------------------

-- A window that is shown again shows what was changed while it was hidden
on TestWindowThatWasHidden
   local tWhat, tStatement
   put "hidden window" into tWhat
   _Begin
   _MakeGraphic "A", "20,20,120,120", "red"
   create card
   set the backgroundColor of this card to "yellow"
   go to card 1 of this stack
   _Look "shown for the first time"
   repeat for each line tStatement in \
         "set the backgroundColor of graphic 'A' to 'blue'" & return & \
         "set the rect of graphic 'A' to 100,60,190,150" & return & \
         "hide graphic 'A'" & return & \
         "show graphic 'A'" & return & \
         "delete graphic 'A'" & return & \
         "go to card 2 of this stack" & return & \
         "set the backgroundColor of this card to 'green'"
      hide stack "Accelerated"
      wait 80 milliseconds with messages
      replace "'" with quote in tStatement
      do tStatement
      wait 80 milliseconds with messages
      show stack "Accelerated"
      wait 80 milliseconds with messages
      replace quote with "'" in tStatement
      _LookOnly tWhat & ":" && tStatement
   end repeat
end TestWindowThatWasHidden

-- What is changed while the screen is locked is not to be seen when the window comes, and
-- all of the window is there.
on TestWindowShownWhileTheScreenIsLocked
   _Begin
   _MakeGraphic "A", "20,20,120,120", "red"
   _Draw
   hide stack "Accelerated"
   wait 80 milliseconds with messages
   lock screen
   set the backgroundColor of graphic "A" to "blue"
   show stack "Accelerated"
   wait 80 milliseconds with messages
   unlock screen
   wait 80 milliseconds with messages
   _LookOnly "shown while the screen was locked, unlocked"
end TestWindowShownWhileTheScreenIsLocked

on TestStackOpenedInvisible
   _Begin
   _MakeGraphic "A", "20,20,120,120", "red"
   set the acceleratedRendering of this stack to false
   close stack "Accelerated"
   go invisible stack "Accelerated"
   set the acceleratedRendering of this stack to true
   wait 80 milliseconds with messages
   show stack "Accelerated"
   wait 80 milliseconds with messages
   _LookOnly "opened invisible and shown"
end TestStackOpenedInvisible

-- As _Look, but of a card that keeps its color
private command _LookOnly pWhat
   local tShown
   put _Screen() into tShown
   set the acceleratedRendering of this stack to false
   if _LooksLike(tShown, _Screen()) then
      TestAssert pWhat, true
   else
      TestDiagnostic "not as without acceleratedRendering:" && sDifference
      TestAssert pWhat, false
   end if
   set the acceleratedRendering of this stack to true
   wait 80 milliseconds with messages
end _LookOnly

----------------------------------------------------------------

-- What the engine makes of a layerMode, for the look that the object has:
-- the object, its look, and the mode for static, dynamic, scrolling and container
on TestEffectiveLayerMode
   local tTable, tObject, tLook, tExpected, tName
   put "button		static,dynamic,dynamic,static" & return & \
         "button	blendLevel	static,dynamic,dynamic,static" & return & \
         "button	ink	dynamic,dynamic,dynamic,dynamic" & return & \
         "button	opaque	static,dynamic,dynamic,static" & return & \
         "group		static,dynamic,scrolling,container" & return & \
         "group	layerClipRect	static,dynamic,scrolling,container" & return & \
         "group	blendLevel	static,dynamic,scrolling,dynamic" & return & \
         "group	ink	dynamic,dynamic,scrolling,dynamic" & return & \
         "group	opaque	static,dynamic,dynamic,static" & return & \
         "group	showBorder	static,dynamic,dynamic,static" & return & \
         "group	showName	static,dynamic,dynamic,static" into tTable
   _Begin
   repeat for each line tLine in tTable
      set the itemDelimiter to tab
      put item 1 of tLine into tObject
      put item 2 of tLine into tLook
      put item 3 of tLine into tExpected
      set the itemDelimiter to comma
      create button "Thing"
      set the rect of button "Thing" to 40, 40, 100, 80
      if tObject is "group" then
         set the name of button "Thing" to "Inside"
         group button "Inside"
         set the name of last group to "Thing"
         set the opaque of group "Thing" to false
         set the showBorder of group "Thing" to false
      end if
      put the long id of control "Thing" into tName
      switch tLook
         case "layerClipRect"
            set the layerClipRect of tName to 50, 50, 90, 70
            break
         case "blendLevel"
            set the blendLevel of tName to 50
            break
         case "ink"
            set the ink of tName to "blendMultiply"
            break
         case "opaque"
            set the opaque of tName to true
            break
         case "showBorder"
            set the showBorder of tName to true
            break
         case "showName"
            set the showName of tName to true
            break
      end switch
      repeat with tNumber = 1 to 4
         set the layerMode of tName to item tNumber of "static,dynamic,scrolling,container"
         _Draw
         TestAssertIs "the effective layerMode of a" && tObject && tLook && "with the layerMode" && \
               the layerMode of tName, the effective layerMode of tName, item tNumber of tExpected
      end repeat
      delete tName
   end repeat
end TestEffectiveLayerMode
