script "CoreEngineClipboards"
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
Which clipboard each property, function and command is about: what was cut or copied, what
is dragged, or (X11) what is selected. What comes in which form is in clipboard.livecodescript.
*/

constant kStack = "ClipboardsTest"

-- (The same tests as those of clipboard.livecodescript can not run)
on TestSetup
   TestSkipIf "environment", "server"
   if the platform is "Linux" then TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
   create invisible stack kStack
end TestSetup

on TestTeardown
   set the dragData to empty
   if there is a stack kStack then delete stack kStack
end TestTeardown

-- The text on each, by each of its three names. (To ask for text where there is none is an
-- error)
private command __Texts pWhen, pCopied, pDragged
   if pCopied is not empty then
      TestAssertIs pWhen & ": the clipboardData", the clipboardData["text"], pCopied
      TestAssertIs pWhen & ": the fullClipboardData", the fullClipboardData["text"], pCopied
   end if
   TestAssertIs pWhen & ": the clipboard is empty", the clipboard is "empty", pCopied is empty
   TestAssertIs pWhen & ": the keys of the clipboardData", the keys of the clipboardData is empty, pCopied is empty
   TestAssertIs pWhen & ": the keys of the rawClipboardData", the keys of the rawClipboardData is empty, pCopied is empty
   TestAssertIs pWhen & ": text in the clipboardData", "text" is among the keys of the clipboardData, pCopied is not empty
   TestAssertIs pWhen & ": text in the fullClipboardData", "text" is among the keys of the fullClipboardData, pCopied is not empty

   if pDragged is not empty then
      TestAssertIs pWhen & ": the dragData", the dragData["text"], pDragged
      TestAssertIs pWhen & ": the fullDragData", the fullDragData["text"], pDragged
   end if
   TestAssertIs pWhen & ": the keys of the dragData", the keys of the dragData is empty, pDragged is empty
   TestAssertIs pWhen & ": the keys of the rawDragData", the keys of the rawDragData is empty, pDragged is empty
   TestAssertIs pWhen & ": text in the dragData", "text" is among the keys of the dragData, pDragged is not empty
   TestAssertIs pWhen & ": text in the fullDragData", "text" is among the keys of the fullDragData, pDragged is not empty
end __Texts

on TestWhatIsCopiedAndWhatIsDragged
   lock the clipboard
   set the clipboardData to empty
   set the dragData to empty
   __Texts "empty", "", ""
   set the clipboardData["text"] to "copied"
   __Texts "the clipboardData is set", "copied", ""
   set the dragData["text"] to "dragged"
   __Texts "the dragData is set", "copied", "dragged"
   set the clipboardData to empty
   __Texts "the clipboardData is empty", "", "dragged"
   set the fullClipboardData["text"] to "copied too"
   __Texts "the fullClipboardData is set", "copied too", "dragged"
   set the dragData to empty
   __Texts "the dragData is empty", "copied too", ""
   set the fullDragData["text"] to "dragged too"
   __Texts "the fullDragData is set", "copied too", "dragged too"
   set the fullClipboardData to empty
   __Texts "the fullClipboardData is empty", "", "dragged too"
   set the fullDragData to empty
   __Texts "the fullDragData is empty", "", ""
   unlock the clipboard
end TestWhatIsCopiedAndWhatIsDragged

on TestTheRawData
   local tCopied, tDragged
   lock the clipboard
   set the clipboardData to empty
   set the dragData to empty
   set the rawClipboardData["org.openxtalk.test"] to "raw copied"
   TestAssertIs "raw data that is copied", the rawClipboardData["org.openxtalk.test"], "raw copied"
   TestAssertIs "is not dragged", the keys of the rawDragData, ""
   set the rawDragData["org.openxtalk.test"] to "raw dragged"
   TestAssertIs "raw data that is dragged", the rawDragData["org.openxtalk.test"], "raw dragged"
   TestAssertIs "leaves what is copied", the rawClipboardData["org.openxtalk.test"], "raw copied"
   TestAssert "its key", "org.openxtalk.test" is among the keys of the rawClipboardData
   TestAssert "and that of the other", "org.openxtalk.test" is among the keys of the rawDragData
   set the clipboardData to empty
   set the dragData to empty
   TestAssertIs "both are empty again", the keys of the rawClipboardData & the keys of the rawDragData, ""
   unlock the clipboard
end TestTheRawData

