script "CoreInterfaceImageEditing"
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
The tool that is chosen, and what the paint tools make of an image: a stroke of
each, what the select tool selects, and what cut, paste, flip, rotate and undo
do with it.

An image is looked at ten points apart: "." is white, "F" what is filled (blue),
"L" a line (red), "-" nothing at all.
*/

constant kStack = "ImageEditingTest"
constant kNumbers = "lineSize,polySides,roundRadius,gridSize,dragSpeed"
constant kOthers = "filled,centered,roundEnds,grid,dashes,penColor,brushColor,brush,eraser,spray"

-- White paper, and paper with a rectangle of 20 by 10 at 20,20
constant kWhite = "........../........../........../........../........../........../........../........../........../.........."
constant kDrawn = "........../........../..FF....../........../........../........../........../........../........../.........."

local sBefore

private function _Setting pName
   local tValue
   do "put the" && pName && "into tValue"
   return tValue
end _Setting

private command _Set pName, pValue
   try
      do "set the" && pName && "to pValue"
   end try
end _Set

on TestSetup
   local tName
   repeat for each item tName in kNumbers & comma & kOthers
      put _Setting(tName) into sBefore[tName]
   end repeat
end TestSetup

on TestTeardown
   local tName
   choose browse tool
   repeat for each item tName in kNumbers & comma & kOthers
      _Set tName, sBefore[tName]
   end repeat
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTeardown

-- A stack with an image "Paper" of 100 by 100 in its corner, and an image
-- "Other" beside it
private command _Prepare
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 50,50,350,250
   create image "Paper"
   set the rect of image "Paper" to 0,0,100,100
   create image "Other"
   set the rect of image "Other" to 120,0,220,100
   _Clean "Paper"
   _Clean "Other"

   set the penColor to "255,0,0"
   set the brushColor to "0,0,255"
   set the lineSize to 1
   set the filled to true
   set the centered to false
   set the roundEnds to false
   set the grid to false
   set the dashes to empty
   -- The mouse goes at once to where it is dragged
   set the dragSpeed to 0
end _Prepare

private command _Clean pName
   local tPaper, tOpaque
   repeat 100 * 100
      put numToByte(255) & numToByte(255) & numToByte(255) & numToByte(255) after tPaper
      put numToByte(255) after tOpaque
   end repeat
   set the alphaData of image pName to tOpaque
   set the imageData of image pName to tPaper
end _Clean

-- A clean image with a rectangle in it
private command _Draw pName
   local tLeft
   _Clean pName
   put the left of image pName into tLeft
   choose rectangle tool
   drag from tLeft + 20, 20 to tLeft + 40, 30
   choose browse tool
end _Draw

-- And a part of it selected
private command _DrawAndSelect pName
   local tLeft
   _Draw pName
   put the left of image pName into tLeft
   choose select tool
   drag from tLeft + 10, 10 to tLeft + 60, 60
end _DrawAndSelect

-- What an image shows, rows from the top with "/" between
private function _Map pName
   local tData, tAlpha, tRow, tColumn, tAt, tMap
   put the imageData of image pName into tData
   put the alphaData of image pName into tAlpha
   repeat with tRow = 1 to the height of image pName div 10
      repeat with tColumn = 1 to the width of image pName div 10
         put (tRow * 10 - 5) * the width of image pName + tColumn * 10 - 5 into tAt
         if byteToNum(byte tAt + 1 of tAlpha) is 0 then
            put "-" after tMap
            next repeat
         end if
         put tAt * 4 into tAt
         switch byteToNum(byte tAt + 2 of tData) & comma & byteToNum(byte tAt + 3 of tData) & comma & byteToNum(byte tAt + 4 of tData)
            case "255,255,255"
               put "." after tMap
               break
            case "255,0,0"
               put "L" after tMap
               break
            case "0,0,255"
               put "F" after tMap
               break
            default
               put "?" after tMap
         end switch
      end repeat
      put "/" after tMap
   end repeat
   delete the last char of tMap
   return tMap
end _Map

----------------------------------------------------------------
-- The tool

private command _TestTool pName, pReads
   local tError
   try
      do "choose" && pName && "tool"
   catch tError
   end try
   TestAssertIs "the" && pName && "tool can be chosen", tError, empty
   TestAssertIs "   and is the tool", the tool, pReads
