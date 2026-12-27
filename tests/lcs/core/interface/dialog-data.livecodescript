script "CoreInterfaceDialogData"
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
The dialogData, by which a stack that is a dialog gets what it is to show and says
what was chosen. (The answer and ask commands with a dialog of a script's own are in
hypercard-scripts and in dialogs/answer-ask-text-size.)
*/

on TestDialogDataKeepsAnyValue
   local tArray, tNumber
   put "b" into tArray["a"]
   put 1 into tArray["c"][1]
   set the dialogData to tArray
   put "changed" into tArray["a"]
   TestAssert "an array is one still", the dialogData is an array
   put the dialogData into tArray
   TestAssertIs "with what was in it", tArray["a"] & comma & tArray["c"][1], "b,1"
   put "changed" into tArray["a"]
   put the dialogData into tArray
   TestAssertIs "whatever comes of a copy", tArray["a"], "b"

   put 6 into tNumber
   add 1 to tNumber
   set the dialogData to tNumber
   TestAssert "a number is not made text", the dialogData is not strictly a string
   TestAssertIs "with its value", the dialogData + 1, 8

   set the dialogData to true
   TestAssert "true is a boolean still", the dialogData is strictly a boolean

   set the dialogData to numToByte(0) & numToByte(255)
   TestAssert "binary data is that still", the dialogData is strictly a binary string
   TestAssertIs "with its bytes", byteToNum(byte 2 of the dialogData), 255

   set the dialogData to "x" & numToCodepoint(0x1F600) & return
   TestAssertIs "text has all its characters", the dialogData, "x" & numToCodepoint(0x1F600) & return

   set the dialogData to empty
   TestAssert "empty is empty", the dialogData is empty
end TestDialogDataKeepsAnyValue