on TestCopyCutAndPaste
   set the defaultStack to kStack
   create button "one"
   set the label of button "one" to "copied"
   set the dragData["text"] to "dragged"
   copy button "one"
   TestAssertIs "copy an object", the clipboard, "objects"
   TestAssertIs "leaves the dragData", the dragData["text"], "dragged"
   paste
   TestAssertIs "paste", the number of buttons of card 1 of stack kStack, 2
   TestAssertIs "the same button", the label of button 2 of card 1 of stack kStack, "copied"
   delete button 2 of card 1 of stack kStack
   cut button "one"
   TestAssertIs "cut an object", the clipboard, "objects"
   TestAssertIs "it is gone", the number of buttons of card 1 of stack kStack, 0
   paste
   TestAssertIs "and comes back", the label of button 1 of card 1 of stack kStack, "copied"

   create field "text"
   put "this is copied" into field "text"
   copy char 9 to 14 of field "text"
   TestAssertIs "copy a text", the clipboard, "text"
   TestAssertIs "that text", the clipboardData["text"], "copied"
   cut char 1 to 4 of field "text"
   TestAssertIs "cut a text", the clipboardData["text"], "this"
   TestAssertIs "it is gone from the field", field "text", " is copied"
   select after field "text"
   paste
   TestAssertIs "paste a text", field "text", " is copiedthis"

   create image "picture"
   set the text of image "picture" to url ("binfile:" & TestGetInputFile("tiny.png"))
   copy image "picture"
   TestAssertIs "copy an image: an object", the clipboard, "objects"
   TestAssertIs "the dragData is as it was", the dragData["text"], "dragged"
   set the clipboardData to empty
end TestCopyCutAndPaste

-- An object that an engine of long ago copied. Copied objects are there in up to three
-- formats, one after the other: that of 2.7, whose text is that of the system it was copied
-- on, as its first byte says, then those of 5.5 and 7.0
on TestAnObjectOfTheOtherSystem
   local tText, tOther, tData, tByte, tSystem
   put numToNativeChar(233) & numToNativeChar(252) into tText
   if the platform is "MacOS" then
      put isoToMac(tText) into tOther
   else
      put macToISO(tText) into tOther
   end if
   set the defaultStack to kStack
   create button "one"
   set the label of button "one" to "label" && tText
   copy button "one"
   put the clipboardData["objects"] into tData
   delete button "one"
   TestAssertIs "the first format", byte 1 to 8 of tData, "REVO2700"

   -- The first of the three, and a part of the second that can't be read
   delete byte (the number of bytes of tData * 45 div 100) to -1 of tData
   put binaryEncode("M", the number of bytes of tData - 12) into byte 9 to 12 of tData
   put byteToNum(byte 13 of tData) into tByte
   repeat for each item tSystem in "this,the other"
      if tSystem is "the other" then
         put numToByte(1 - tByte) into byte 13 of tData
      end if
      lock the clipboard
      set the clipboardData["objects"] to tData
      unlock the clipboard
      paste
      TestAssertIs tSystem && "system: paste", the number of buttons of card 1 of stack kStack, 1
      if tSystem is "this" then
         TestAssertIs "its text is as it was", the label of button 1 of card 1 of stack kStack, "label" && tText
      else
         TestAssertIs "its text is translated", the label of button 1 of card 1 of stack kStack, "label" && tOther
      end if
      delete button 1 of card 1 of stack kStack
   end repeat
   set the clipboardData to empty
end TestAnObjectOfTheOtherSystem

-- The one that was locked is read again and again as it was
on TestTheLockIsTheClipboards
   lock the clipboard
   lock the clipboard
   set the clipboardData["text"] to "locked"
   unlock the clipboard
   TestAssertIs "it is locked once more", the clipboardData["text"], "locked"
   unlock the clipboard
   unlock the clipboard
   TestAssertIs "once too often does nothing", the clipboardData["text"], "locked"
   set the clipboardData to empty
end TestTheLockIsTheClipboards

-- X11: the text that is selected is on a clipboard of its own, from which the middle button
-- of the mouse pastes
on TestWhatIsSelected
   if the platform is not "Linux" then
      TestSkip "what is selected", "only X11 has a clipboard for it"
      exit TestWhatIsSelected
   end if
   set the defaultStack to kStack
   set the rect of stack kStack to 100,100,500,400
   create field "from"
   set the rect of field "from" to 10,10,390,60
   put "one two three" into field "from"
   create field "to"
   set the rect of field "to" to 10,100,390,200
   show stack kStack
   wait 200 milliseconds with messages
   set the clipboardData["text"] to "copied"

   select char 5 to 7 of field "from"
   click button 2 at the loc of field "to"
   TestAssertIs "the middle button", field "to", "two"
   TestAssertIs "the clipboardData is as it was", the clipboardData["text"], "copied"

   select before field "from"
   select char 1 to 3 of field "from"
   put empty into field "to"
   click button 2 at the loc of field "to"
   TestAssertIs "another text", field "to", "one"
   set the clipboardData to empty
end TestWhatIsSelected