end _TestTool

on TestImageEditingEachTool
   local tName, tError
   repeat for each item tName in "browse,pointer,button,field,scrollbar,graphic,image,player,select,pencil,bucket,brush,eraser,spray,rectangle,line,oval,polygon,curve,regular polygon,dropper,text"
      _TestTool tName, tName && "tool"
   end repeat
   _TestTool "spray can", "spray tool"
   _TestTool "rect", "rectangle tool"
   _TestTool "round rect", "rounded rectangle tool"
   _TestTool "regular", "regular polygon tool"

   try
      choose hand tool
   catch tError
   end try
   TestAssert "there is no hand tool", TestErrorMatches(tError, "EE_CHOOSE_BADTOOL")
   TestAssertIs "   and the tool stays", the tool, "regular polygon tool"
end TestImageEditingEachTool

on TestImageEditingNewTool
   _Prepare
   set the script of this card to "on newTool pTool" & return & \
         "set the uTools of me to the uTools of me & pTool & slash" & return & "end newTool"
   send "choose oval tool" to this card
   TestAssertIs "the card whose script chooses a tool gets newTool", the uTools of this card, "oval/"
   send "choose oval tool" to this card
   TestAssertIs "   but not for the tool that it is", the uTools of this card, "oval/"
   send "choose browse tool" to this card
   TestAssertIs "   and for the next one again", the uTools of this card, "oval/browse/"
end TestImageEditingNewTool

----------------------------------------------------------------
-- A stroke of each

private command _TestStroke pTool, pFrom, pTo, pMap
   _Clean "Paper"
   do "choose" && pTool && "tool"
   drag from pFrom to pTo
   choose browse tool
   TestAssertIs "a stroke of the" && pTool && "tool", _Map("Paper"), pMap
end _TestStroke

-- Brushes are pictures: this one is a square of 11 by 11
private command _MakeBrush
   local tDot
   create image "Dot"
   set the rect of image "Dot" to 240,150,251,161
   repeat 11 * 11
      put numToByte(0) & numToByte(0) & numToByte(0) & numToByte(0) after tDot
   end repeat
   set the imageData of image "Dot" to tDot
   set the brush to the id of image "Dot"
   set the eraser to the id of image "Dot"
   set the spray to the id of image "Dot"
end _MakeBrush

on TestImageEditingStrokes
   _Prepare
   _MakeBrush
   set the lineSize to 5
   _TestStroke "bucket", "25,25", "25,25", replaceText(kWhite, "\.", "F")
   _TestStroke "brush", "25,25", "55,55", "........../........../..FF....../...FF...../....FF..../.....FF.../........../........../........../.........."
   _TestStroke "eraser", "25,25", "55,55", "........../........../..--....../...--...../....--..../.....--.../........../........../........../.........."
   _TestStroke "spray", "25,25", "55,55", "........../........../..FF....../..FF....../........../.....FF.../.....FF.../........../........../.........."
   _TestStroke "pencil", "25,25", "55,55", "........../........../..L......./...L....../....L...../........../........../........../........../.........."
   _TestStroke "line", "25,25", "55,55", "........../........../..L......./...L....../....L...../.....L..../........../........../........../.........."
   _TestStroke "rectangle", "25,25", "75,55", "........../........../..LLLLLL../..LFFFFL../..LFFFFL../..LLLLLL../........../........../........../.........."
   _TestStroke "round rect", "25,25", "75,55", "........../........../...LLLL.../..LFFFFL../..LFFFFL../...LLLL.../........../........../........../.........."
   _TestStroke "oval", "25,25", "75,55", "........../........../....LL..../..LFFFFL../..LFFFFL../....LL..../........../........../........../.........."

   -- With the mouse on its way for a while
   set the dragSpeed to 1000
   _TestStroke "brush", "25,25", "55,55", "........../........../..FF....../...FF...../....FF..../.....FF.../........../........../........../.........."
   _TestStroke "pencil", "25,25", "55,55", "........../........../..L......./...L....../....L...../........../........../........../........../.........."
   _TestStroke "line", "25,25", "55,55", "........../........../..L......./...L....../....L...../.....L..../........../........../........../.........."
   _TestStroke "rectangle", "25,25", "75,55", "........../........../..LLLLLL../..LFFFFL../..LFFFFL../..LLLLLL../........../........../........../.........."
