script "CoreFieldEffectiveTextFontOfChunk"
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
The effective textFont of a chunk of a field is the font of the chunk's own
text where it has one, and the field's effective textFont where it has none
(LiveCode bug 22103: up to OXT-Beyond 0.2.9 it was always the field's).
*/

private command _MakeField
   open this stack
   create field "Test"
   set the textFont of field "Test" to "Courier"
   put "one two three" & return & "four five six" into field "Test"
end _MakeField

on TestEffectiveTextFontOfChunkOwnFont
   _MakeField
   set the textFont of word 2 of field "Test" to "Helvetica"
   TestAssert "a word with a font of its own gives that font", \
         the effective textFont of word 2 of field "Test" is "Helvetica"
   TestAssert "a char of that word gives that font", \
         the effective textFont of char 5 of field "Test" is "Helvetica"
   set the textFont of line 2 of field "Test" to "Times"
   TestAssert "a line with a font of its own gives that font", \
         the effective textFont of line 2 of field "Test" is "Times"
   TestAssert "a word of that line gives that font", \
         the effective textFont of word 1 of line 2 of field "Test" is "Times"
end TestEffectiveTextFontOfChunkOwnFont

on TestEffectiveTextFontOfChunkInherited
   _MakeField
   set the textFont of word 2 of field "Test" to "Helvetica"
   TestAssert "a word with no font of its own gives the field's", \
         the effective textFont of word 1 of field "Test" is "Courier"
   TestAssert "a line with no font of its own gives the field's", \
         the effective textFont of line 2 of field "Test" is "Courier"
   set the textFont of field "Test" to empty
   set the textFont of this card to "Times"
   TestAssert "with no font on the field, the card's", \
         the effective textFont of word 3 of field "Test" is \
         the effective textFont of field "Test"
end TestEffectiveTextFontOfChunkInherited

on TestEffectiveTextFontOfChunkUnchanged
   -- What did not change: the plain textFont of a chunk, and mixed
   _MakeField
   set the textFont of word 2 of field "Test" to "Helvetica"
   TestAssert "the textFont of a word with a font gives it", \
         the textFont of word 2 of field "Test" is "Helvetica"
   TestAssert "the textFont of a word with none is empty", \
         the textFont of word 1 of field "Test" is empty
   TestAssert "the effective textFont of two fonts is mixed", \
         the effective textFont of line 1 of field "Test" is "mixed"
   TestAssert "the textFont of two fonts is mixed", \
         the textFont of line 1 of field "Test" is "mixed"
   TestAssert "the effective textFont of the field is the field's", \
         the effective textFont of field "Test" is "Courier"
end TestEffectiveTextFontOfChunkUnchanged
