script "TestInspectorPopupStack"
-- OXT-Beyond: tests of the stack the Property Inspector opens as an
-- editor's popup, the effects' (Drop shadow, Inner shadow, Outer glow,
-- Inner glow, Color overlay) and the gradients'
-- (ide/Toolset/palettes/inspector/behaviors/revinspectorpopupstackbehavior.livecodescript),
-- made as the editors make one (editorPopup in
-- revinspectoreditorbehavior.livecodescript): its rows laid out in a group
-- "inspector", the stack's maxHeight set to the rows' height as the
-- inspector's layout does (inspectorLayoutGroups), then opened.
--
-- The popup adds its OK button below the rows as it opens, so it was
-- taller than its own maxHeight, by the button and a margin. Linux's
-- engine of 0.2.8 held a stack that is not resizable to its limits too,
-- and fought the window manager over those points for as long as the
-- popup was open: a core of CPU busy (LittleNemo on the forum,
-- 2026-12-09, the Effects tab on Ubuntu 24.04 and 26.04). The engine's
-- side is checked by tools/ci/window_size_limits_check.py; here the
-- popup's own limits are: they hold its size once it is open.

constant kStack = "TestInspectorPopupStack Popup"
constant kBehavior = "revInspectorPopupStackBehavior"
-- the rows' height in the test
constant kRowsHeight = 200

-- Whether the behavior's stack was in memory before the test
local sFound

on TestSetup
   TestSkipIfNot "ide"
   put there is a stack kBehavior into sFound
   get the long id of stack (TestGetIDERepositoryPath() & \
         "/Toolset/palettes/inspector/behaviors/revinspectorpopupstackbehavior.livecodescript")
end TestSetup

on TestTeardown
   if there is a stack kStack then delete stack kStack
   if there is a stack kBehavior and sFound is not true then delete stack kBehavior
end TestTeardown

-- A popup stack with its rows laid out, as editorPopup and the
-- inspector's layout leave it before it opens (invisible, its height and
-- maxHeight the rows'), given the behavior: its long id
private function makePopup
   local tGraphic
   create invisible stack kStack
   set the defaultStack to kStack
   create group "inspector"
   create graphic "row" in group "inspector"
   set the rect of graphic "row" of stack kStack to 0, 0, 300, kRowsHeight
   set the height of stack kStack to the formattedHeight of group "inspector" of stack kStack
   set the maxHeight of stack kStack to the height of stack kStack
   set the behavior of stack kStack to the long id of stack kBehavior
   return the long id of stack kStack
end makePopup

on TestPopupIsTallerThanItsRows
   local tPopup
   put makePopup() into tPopup
   dispatch "preOpenStack" to tPopup
   TestAssert "the popup has its OK button", there is a button "OK" of tPopup
   TestAssert "the popup is taller than its rows, by the OK button", \
         the height of tPopup >= kRowsHeight + the height of button "OK" of tPopup
end TestPopupIsTallerThanItsRows

on TestPopupHeightWithinItsLimits
   local tPopup
   put makePopup() into tPopup
   dispatch "preOpenStack" to tPopup
   TestDiagnostic "height" && the height of tPopup && "minHeight" && the minHeight of tPopup && \
         "maxHeight" && the maxHeight of tPopup
   TestAssert "the popup is not resizable", not the resizable of tPopup
   TestAssert "the popup's height is not above its maxHeight", \
         the height of tPopup <= the maxHeight of tPopup
   TestAssert "the popup's height is not below its minHeight", \
         the height of tPopup >= the minHeight of tPopup
   TestAssert "the popup's width is within its limits", \
         the width of tPopup >= the minWidth of tPopup and the width of tPopup <= the maxWidth of tPopup
end TestPopupHeightWithinItsLimits

-- A maxHeight already above the popup's height is left as it was
on TestPopupLargerMaxHeightKept
   local tPopup
   put makePopup() into tPopup
   set the maxHeight of tPopup to 2000
   dispatch "preOpenStack" to tPopup
   TestAssertEqual "the maxHeight", 2000, the maxHeight of tPopup
end TestPopupLargerMaxHeightKept

private command TestAssertEqual pDescription, pExpected, pActual
   TestDiagnostic pDescription & ": expected" && pExpected & ", got" && pActual
   TestAssert pDescription, pExpected is pActual
end TestAssertEqual