end TestImageEditingStrokes

on TestImageEditingStrokesInTwoImages
   _Prepare
   choose rectangle tool
   drag from 20,20 to 40,30
   drag from 160,60 to 190,90
   drag from 60,60 to 90,90
   choose browse tool
   TestAssertIs "what is drawn in one image is there", _Map("Paper"), "........../........../..FF....../........../........../........../......FFF./......FFF./......FFF./.........."
   TestAssertIs "   and what is drawn in another is in that", _Map("Other"), "........../........../........../........../........../........../....FFF.../....FFF.../....FFF.../.........."
end TestImageEditingStrokesInTwoImages

----------------------------------------------------------------
-- The select tool

on TestImageEditingSelection
   _Prepare
   _Draw "Paper"
   choose select tool
   TestAssertIs "nothing is selected at first", the selectedImage, empty
   drag from 10,10 to 60,60
   TestAssertIs "a part of an image is selected, and that is the selectedImage", the selectedImage, "image 1"
   TestAssertIs "   which changes nothing in it", _Map("Paper"), kDrawn

   drag from 30,30 to 60,60
   TestAssertIs "what is selected can be moved", the selectedImage, "image 1"
   choose browse tool
   TestAssertIs "   and stays there when another tool is chosen", _Map("Paper"), "........../.-----..../.-----..../.-----..../.---....../.---.FF.../........../........../........../.........."
   TestAssertIs "   and then nothing is selected", the selectedImage, empty

   _DrawAndSelect "Paper"
   set the dragSpeed to 1000
   drag from 30,30 to 60,60
   set the dragSpeed to 0
   choose browse tool
   TestAssertIs "what is selected can be moved slowly", _Map("Paper"), "........../.-----..../.-----..../.-----..../.---....../.---.FF.../........../........../........../.........."

   _DrawAndSelect "Paper"
   drag from 130,10 to 160,40
   TestAssertIs "a part of another image is selected", the selectedImage, "image 2"
   delete image "Other"
   TestAssertIs "   and nothing once that is deleted", the selectedImage, empty
end TestImageEditingSelection

on TestImageEditingSelectedPart
   _Prepare
   _DrawAndSelect "Paper"
   flip horizontal
   choose browse tool
   TestAssertIs "what is selected can be flipped", _Map("Paper"), "........../........../...FF...../........../........../........../........../........../........../.........."

   _DrawAndSelect "Paper"
   flip vertical
   choose browse tool
   TestAssertIs "   upside down too", _Map("Paper"), "........../........../........../........../..FF....../........../........../........../........../.........."

   _DrawAndSelect "Paper"
   rotate by 90
   choose browse tool
   TestAssertIs "   and rotated", _Map("Paper"), "........../........../........../..F......./..F......./........../........../........../........../.........."

   _DrawAndSelect "Paper"
   delete
   TestAssertIs "   and deleted", _Map("Paper"), "........../.-----..../.-----..../.-----..../.-----..../.-----..../........../........../........../.........."
   TestAssertIs "   which leaves the image", the number of images, 2
   choose browse tool

   _DrawAndSelect "Paper"
   type numToChar(8)
   TestAssertIs "   also with the backspace key", _Map("Paper"), "........../.-----..../.-----..../.-----..../.-----..../.-----..../........../........../........../.........."
   TestAssertIs "   which leaves the image", the number of images, 2
   choose browse tool

   -- With nothing selected
   _Draw "Paper"
   rotate by 90
   TestAssertIs "nothing is rotated when nothing is selected", _Map("Paper"), kDrawn
   flip vertical
   TestAssertIs "   nor flipped", _Map("Paper"), kDrawn
end TestImageEditingSelectedPart

