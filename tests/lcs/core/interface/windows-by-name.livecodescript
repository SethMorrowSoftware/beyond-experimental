script "CoreInterfaceWindowsByName"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
Stacks that are opened by their names in each kind of window, and the
commands that open none. The stack that is opened notes how it was opened and
closes itself at once, as no dialog waits for anybody here.
*/

on TestSetup
   TestSkipIfNot "desktop"
   create stack "WindowsParent"
   create stack "WindowsChild"
   set the destroyStack of stack "WindowsChild" to false
   set the script of stack "WindowsChild" to "on openCard" & return & \
         "set the cMode of me to the mode of me" & return & \
         "close me" & return & \
         "end openCard"
   close stack "WindowsChild"
   set the defaultStack to "WindowsParent"
end TestSetup

on TestTearDown
   repeat for each item tName in "WindowsChild,WindowsParent,WindowsOwner,WindowsSub"
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
end TestTearDown

-- A command that opens the child: the mode it opened in, and what the
-- result was
private function __ModeOf pCommand
   local tResult, tError
   set the cMode of stack "WindowsChild" to empty
   try
      do pCommand & return & "return the result"
      put the result into tResult
   catch tError
      return "error"
   end try
   return the cMode of stack "WindowsChild" & "/" & tResult
end __ModeOf

private function __Quoted pText
   replace "'" with quote in pText
   return pText
end __Quoted

on TestModesByName
   -- (On a Mac a sheet belongs to a window that shows. For a stack that has none, as with -ui,
   -- it is a modal dialog)
   local tSheet
   put "6/" into tSheet
   if the platform is "MacOS" and the environment ends with "command line" then put "5/" into tSheet
   TestAssertIs "topLevel", __ModeOf(__Quoted("topLevel 'WindowsChild'")), "1/"
   TestAssertIs "palette", __ModeOf(__Quoted("palette 'WindowsChild'")), "4/"
   TestAssertIs "modal", __ModeOf(__Quoted("modal 'WindowsChild'")), "5/"
   TestAssertIs "modeless", __ModeOf(__Quoted("modeless 'WindowsChild'")), "3/"
   TestAssertIs "sheet", __ModeOf(__Quoted("sheet 'WindowsChild'")), tSheet
   TestAssertIs "sheet in a stack", __ModeOf(__Quoted("sheet 'WindowsChild' in stack 'WindowsParent'")), tSheet
   TestAssertIs "drawer", __ModeOf(__Quoted("drawer 'WindowsChild'")), "13/"
   TestAssertIs "drawer at a side", __ModeOf(__Quoted("drawer 'WindowsChild' at left")), "13/"
   TestAssertIs "drawer at a side, aligned", __ModeOf(__Quoted("drawer 'WindowsChild' at 'right,top'")), "13/"
end TestModesByName

on TestNamesOfNoStack
   repeat for each item tKind in "topLevel,palette,modal,modeless,sheet,drawer"
      TestAssertIs tKind, __ModeOf(tKind && quote & "WindowsNobody" & quote), "/can't find stack"
   end repeat
   TestAssertIs "a sheet in a stack there is not", \
         __ModeOf(__Quoted("sheet 'WindowsChild' in stack 'WindowsNobody'")), "error"
end TestNamesOfNoStack

on TestStacksById
   -- (the number that finds a stack is its altId: the id of a stack counts
   -- the objects in it)
   create stack "WindowsOwner"
   create stack "WindowsSub" in stack "WindowsOwner"
   set the altId of stack "WindowsOwner" to 1234
   set the altId of stack "WindowsSub" to 1235
   TestAssertIs "a stack", the short name of stack id 1234, "WindowsOwner"
   TestAssertIs "a stack by itself", the short name of stack id 1234 of stack "WindowsOwner", "WindowsOwner"
   TestAssertIs "a stack of a stack", the short name of stack id 1235 of stack "WindowsOwner", "WindowsSub"
end TestStacksById

on TestCloseCardWindow
   -- (HyperCard's words for closing the window of the stack that is worked on)
   create stack "WindowsOwner"
   set the destroyStack of stack "WindowsOwner" to false
   set the defaultStack to "WindowsOwner"
   TestAssert "it is open", "WindowsOwner" is among the lines of the openStacks
   close card window
   TestAssert "it is closed", "WindowsOwner" is not among the lines of the openStacks
   TestAssertIs "its mode", the mode of stack "WindowsOwner", 0
end TestCloseCardWindow

-- hide, show and go with a visual effect, with and without its parts
on TestVisualEffects
   create field "F"
   create card
   go to card 1
   hide field "F" with visual effect "dissolve"
   TestAssertIs "hidden", the visible of field "F", false
   show field "F" with visual effect "dissolve" fast
   TestAssertIs "shown", the visible of field "F", true
   lock screen
   hide field "F"
   unlock screen with visual effect "wipe left" very fast
   TestAssertIs "the screen is not locked", the lockScreen, false
   visual effect "push" to gray
   visual effect "scroll left" very fast
   go to card 2
   TestAssertIs "the card", the number of this card, 2
   go to card 1
   TestAssertIs "and back", the number of this card, 1
end TestVisualEffects

on TestVisualEffectsOfTheSystem
   -- (an effect with a direction, a sound or an area is one of
   -- QuickTime's or Core Image's; elsewhere there is none)
   create field "F"
   create image "I"
   hide field "F" with visual effect "dissolve" with direction "left" and sound "x" and rect "0,0,9,9" and image id (the id of image "I")
   TestAssertIs "hidden", the visible of field "F", false
   show field "F" with visual effect "dissolve" with direction "left"
   TestAssertIs "shown", the visible of field "F", true
end TestVisualEffectsOfTheSystem

on TestTaskBarAndMenuBar
   -- (they are the system's: nothing answers, and nothing fails)
   local tError
   try
      hide taskBar
      show taskBar
      hide menuBar
      show menuBar
   catch tError
   end try
   TestAssertIs "hidden and shown", tError, empty
end TestTaskBarAndMenuBar
