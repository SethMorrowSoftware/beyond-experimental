script "CoreEngineExtensionsCanvasModule"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2017 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestSetup
   TestSkipIfNot "lcb"
   
   TestLoadAuxiliaryExtension "_canvas", TestGetInputFilesFolder()
   TestLoadAuxiliaryExtension "_widget_canvas"
end TestSetup

on TestCanvasGetPixelHeight
	TestAssert "canvas pixel height returned correctly", \
		CanvasTestPixelHeight()
end TestCanvasGetPixelHeight

on TestCanvasImageFromResourceFile
	TestAssert "canvas image from resource file not empty", \
		CanvasTestImageFromResourceFile()
end TestCanvasImageFromResourceFile

on TestCanvasImageFromFile
	local tDefaultStack
	put the defaultStack into tDefaultStack

	set the defaultStack to the short name of me
	
	local tWidget
	create widget as "com.livecode.lcs_tests.core.engine_lcb.widget_canvas"
	put it into tWidget

	TestAssert \
			"image from file in library path relative to current card of the defaultStack", \
			TestCanvas_ImageFromFile("_test_image.png")

	-- test implicit widget with the default stack elsewhere
	local tPath
	set the defaultStack to "TestRunner"
	-- will throw if not found
	set the imagePath of tWidget to "_test_image.png"
	put the imagePath of tWidget into tPath
	TestAssert \
			"image from file in widget path relative to widget", \
			tPath is "_test_image.png"

	set the defaultStack to tDefaultStack
end TestCanvasImageFromFile

on TestCanvasFillRule
	TestAssert "documented fill rule non-zero is accepted", \
		CanvasTestFillRule("non-zero") is "non-zero"
	TestAssert "older spelling non zero is still accepted", \
		CanvasTestFillRule("non zero") is "non-zero"
	TestAssert "fill rule even odd is accepted", \
		CanvasTestFillRule("even odd") is "even odd"
end TestCanvasFillRule

on TestCanvasStrokeStyles
	TestAssert "join style round is accepted", \
		CanvasTestJoinStyle("round") is "round"
	TestAssert "cap style square is accepted", \
		CanvasTestCapStyle("square") is "square"
end TestCanvasStrokeStyles

-- Letters that are joined, as in Arabic, are measured with the forms that they are drawn
-- with. They had those that they would have the other way round
-- (tests/lcs/core/field/joined-letters.livecodescript says more of that, and of the font:
-- each letter is a box with 40 thousandths of the size free on both sides)
on TestCanvasWidthsOfJoinedLetters
	local tFont, tCase, tText, tWidths
	TestSkipIfNot "platform", "Linux,HTML5"
	-- (with -ui the engine has no fonts)
	if the platform is "Linux" then TestSkipIfNot "ui"
	put TestGetEngineRepositoryPath() & "/tools/ci/tests/thirdparty/fonts/oxt-tiny-joined.ttf.fixture" into tFont
	start using font file tFont
	if the result is not empty then throw "the font file" && tFont & ":" && the result

	-- the text, its width, and the left and the right of its boxes, at a size of 100
	repeat for each line tCase in "0061 0061,84,4,80" & return & \
			"0628 0627,56,4,52" & return & "0627 0628,94,4,90" & return & \
			"0628 0627 0020 0628 0627,144,4,132" & return & "0061 0061 0020 0628 0627,172,4,160" & return & \
			"002E 0628 0627,72,4,68" & return & "0061 0020 0061 0628 0627,172,4,160"
		put empty into tText
		repeat for each word tNumber in item 1 of tCase
			put numToCodepoint(baseConvert(tNumber, 16, 10)) after tText
		end repeat
		put CanvasTestTextWidths(tText, "Oxt Tiny Joined", 100) into tWidths
		put round(tWidths[1]) & comma & round(tWidths[2]) & comma & round(tWidths[3]) into tWidths
		TestAssertIs "letters" && item 1 of tCase, tWidths, item 2 to 4 of tCase
	end repeat
	stop using font file tFont
end TestCanvasWidthsOfJoinedLetters
