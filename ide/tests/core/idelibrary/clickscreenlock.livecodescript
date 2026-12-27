script "IDECoreClickScreenLock"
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


-- OXT-Beyond: on Linux the front script's mouseDown makes the palettes
-- modeless on Ubuntu, Xubuntu, Xfce and IceWM. It locked the screen for
-- that before it looked at the session, and unlocked it only on those: on
-- every other desktop a click left the screen locked. The engine takes
-- such a lock back when it is idle, but while a script waits with messages
-- it is not, and no window of the IDE was drawn again until the script
-- ended (the xTalk Assistant's did not show what it was asking the user).

local sStack, sSession, sSessionWM, sToolsStyle, sToolsMode

on TestSetup
   local tTools
   put revIDEPaletteToStackName("tools") into tTools
   put the style of stack tTools into sToolsStyle
   put the mode of stack tTools into sToolsMode
   put $DESKTOP_SESSION into sSession
   put $DESKTOP_SESSION_WM into sSessionWM
   create invisible stack "IDECoreClickScreenLockHere"
   put the short name of it into sStack
   create button "Here" in card 1 of stack sStack
end TestSetup

on TestTeardown
   put sSession into $DESKTOP_SESSION
   put sSessionWM into $DESKTOP_SESSION_WM
   repeat while the lockScreen
      unlock screen
   end repeat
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

private command ClickIn pSession, pSessionWM
   put pSession into $DESKTOP_SESSION
   put pSessionWM into $DESKTOP_SESSION_WM
   repeat while the lockScreen
      unlock screen
   end repeat
   send "mouseDown 1" to button "Here" of stack sStack
   TestAssert "a click on the desktop" && quote & pSession & quote && "leaves the screen unlocked", the lockScreen is false
end ClickIn

on TestAClickLeavesTheScreenUnlocked
   ClickIn "plasma", "kde"
   ClickIn "gnome", empty
   ClickIn "cinnamon", empty
   ClickIn empty, empty
end TestAClickLeavesTheScreenUnlocked

-- Where the palettes are made modeless the screen is locked for it, and
-- unlocked again, as before
on TestAClickWhereThePalettesAreModeless
   ClickIn "ubuntu", empty
   ClickIn "xfce", "xubuntu"
end TestAClickWhereThePalettesAreModeless

-- A lock that was there before the click is still there after it
on TestAClickKeepsALockItDidNotMake
   put "plasma" into $DESKTOP_SESSION
   put empty into $DESKTOP_SESSION_WM
   repeat while the lockScreen
      unlock screen
   end repeat
   lock screen
   send "mouseDown 1" to button "Here" of stack sStack
   TestAssert "still locked", the lockScreen
   unlock screen
   TestAssert "and one unlock takes it away", the lockScreen is false
end TestAClickKeepsALockItDidNotMake
