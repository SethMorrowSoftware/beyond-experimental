script "IDECoreModelessPalettes"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


-- OXT-Beyond: where the IDE makes its palettes modeless windows (Ubuntu,
-- Xubuntu, Xfce, IceWM: revIDEModelessPaletteSession), the front script's
-- mouseDown made the Tools palette modeless at the IDE's first click, and
-- setting the style of a stack on the screen makes its window again: the
-- Tools palette went and came back the first time a menu was opened, the
-- IDE's or a plugin's (forum, bwmilby, 0.2.9 and experimental.6). The IDE
-- now shows it modeless at the start (revIDEShowToolsAfterStartup), its
-- style set while it is hidden, so the first click leaves it alone. It
-- ends as it did: modeless there, a palette everywhere else.

local sStack, sSession, sSessionWM, sToolsStyle, sToolsMode

on TestSetup
   local tTools
   put revIDEPaletteToStackName("tools") into tTools
   put the style of stack tTools into sToolsStyle
   put the mode of stack tTools into sToolsMode
   put $DESKTOP_SESSION into sSession
   put $DESKTOP_SESSION_WM into sSessionWM
   create invisible stack "IDECoreModelessPalettesTools"
   put the short name of it into sStack
   palette stack sStack
   hide stack sStack
end TestSetup

on TestTeardown
   put sSession into $DESKTOP_SESSION
   put sSessionWM into $DESKTOP_SESSION_WM
   if there is a stack sStack then delete stack sStack
   -- the IDE's Tools palette as it was
   local tTools
   put revIDEPaletteToStackName("tools") into tTools
   if the style of stack tTools is not sToolsStyle then
      set the style of stack tTools to sToolsStyle
   end if
   if sToolsMode is 4 and the mode of stack tTools is not 4 then
      palette stack tTools
   else if sToolsMode is 3 and the mode of stack tTools is not 3 then
      modeless stack tTools
   end if
end TestTeardown

on TestTheSessions
   TestAssert "Ubuntu", revIDEModelessPaletteSession("Linux", empty, "ubuntu")
   TestAssert "Xubuntu's window manager", revIDEModelessPaletteSession("Linux", "xubuntu", "gnome")
   TestAssert "Xfce", revIDEModelessPaletteSession("Linux", empty, "xfce")
   TestAssert "IceWM", revIDEModelessPaletteSession("Linux", "icewm", empty)
   TestAssert "not GNOME", not revIDEModelessPaletteSession("Linux", empty, "gnome")
   TestAssert "not KDE", not revIDEModelessPaletteSession("Linux", "kde", "plasma")
   TestAssert "not without a session", not revIDEModelessPaletteSession("Linux", empty, empty)
   TestAssert "not a session that only begins the same", \
         not revIDEModelessPaletteSession("Linux", empty, "ubuntu-wayland,x")
   TestAssert "not on Windows", not revIDEModelessPaletteSession("Win32", empty, "ubuntu")
   TestAssert "not on macOS", not revIDEModelessPaletteSession("MacOS", "xfce", "ubuntu")
end TestTheSessions

-- Where the palettes are modeless, the Tools palette is shown modeless with
-- the modeless style, so the front script's first click (which sets the
-- style of one that is not modeless) has nothing to change
on TestShownModelessOnUbuntu
   if the platform is not "Linux" then
      TestSkip "Ubuntu's session", "the IDE makes palettes modeless on Linux only"
      exit TestShownModelessOnUbuntu
   end if
   put "ubuntu" into $DESKTOP_SESSION
   put empty into $DESKTOP_SESSION_WM
   revIDEShowToolsAfterStartup sStack
   TestAssert "a modeless window, as the first click made it before", the mode of stack sStack is 3
   TestAssert "with the modeless style, so the first click leaves its window alone", \
         the style of stack sStack is "modeless"
end TestShownModelessOnUbuntu

-- Everywhere else it is shown as a palette, as before
on TestShownAsAPaletteElsewhere
   put "plasma" into $DESKTOP_SESSION
   put "kde" into $DESKTOP_SESSION_WM
   revIDEShowToolsAfterStartup sStack
   TestAssert "a palette, as before", the mode of stack sStack is 4
   TestAssert "its style is left alone", the style of stack sStack is not "modeless"
end TestShownAsAPaletteElsewhere

-- No such stack: nothing happens
on TestNoStack
   revIDEShowToolsAfterStartup "IDECoreModelessPalettesNoSuchStack"
   TestAssert "no error and no stack", there is not a stack "IDECoreModelessPalettesNoSuchStack"
end TestNoStack

-- The end of the start opens the Tools palette again
-- (revInternal__InitialiseTools, after the splash): there too it is
-- modeless with the modeless style where the palettes are modeless, or it
-- was a palette again until the first click made its window again
on TestTheStartsLastStepKeepsItModeless
   if the platform is not "Linux" then
      TestSkip "Ubuntu's session", "the IDE makes palettes modeless on Linux only"
      exit TestTheStartsLastStepKeepsItModeless
   end if
   local tTools
   put revIDEPaletteToStackName("tools") into tTools
   put "ubuntu" into $DESKTOP_SESSION
   put empty into $DESKTOP_SESSION_WM
   dispatch "revInternal__InitialiseTools" to stack "home"
   TestAssert "a modeless window", the mode of stack tTools is 3
   TestAssert "with the modeless style", the style of stack tTools is "modeless"
end TestTheStartsLastStepKeepsItModeless

-- Elsewhere the start's last step opens it as a palette, as before
on TestTheStartsLastStepElsewhere
   local tTools
   put revIDEPaletteToStackName("tools") into tTools
   put "plasma" into $DESKTOP_SESSION
   put "kde" into $DESKTOP_SESSION_WM
   dispatch "revInternal__InitialiseTools" to stack "home"
   TestAssert "a palette, as before", the mode of stack tTools is 4
end TestTheStartsLastStepElsewhere
