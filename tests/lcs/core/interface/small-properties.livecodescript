script "CoreInterfaceSmallProperties"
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
Properties that few scripts read: lists of colours and patterns, themes, labels in two
bytes for each character, the hot spot and the metadata of an image, and how wide a
text is.
*/

on TestSetup
   create invisible stack "SmallProperties"
   set the defaultStack to "SmallProperties"
   set the rect of stack "SmallProperties" to 100,100,500,400
end TestSetup

on TestTeardown
   if there is a stack "SmallProperties" then delete stack "SmallProperties"
end TestTeardown

on TestColoursAndPatternsAsLists
   local tEffective
   set the defaultStack to "SmallProperties"
   create button "A"
   TestAssertIs "colors: none", the colors of button "A", return & return & return & return & \
         return & return & return
   TestAssertIs "patterns: none", the patterns of button "A", return & return & return & return & \
         return & return & return
   set the backgroundColor of stack "SmallProperties" to "red"
   put the effective colors of button "A" into tEffective
   TestAssertIs "the effective colors", the number of lines of tEffective, 8
   TestAssertIs "the second is the background", line 2 of tEffective, "red"
   set the backgroundColor of button "A" to "blue"
   TestAssertIs "its own second one", line 2 of the colors of button "A", "blue"
   TestAssertIs "the effective second one", line 2 of the effective colors of button "A", "blue"
   TestAssertIs "of the card", line 2 of the effective colors of card 1, "red"
   TestAssertIs "the effective patterns", the number of lines of (the effective patterns of button "A" & "x"), 8
end TestColoursAndPatternsAsLists

on TestEffectiveInvisible
   set the defaultStack to "SmallProperties"
   create group "G"
   create button "A" in group "G"
   TestAssertIs "seen", the effective invisible of button "A", false
   set the visible of button "A" to false
   TestAssertIs "hidden", the effective invisible of button "A", true
   TestAssertIs "hidden, asked the other way", the effective visible of button "A", false
   set the visible of button "A" to true
   set the visible of group "G" to false
   TestAssertIs "in a hidden group", the effective invisible of button "A", true
end TestEffectiveInvisible

on TestThemes
   set the defaultStack to "SmallProperties"
   create button "A"
   TestAssertIs "none of its own", the theme of button "A", empty
   TestAssert "the effective one", the effective theme of button "A" is among the items of "native,legacy"
   set the theme of button "A" to "legacy"
   TestAssertIs "set", the theme of button "A", "legacy"
   TestAssertIs "the effective one then", the effective theme of button "A", "legacy"
   set the theme of button "A" to empty
   set the theme of card 1 to "legacy"
   TestAssertIs "the card's", the effective theme of button "A", "legacy"
   TestAssertIs "themeControlType", the effective themeControlType of button "A", empty
end TestThemes

on TestUnicodeLabels
   local tGreek
   set the defaultStack to "SmallProperties"
   put numToCodepoint(0x3B1) & numToCodepoint(0x3B2) into tGreek
   create button "A"
   create graphic "B"
   repeat for each item tKind in "button,graphic"
      do "put the long id of the last" && tKind && "into tObject"
      TestAssertIs tKind & ": none", the unicodeLabel of tObject, empty
      TestAssertIs tKind & ": the effective one is the name", \
            textDecode(the effective unicodeLabel of tObject, "UTF-16"), the short name of tObject
      set the unicodeLabel of tObject to textEncode(tGreek, "UTF-16")
      TestAssertIs tKind & ": set", the label of tObject, tGreek
      TestAssertIs tKind & ": read", textDecode(the unicodeLabel of tObject, "UTF-16"), tGreek
      TestAssertIs tKind & ": effective", textDecode(the effective unicodeLabel of tObject, "UTF-16"), tGreek
   end repeat
end TestUnicodeLabels

on TestRelativePoints
   set the defaultStack to "SmallProperties"
   create graphic "Line"
   set the style of graphic "Line" to "polygon"
   set the points of graphic "Line" to "10,10" & return & "30,40"
   TestAssertIs "from its corner", the relativePoints of graphic "Line", "0,0" & return & "20,30"
   TestAssertIs "effective", the effective relativePoints of graphic "Line", "0,0" & return & "20,30"
end TestRelativePoints

on TestHotSpot
   local tPicture
   set the defaultStack to "SmallProperties"
   create image "I"
   TestAssertIs "of an image without a picture", the hotSpot of image "I", "1,1"
   export snapshot from rect 0,0,16,16 of card 1 to image "I" as png
   set the hotSpot of image "I" to "5,6"
   TestAssertIs "set", the hotSpot of image "I", "5,6"
   TestAssertIs "xHot", the xHot of image "I", 5
   TestAssertIs "yHot", the yHot of image "I", 6
   set the hotSpot of image "I" to "100,-5"
   TestAssertIs "it stays in the picture", the hotSpot of image "I", "16,1"
   set the xHot of image "I" to 7
   set the yHot of image "I" to 8
   TestAssertBroken "xHot and yHot set", the hotSpot of image "I" is "7,8", \
         "the engine sets each to what it was"
end TestHotSpot

on TestMetadata
   local tMetadata, tPicture, tError
   set the defaultStack to "SmallProperties"
   create image "I"
   TestAssertIs "of an image without a picture", the metadata of image "I", empty
   put 144 into tMetadata["density"]
   export snapshot from rect 0,0,16,16 of card 1 with metadata tMetadata to tPicture as png
   put tPicture into image "I"
   TestAssertIs "density", the metadata["density"] of image "I", 144
   TestAssertIs "what it does not have", the metadata["nothing"] of image "I", empty
   put the metadata of image "I" into tMetadata
   TestAssertIs "as a whole", tMetadata["density"], 144
   try
      set the metadata of image "I" to "x"
   catch tError
   end try
   TestAssert "it cannot be set", tError is not empty
end TestMetadata

on TestPixmapIds
   -- of no use since LiveCode 7, but they can be named
   set the defaultStack to "SmallProperties"
   create image "I"
   repeat for each item tProperty in "imagePixmapId,maskPixmapId"
      set the tProperty of image "I" to 4
      TestAssertIs tProperty, the tProperty of image "I", empty
   end repeat
end TestPixmapIds

on TestHowWideATextIs
   local tWidth, tSize, tBounds
   set the defaultStack to "SmallProperties"
   create field "F"
   put measureText("abcdef", field "F") into tWidth
   put measureText("abcdef", field "F", "size") into tSize
   put measureText("abcdef", field "F", "bounds") into tBounds
   TestAssert "a width", tWidth > 0
   TestAssertIs "asked for by name", measureText("abcdef", field "F", "width"), tWidth
   TestAssertIs "size: its width", item 1 of tSize, tWidth
   TestAssert "size: its height", item 2 of tSize > 0
   TestAssertIs "bounds: from 0 to its width", item 1 of tBounds & "," & item 3 of tBounds, "0," & tWidth
   TestAssertIs "bounds: around the baseline", item 4 of tBounds - item 2 of tBounds, item 2 of tSize
   TestAssertIs "no text", measureText(empty, field "F"), 0
   TestAssertBroken "a text given as UTF-16", \
         measureUnicodeText(textEncode("abcdef", "UTF-16"), field "F") is tWidth, \
         "its bytes are measured as if they were characters"
end TestHowWideATextIs

on TestFontWords
   TestAssertIs "fontLanguage", fontLanguage("Helvetica"), "ansi"
   TestAssert "fontSizes gives numbers or nothing", \
         fontSizes("Helvetica") is empty or line 1 of fontSizes("Helvetica") is a number
end TestFontWords
