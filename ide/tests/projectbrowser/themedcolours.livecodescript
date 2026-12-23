script "ProjectBrowserThemedColours"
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

-- OXT-Beyond: the colours of the lists whose text follows the appearance
-- (the Project Browser, the Message Box): revIDEColor's text_1, text_2,
-- text_3 and the two themed row colours. On Linux the systemAppearance is
-- always light, so under a dark GTK theme they were the light appearance's
-- in a dark IDE: the Project Browser's rows came out half themed, with a
-- brown selection and tan counts. There they now follow
-- revIDEAppearanceIsDark, which reads the theme's window colour. macOS,
-- Windows and the web answer as before, by the systemAppearance.

private function isDark
   if the platform contains "linux" then
      return revIDEAppearanceIsDark()
   end if
   return the systemAppearance is "dark"
end isDark

on TestThemedColoursFollowTheAppearance
   local tDark
   put isDark() into tDark
   TestDiagnostic "platform:" && the platform && "systemAppearance:" && the systemAppearance && "dark:" && tDark
   if tDark then
      TestAssert "dark: text_1 is white", revIDEColor("text_1") is "255,255,255"
      TestAssert "dark: text_2 is light grey", revIDEColor("text_2") is "201,201,201"
      TestAssert "dark: text_3 is white", revIDEColor("text_3") is "255,255,255"
      TestAssert "dark: the themed rows are dark", revIDEColor("dataView_themedRowColor") is "30,30,30"
      TestAssert "dark: the themed alternate rows are dark", \
            revIDEColor("dataView_themedRowAlternateColor") is "42,42,42"
   else
      TestAssert "light: text_1 is black", revIDEColor("text_1") is "0,0,0"
      TestAssert "light: text_2 is grey", revIDEColor("text_2") is "125,125,125"
      TestAssert "light: text_3 is black", revIDEColor("text_3") is "0,0,0"
      TestAssert "light: the themed rows are white", revIDEColor("dataView_themedRowColor") is "255,255,255"
      TestAssert "light: the themed alternate rows are light grey", \
            revIDEColor("dataView_themedRowAlternateColor") is "238,238,238"
   end if
end TestThemedColoursFollowTheAppearance

on TestPlainRowColoursAreTheSameInBothAppearances
   -- the lists whose text is dark in both appearances keep light rows
   TestAssert "the plain rows are white", revIDEColor("dataView_rowColor") is "255,255,255"
   TestAssert "the plain alternate rows are light grey", revIDEColor("dataView_rowAlternateColor") is "238,238,238"
end TestPlainRowColoursAreTheSameInBothAppearances
