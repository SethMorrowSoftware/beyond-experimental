script "CoreFieldItalicDrawn"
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
Text in italic is drawn otherwise than the same text upright, in the
field's own font. The web engine's default font, Droid Sans, has no italic
face, and up to OXT-Beyond 0.2.9 the web engine drew every italic of it
upright: in a web standalone and in the web IDE, italic and plain text
looked the same (jacque on the forum, 2026-12-15, Markdown Notes in the
web IDE). It now draws the upright face slanted (engine/src/em-font.cpp,
libgraphics/src/harfbuzztext.cpp), as the desktop's font systems do. The
tests compare snapshots of the field: the same text, plain and then italic.
*/

private command _MakeField
   open this stack
   create field "Test"
   set the rect of field "Test" to 10, 10, 310, 70
   set the textSize of field "Test" to 24
   put "Slanted words" into field "Test"
end _MakeField

private function _Snapshot
   local tData
   export snapshot from field "Test" to tData as PNG
   return tData
end _Snapshot

on TestItalicIsDrawnOtherwiseThanPlain
   local tPlain, tItalic
   _MakeField
   put _Snapshot() into tPlain
   set the textStyle of char 1 to -1 of field "Test" to "italic"
   put _Snapshot() into tItalic
   TestAssert "a snapshot of the field was made", tPlain is not empty
   TestDiagnostic "effective textFont:" && the effective textFont of field "Test"
   TestAssert "italic text is drawn otherwise than plain text", tItalic is not tPlain
end TestItalicIsDrawnOtherwiseThanPlain

on TestBoldItalicIsDrawnOtherwiseThanBold
   local tBold, tBoldItalic
   _MakeField
   set the textStyle of char 1 to -1 of field "Test" to "bold"
   put _Snapshot() into tBold
   set the textStyle of char 1 to -1 of field "Test" to "bold,italic"
   put _Snapshot() into tBoldItalic
   TestAssert "bold italic text is drawn otherwise than bold text", tBoldItalic is not tBold
end TestBoldItalicIsDrawnOtherwiseThanBold

on TestItalicOfPartOfTheText
   local tPlain, tItalic
   _MakeField
   put _Snapshot() into tPlain
   set the textStyle of word 2 of field "Test" to "italic"
   put _Snapshot() into tItalic
   TestAssert "one italic word is drawn otherwise than plain", tItalic is not tPlain
   TestAssert "the italic word is italic", the textStyle of word 2 of field "Test" is "italic"
   TestAssert "the plain word is not italic", "italic" is not among the items of the effective textStyle of word 1 of field "Test"
end TestItalicOfPartOfTheText