on TestImageEditingCopyAndPaste
   _Prepare
   lock the clipboard
   _DrawAndSelect "Paper"
   copy
   TestAssertIs "what is selected can be copied", the clipboard, "image"
   TestAssertIs "   and stays as it is", _Map("Paper"), kDrawn
   paste
   TestAssertIs "   and pasted", the number of images, 2
   TestAssertIs "   which chooses the select tool", the tool, "select tool"
   TestAssertIs "   and selects it", the selectedImage, "image 1"
   drag from 30,30 to 60,60
   choose browse tool
   TestAssertIs "   to be moved", _Map("Paper"), "........../........../..FF....../........../........../.....FF.../........../........../........../.........."

   _DrawAndSelect "Paper"
   cut
   TestAssertIs "what is selected can be cut", _Map("Paper"), "........../.-----..../.-----..../.-----..../.-----..../.-----..../........../........../........../.........."
   choose select tool
   drag from 130,10 to 200,80
   paste
   choose browse tool
   TestAssertIs "   and pasted in another image", _Map("Other"), "........../........../........../...FF...../........../........../........../........../........../.........."
   TestAssertIs "   which makes no new one", the number of images, 2
   paste
   TestAssertIs "but one is made when nothing is selected", the number of images, 3
   TestAssertIs "   as large as what was cut", the width of image 3 & "x" & the height of image 3, "51x51"
   TestAssertIs "   and the tool stays", the tool, "browse tool"
   unlock the clipboard
end TestImageEditingCopyAndPaste

on TestImageEditingCopyAndPasteWithKeys
   TestSkipIfNot "ui"
   _Prepare
   _DrawAndSelect "Paper"
   type "x" with commandKey
   TestAssertIs "what is selected can be cut with a key", _Map("Paper"), "........../.-----..../.-----..../.-----..../.-----..../.-----..../........../........../........../.........."
   type "v" with commandKey
   choose browse tool
   TestAssertIs "   and pasted", _Map("Paper"), kDrawn
   choose select tool
   drag from 10,10 to 60,60
   type "c" with commandKey
   drag from 130,10 to 200,80
   type "v" with commandKey
   choose browse tool
   TestAssertIs "   and copied to another image", _Map("Other"), "........../........../........../...FF...../........../........../........../........../........../.........."
end TestImageEditingCopyAndPasteWithKeys

----------------------------------------------------------------
-- The whole image

on TestImageEditingWholeImage
   _Prepare
   _Draw "Paper"
   flip image "Paper" horizontal
   TestAssertIs "an image can be flipped", _Map("Paper"), "........../........../......FF../........../........../........../........../........../........../.........."
   TestAssertIs "   and nothing is selected then", the selectedImage, empty
   TestAssertIs "   and the tool is the one that it was", the tool, "browse tool"
   flip image "Paper" vertical
   TestAssertIs "   and flipped upside down", _Map("Paper"), "........../........../........../........../........../........../........../......FF../........../.........."

   _Draw "Paper"
   rotate image "Paper" by 90
   TestAssertIs "an image can be rotated", _Map("Paper"), "........../........../........../........../........../........../..F......./..F......./........../.........."
   TestAssertIs "   and has its size when it is a square", the rect of image "Paper", "0,0,100,100"

   _Draw "Paper"
   crop image "Paper" to 10, 10, 60, 40
   TestAssertIs "an image can be cropped", _Map("Paper"), "...../.FF../....."
   TestAssertIs "   and has that rect", the rect of image "Paper", "10,10,60,40"
end TestImageEditingWholeImage

----------------------------------------------------------------
-- Undo

on TestImageEditingUndo
   _Prepare
   choose rectangle tool
   drag from 20,20 to 40,30
   undo
   TestAssertIs "a stroke can be undone", _Map("Paper"), kWhite
   undo
   TestAssertIs "   and the undo too", _Map("Paper"), kDrawn
   drag from 60,60 to 90,90
   undo
   TestAssertIs "only the last stroke is undone", _Map("Paper"), kDrawn
   choose browse tool
   undo
   TestAssertIs "   and none once another tool is chosen", _Map("Paper"), kDrawn

   flip image "Paper" vertical
   undo
   TestAssertIs "an image that was flipped can be flipped back", _Map("Paper"), kDrawn
end TestImageEditingUndo

-- (what was moved stays selected, so it is in both places at the end)
on TestImageEditingUndoAMove
   _Prepare
   _DrawAndSelect "Paper"
   drag from 30,30 to 60,60
   undo
   TestAssertIs "what was moved is back where it was", _Map("Paper"), kDrawn
   choose browse tool
   TestAssertIs "   and where it was moved to when another tool is chosen", _Map("Paper"), "........../........../..FF....../........../........../.....FF.../........../........../........../.........."
end TestImageEditingUndoAMove
