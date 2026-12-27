script "CoreStartupSplashAppearance"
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

-- OXT-Beyond: the splash is dark on a dark desktop. On Linux, where the
-- systemAppearance is always "light", it was the light one under a dark GTK
-- theme, before an IDE that is dark there. Its behavior reads the theme's
-- window colour itself: the IDE's library, whose revIDEAppearanceIsDark
-- does the same, is not loaded yet when the splash opens.
--
-- The engine has no GTK theme when it runs the tests, so on Linux the
-- window colour is that of a stack of the test's, which the splash is made
-- a substack of: once light, once dark.

constant kStack = "revSplash"
constant kBehavior = "revSplashStackBehavior"
constant kTheme = "OXT Splash Theme"

on TestTeardown
   if there is a stack kStack then
      close stack kStack
      if there is a stack kStack then delete stack kStack
   end if
   if there is a stack kBehavior then delete stack kBehavior
   if there is a stack kTheme then delete stack kTheme
end TestTeardown

-- Opens the splash as the home stack does (revInternal__SetupSplash), on
-- Linux under a theme whose windows have the colour pWindow
private command openSplash pWindow
   local tFolder
   TestTeardown
   put revIDESpecialFolderPath("Toolset") & "/palettes/splash/" into tFolder
   get the name of stack (tFolder & "revsplashstackbehavior.livecodescript")
   if pWindow is not empty then
      create invisible stack kTheme
      set the backgroundColor of stack kTheme to pWindow
      get the name of stack (tFolder & "revSplash.livecode")
      set the mainStack of stack kStack to kTheme
      palette stack kStack
   else
      palette stack (tFolder & "revSplash.livecode")
   end if
end openSplash

private command checkSplash pDark, pWhere
   local tFile
   put the filename of image "Splash" of stack kStack into tFile
   set the itemDelimiter to slash
   put the last item of tFile into tFile
   set the itemDelimiter to comma
   if pDark then
      TestAssert pWhere & ": the dark picture", tFile is "splash.png"
      TestAssert pWhere & ": the card's words are white", \
            the foregroundColor of card 1 of stack kStack is "white"
      TestAssert pWhere & ": the version is light", \
            the foregroundColor of field "moreinfo" of stack kStack is "174,184,196"
      TestAssert pWhere & ": the status is light", \
            the foregroundColor of field "Status" of stack kStack is "255,216,194"
   else
      TestAssert pWhere & ": the light picture", tFile is "splash-light.png"
      TestAssert pWhere & ": the card's words are black", \
            the foregroundColor of card 1 of stack kStack is "black"
      TestAssert pWhere & ": the version is dark", \
            the foregroundColor of field "moreinfo" of stack kStack is "91,102,114"
      TestAssert pWhere & ": the status is dark", \
            the foregroundColor of field "Status" of stack kStack is "150,72,16"
   end if
   TestAssert pWhere & ": the splash is left without a colour of its own", \
         the backgroundColor of stack kStack is empty
end checkSplash

on TestSplashFollowsTheDesktop
   TestDiagnostic "platform:" && the platform && "systemAppearance:" && the systemAppearance && \
         "dark:" && revIDEAppearanceIsDark()
   openSplash
   checkSplash revIDEAppearanceIsDark(), "this desktop"
end TestSplashFollowsTheDesktop

on TestSplashFollowsTheLinuxTheme
   TestSkipIfNot "platform", "linux"
   openSplash "53,53,53"
   checkSplash true, "a dark theme"
   openSplash "246,245,244"
   checkSplash false, "a light theme"
end TestSplashFollowsTheLinuxTheme
