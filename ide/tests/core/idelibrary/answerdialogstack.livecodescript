script "IDECoreAnswerDialogStack"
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


-- OXT-Beyond: the stack an IDE file dialog belongs to on Linux
-- (revIDEAnswerDialogStack, used by revIDEAnswerFile). The engine makes
-- the dialog transient for the defaultStack's window, and GNOME's Mutter
-- moves that window with the dialog, so File > Open Stack... chosen from
-- the menu bar dragged the menu bar (forum, bwmilby,
-- beyond-experimental #144). The dialog belongs to the user's frontmost
-- visible stack when the defaultStack is the IDE's, and to the
-- defaultStack as before everywhere else.

local sShown, sHidden

on TestSetup
   create stack "IDECoreAnswerDialogShown"
   put the short name of it into sShown
   create invisible stack "IDECoreAnswerDialogHidden"
   put the short name of it into sHidden
end TestSetup

on TestTeardown
   if there is a stack sShown then delete stack sShown
   if there is a stack sHidden then delete stack sHidden
end TestTeardown

on TestFromTheMenuBarTheUsersStack
   TestAssert "the frontmost user stack", \
         revIDEAnswerDialogStack("Linux", "revMenubar", \
         "revMenubar" & return & sShown & return & "revTools") is sShown
end TestFromTheMenuBarTheUsersStack

on TestIDEAndHiddenStacksAreSkipped
   TestAssert "past the IDE's stacks and a hidden one", \
         revIDEAnswerDialogStack("Linux", "revMenubar", \
         "revTools" & return & sHidden & return & "Message Box" & return & sShown) is sShown
end TestIDEAndHiddenStacksAreSkipped

on TestNoUserStackKeepsTheDefault
   TestAssert "no user stack on the screen", \
         revIDEAnswerDialogStack("Linux", "revMenubar", \
         "revMenubar" & return & sHidden & return & "revTools") is empty
   TestAssert "no stacks", revIDEAnswerDialogStack("Linux", "revMenubar", empty) is empty
end TestNoUserStackKeepsTheDefault

on TestAUserDefaultStackIsKept
   TestAssert "the defaultStack is the user's", \
         revIDEAnswerDialogStack("Linux", sShown, "revMenubar" & return & sShown) is empty
end TestAUserDefaultStackIsKept

on TestOtherPlatformsAsBefore
   repeat for each item tPlatform in "Win32,MacOS,HTML5,android,iphone"
      TestAssert tPlatform, revIDEAnswerDialogStack(tPlatform, "revMenubar", \
            "revMenubar" & return & sShown) is empty
   end repeat
end TestOtherPlatformsAsBefore
