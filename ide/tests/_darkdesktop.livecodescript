script "TestDarkDesktop"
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

-- OXT-Beyond: a dark desktop for the tests of the IDE's windows. The engine
-- that runs them (-ui) has no theme, so for the IDE's library it is always
-- light. While this script is in the back it answers the IDE's windows in
-- the library's place: it is dark, and the library's commands that color
-- something for the appearance do so for the dark one.
--
--   put the long id of stack <this file> into sDark
--   insert the script of sDark into back
--   ...
--   remove the script of sDark from back
--
-- (What the library asks itself it still finds light: pass it pDark.)

function revIDEAppearanceIsDark
   return true
end revIDEAppearanceIsDark

command revIDEColorTreeView pTree, pLightBorder
   dispatch "revIDEColorTreeView" to stack "revIDELibrary" with pTree, pLightBorder, true
end revIDEColorTreeView

command revIDELightenPicture pObject
   dispatch "revIDELightenPicture" to stack "revIDELibrary" with pObject, true
end revIDELightenPicture

command revIDEIconsForAppearance pObject
   dispatch "revIDEIconsForAppearance" to stack "revIDELibrary" with pObject, true
end revIDEIconsForAppearance

function revIDEIconForAppearance pIcon
   dispatch function "revIDEIconForAppearance" to stack "revIDELibrary" with pIcon, true
   return the result
end revIDEIconForAppearance
