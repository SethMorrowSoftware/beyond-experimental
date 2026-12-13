script "CoreChunksBytePut"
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

-- Putting into, or deleting, a byte of a line, item or word of a variable
-- ("put "X" into byte 1 of word 2 of tText"). The engine marked the
-- variable as data and then looked for the word in the data as if it were
-- a string: 32-bit engines crashed (signal 11), and "last word" or
-- "word -1" counted bytes instead of words, so the byte went on the end.
-- The results that were right before (a word, item or line by number) are
-- checked here unchanged, on text and on binary data.

on TestPutIntoByteOfAWord
	local tText
	put "alpha beta gamma" into tText
	put "X" into byte 1 of word 2 of tText
	TestAssert "byte 1 of word 2", tText is "alpha Xeta gamma"

	put "alpha beta gamma" into tText
	put "XY" into byte 2 to 3 of word 2 of tText
	TestAssert "byte 2 to 3 of word 2", tText is "alpha bXYa gamma"

	put "alpha beta gamma" into tText
	put "X" after byte 1 of word 2 of tText
	TestAssert "after byte 1 of word 2", tText is "alpha bXeta gamma"

	put "alpha beta gamma" into tText
	put "X" before byte 1 of word 1 of tText
	TestAssert "before byte 1 of word 1", tText is "Xalpha beta gamma"
end TestPutIntoByteOfAWord

on TestPutIntoByteOfAnItemOrLine
	local tText
	put "a1,b2,c3" into tText
	put "X" into byte 2 of item 2 of tText
	TestAssert "byte 2 of item 2", tText is "a1,bX,c3"

	put "one" & return & "two" & return & "three" into tText
	put "X" into byte 1 of line 2 of tText
	TestAssert "byte 1 of line 2", tText is ("one" & return & "Xwo" & return & "three")

	put "a,b" & return & "cd,ef" into tText
	put "X" into byte 2 of item 2 of line 2 of tText
	TestAssert "byte 2 of item 2 of line 2", tText is ("a,b" & return & "cd,eX")
end TestPutIntoByteOfAnItemOrLine

on TestPutIntoByteOfAnOrdinalWord
	local tText
	put "alpha beta gamma" into tText
	put "X" into byte 1 of the last word of tText
	TestAssert "byte 1 of the last word", tText is "alpha beta Xamma"

	put "alpha beta gamma" into tText
	put "X" into byte 1 of word -1 of tText
	TestAssert "byte 1 of word -1", tText is "alpha beta Xamma"

	put "alpha beta gamma" into tText
	put "X" into byte 1 of the middle word of tText
	TestAssert "byte 1 of the middle word", tText is "alpha Xeta gamma"

	put "a,b,c" into tText
	put "X" into byte 1 of the last item of tText
	TestAssert "byte 1 of the last item", tText is "a,b,X"
end TestPutIntoByteOfAnOrdinalWord

on TestDeleteByteOfAWord
	local tText
	put "alpha beta gamma" into tText
	delete byte 1 of word 2 of tText
	TestAssert "delete byte 1 of word 2", tText is "alpha eta gamma"

	put "alpha beta gamma" into tText
	delete byte 1 of the last word of tText
	TestAssert "delete byte 1 of the last word", tText is "alpha beta amma"
end TestDeleteByteOfAWord

on TestPutIntoByteOfALineOfData
	local tData
	put numToByte(0) & numToByte(200) & numToByte(10) & numToByte(1) & numToByte(255) into tData
	put numToByte(7) into byte 2 of line 2 of tData
	TestAssert "binary data keeps its length", the number of bytes of tData is 5
	TestAssert "byte 2 of line 2 of binary data", byteToNum(byte 5 of tData) is 7
	TestAssert "line 1 of binary data unchanged", byteToNum(byte 2 of tData) is 200
	TestAssert "the rest unchanged", byteToNum(byte 1 of tData) is 0 and byteToNum(byte 3 of tData) is 10 and byteToNum(byte 4 of tData) is 1
end TestPutIntoByteOfALineOfData

on TestPutIntoByteOfTheWholeVariable
	local tText
	put "abc" into tText
	put "X" into byte 2 of tText
	TestAssert "byte 2 of the variable", tText is "aXc"
end TestPutIntoByteOfTheWholeVariable
