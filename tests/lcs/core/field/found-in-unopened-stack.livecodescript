script "CoreFieldFoundInUnopenedStack"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: "the foundLine" after a find in a field that was never
-- opened crashed the engine. Such a field keeps its text only in its card
-- data; OXTField::returnline walked the paragraphs of an open field, which
-- it does not have. A script can make one: here, a field created on this
-- test's own stack, a script-only stack that the runner loads and never
-- opens (its card has id 0). The legacy test
-- engine/exec-tests/interface/EvalFoundLine found it. A field that is open
-- gives the same answers as before (tests/lcs/core/interface/interface,
-- TestFoundLine).

local sField

on TestSetup
   set the defaultStack to the short name of me
   create field
   put the long id of it into sField
end TestSetup

on TestTeardown
   if there is a sField then delete sField
end TestTeardown

on TestFoundLineInAFieldThatIsNotOpen
   set the text of sField to "abcd" & return & "efgh"
   find "efgh" in sField
   TestAssert "the foundLine names the second line", \
         word 1 to 2 of the foundLine is "line 2" and word -2 of the foundLine is "field"
   TestAssert "the foundText", the foundText is "efgh"
   find characters "x" in sField
   TestAssert "nothing found: the foundLine is empty", the foundLine is empty
end TestFoundLineInAFieldThatIsNotOpen

on TestFoundLineOfTheFirstAndLastLines
   set the text of sField to "abcd" & return & "efgh" & return & "ijkl"
   find "abcd" in sField
   TestAssert "the first line", word 1 to 2 of the foundLine is "line 1"
   find "ijkl" in sField
   TestAssert "the last line", word 1 to 2 of the foundLine is "line 3"
end TestFoundLineOfTheFirstAndLastLines
