script "CoreInterfaceObjectsUnderTheMouse"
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
The words that name an object by what the user did (the clickField, the mouseControl,
the foundField and so on) can stand wherever an object can: the name of the clickField,
the text of the foundField.
*/

on TestSetup
   TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
end TestSetup

on TestTeardown
   if there is a stack "UnderTheMouse" then delete stack "UnderTheMouse"
end TestTeardown

private command __Show
   create stack "UnderTheMouse"
   set the defaultStack to "UnderTheMouse"
   set the rect of stack "UnderTheMouse" to 100,120,400,320
   create field "Words"
   set the rect of field "Words" to 10,10,200,60
   set the text of field "Words" to "one two three"
   set the lockText of field "Words" to true
   create button "Below"
   set the rect of button "Below" to 10,100,110,130
   wait 200 milliseconds with messages
end __Show

private command __AssertNone pWord
   local tError
   try
      do "get the name of the" && pWord
   catch tError
   end try
   TestAssert "no" && pWord, TestErrorMatches(tError, "EE_CHUNK_NOTARGET")
end __AssertNone

on TestTheClick
   __Show
   click at the loc of field "Words"
   TestAssertIs "the clickField", the name of the clickField, the name of field "Words"
   TestAssertIs "its text", the text of the clickField, "one two three"
   TestAssertIs "the clickStack", the short name of the clickStack, "UnderTheMouse"
   click at the loc of button "Below"
   __AssertNone "clickField"
   TestAssertIs "the clickStack after a click beside the field", the short name of the clickStack, "UnderTheMouse"
end TestTheClick

on TestWhatWasFound
   __Show
   __AssertNone "foundField"
   find "two" in field "Words"
   TestAssertIs "the foundField", the name of the foundField, the name of field "Words"
   TestAssertIs "its text", the text of the foundField, "one two three"
   find empty
end TestWhatWasFound

on TestTheSelection
   __Show
   select empty
   __AssertNone "selectedField"
   set the lockText of field "Words" to false
   select word 2 of field "Words"
   TestAssertIs "the selectedField", the name of the selectedField, the name of field "Words"
   select empty

   __AssertNone "selectedImage"
   create image "Picture"
   set the rect of image "Picture" to 220,10,260,50
   choose select tool
   drag from 225,15 to 250,40
   TestAssertIs "the selectedImage", the name of the selectedImage, the name of image "Picture"
   choose browse tool
end TestTheSelection

on TestTheMouse
   __Show
   set the screenMouseLoc to globalLoc(the loc of button "Below")
   wait 200 milliseconds with messages
   if the mouseStack is empty then
      TestSkip "what is under the mouse", "the mouse cannot be moved here"
      exit TestTheMouse
   end if
   TestAssertIs "the mouseControl", the name of the mouseControl, the name of button "Below"
   TestAssertIs "the mouseStack", the short name of the mouseStack, "UnderTheMouse"
   TestAssert "the mouseColor is a colour", the number of items of the mouseColor is 3
   set the screenMouseLoc to globalLoc("280,180")
   wait 200 milliseconds with messages
   __AssertNone "mouseControl"
end TestTheMouse

on TestAControlAtAPlaceOfTheScreen
   local tPlace
   __Show
   put globalLoc(the loc of button "Below") into tPlace
   if the platform is among the items of "MacOS,Win32" then
      TestAssertIs "a button", the name of (controlAtScreenLoc(tPlace)), the name of button "Below"
   else
      TestAssertIs "a button, which only macOS and Windows find", controlAtScreenLoc(tPlace), empty
   end if
   TestAssertIs "nowhere", controlAtScreenLoc("-30000,-30000"), empty
end TestAControlAtAPlaceOfTheScreen
