script "TestEngineListeners"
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

-- OXT-Beyond: what the development engine tells the IDE of by itself:
-- propertyChanged, of an object that a script listens to (_internal listen to),
-- and _mainStacksChanged, to the home stack. The IDE library builds on them
-- (idelibrary/propertylisteners). They are sent while the engine waits, so a
-- test that is to be told something waits with messages.

constant kStack = "OXTListenedTo"
constant kOther = "OXTListenedToOther"

local sTold, sMakesStack, sThrottle

on TestSetup
   put the revPropertyListenerThrottle into sThrottle
   create invisible stack kStack
   create button "one" in card 1 of stack kStack
   create button "two" in card 1 of stack kStack
   put false into sMakesStack
   -- (the IDE's own front script keeps every propertyChanged)
   insert the script of me into front
   _LetItTell
   put empty into sTold
end TestSetup

on TestTeardown
   local tStack
   set the revPropertyListenerThrottle to sThrottle
   remove the script of me from front
   repeat for each item tStack in kStack & comma & kOther
      if tStack is among the lines of the mainStacks then
         delete stack tStack
      end if
   end repeat
end TestTeardown

-- (what is told is the object that called the handler with this in it)
private command _Listen pObject
   _internal listen to pObject
end _Listen

private command _StopListening pObject
   _internal cancel listener for pObject
end _StopListening

private command _LetItTell
   wait 20 milliseconds with messages
end _LetItTell

on propertyChanged pObject
   -- (what is open in the IDE listens to stacks)
   if word 1 of pObject is not "button" then pass propertyChanged
   put "changed" && the short name of pObject & return after sTold
end propertyChanged

on _mainStacksChanged
   put "stacks" & return after sTold
   if sMakesStack then
      put false into sMakesStack
      create invisible stack kOther
   end if
   pass _mainStacksChanged
end _mainStacksChanged

private function _Told
   local tTold
   put sTold into tTold
   put empty into sTold
   return tTold
end _Told

on TestPropertyChanged
   local tOne
   set the revPropertyListenerThrottle to 0
   put the long id of button "one" of card 1 of stack kStack into tOne
   _Listen tOne

   set the label of tOne to "a"
   set the width of tOne to 77
   set the label of button "two" of card 1 of stack kStack to "b"
   TestAssertIs "nothing is told while a handler runs", _Told(), empty
   _LetItTell
   TestAssertIs "propertyChanged comes once for all that it changed in the object", \
         _Told(), "changed one" & return
   _LetItTell
   TestAssertIs "   and not again", _Told(), empty

   set the uAnything of tOne to 1
   _LetItTell
   TestAssertIs "a custom property is one of its properties", _Told(), "changed one" & return

   _StopListening tOne
   set the label of tOne to "c"
   _LetItTell
   TestAssertIs "nothing is told once nothing listens", _Told(), empty
end TestPropertyChanged

on TestPropertyChangedIsThrottled
   local tOne, tStarted
   set the revPropertyListenerThrottle to 400
   TestAssertIs "the revPropertyListenerThrottle is what a script sets", the revPropertyListenerThrottle, 400
   put the long id of button "one" of card 1 of stack kStack into tOne
   _Listen tOne
   put the milliseconds into tStarted
   set the label of tOne to "a"
   _LetItTell
   TestAssertIs "the first change is told at once", _Told(), "changed one" & return

   set the label of tOne to "b"
   _LetItTell
   set the label of tOne to "c"
   _LetItTell
   TestAssertIs "the next waits", _Told(), empty
   repeat until sTold is not empty or the milliseconds - tStarted > 5000
      _LetItTell
   end repeat
   TestAssert "   until the revPropertyListenerThrottle is over", the milliseconds - tStarted >= 400
   repeat 5 times
      _LetItTell
   end repeat
   TestAssertIs "   and then comes once", _Told(), "changed one" & return
   _StopListening tOne
end TestPropertyChangedIsThrottled

on TestMainStacksChanged
   create invisible stack kOther
   TestAssertIs "nothing is told while a handler makes a stack", _Told(), empty
   _LetItTell
   TestAssertIs "_mainStacksChanged comes when it has", _Told(), "stacks" & return
   set the label of stack kOther to "a"
   create button in card 1 of stack kOther
   _LetItTell
   TestAssertIs "   but not for what is in the stack", _Told(), empty

   delete stack kOther
   _LetItTell
   TestAssertIs "_mainStacksChanged comes when one is deleted", _Told(), "stacks" & return

   set the mainStack of stack kStack to kStack
   create invisible stack kOther
   _LetItTell
   get _Told()
   set the mainStack of stack kOther to kStack
   _LetItTell
   TestAssertIs "   and when one becomes a substack", _Told(), "stacks" & return

   -- (or a handler that makes a stack each time would never be done)
   delete stack kOther
   _LetItTell
   get _Told()
   put true into sMakesStack
   delete stack kStack
   _LetItTell
   _LetItTell
   TestAssertIs "what a _mainStacksChanged handler does is not told", _Told(), "stacks" & return
   TestAssert "   though it is done", there is a stack kOther
end TestMainStacksChanged
