script "CoreEngineExtensionsScriptObject"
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
The properties of an object, as xTalk Builder code gets and sets them: "property ... of ..."
with the name of the property as text. A name that the engine does not know is that of a
custom property.
*/

on TestSetup
   TestSkipIfNot "lcb"
   TestLoadAuxiliaryExtension "_script_object"
end TestSetup

on TestTeardown
   if there is a stack "Owner" then
      delete stack "Owner"
   end if
end TestTeardown

private function _MakeButton
   create stack "Owner"
   set the defaultStack to "Owner"
   create button "Thing"
   return the long id of button "Thing"
end _MakeButton

on TestPropertiesOfTheEngine
   local tButton
   put _MakeButton() into tButton
   set the rect of button "Thing" to 10,20,110,50
   TestAssertIs "a number", TestObjectProperty(tButton, "width"), 100
   TestAssertIs "a list", TestObjectProperty(tButton, "rect"), "10,20,110,50"
   TestAssertIs "true or false", TestObjectProperty(tButton, "visible"), true
   TestAssertIs "in any case", TestObjectProperty(tButton, "BackgroundColor"), the backgroundColor of button "Thing"

   TestSetObjectProperty tButton, "label", "Press"
   TestAssertIs "a text is set", the label of button "Thing", "Press"
   TestSetObjectProperty tButton, "width", 80
   TestAssertIs "a number is set", the width of button "Thing", 80
   TestSetObjectProperty tButton, "visible", false
   TestAssertIs "true or false is set", the visible of button "Thing", false
   TestSetObjectProperty tButton, "backgroundColor", "1,2,3"
   TestAssertIs "a color is set", the backgroundColor of button "Thing", "1,2,3"
end TestPropertiesOfTheEngine

on TestNamesAndIds
   local tButton, tWord, tProperty
   put _MakeButton() into tButton
   repeat for each item tWord in "short,long,abbreviated,abbrev"
      repeat for each item tProperty in "id,name"
         TestAssertIs "the" && tWord && tProperty, TestObjectProperty(tButton, tWord && tProperty), \
               value("the" && tWord && tProperty && "of" && tButton)
      end repeat
   end repeat
   TestAssertIs "the name", TestObjectProperty(tButton, "name"), the name of button "Thing"
   TestAssertIs "the id", TestObjectProperty(tButton, "id"), the id of button "Thing"
end TestNamesAndIds

on TestCustomProperties
   local tButton, tProperties
   put _MakeButton() into tButton
   set the uColor of button "Thing" to "green"
   TestAssertIs "a custom property", TestObjectProperty(tButton, "uColor"), "green"
   TestSetObjectProperty tButton, "uColor", "red"
   TestAssertIs "it is set", the uColor of button "Thing", "red"
   TestAssertIs "one that there is not", TestObjectProperty(tButton, "uNothing"), empty
   TestSetObjectProperty tButton, "two words", "both"
   put the customProperties of button "Thing" into tProperties
   TestAssertIs "a name of two words", tProperties["two words"], "both"
   TestAssertIs "is got as well", TestObjectProperty(tButton, "two words"), "both"

   -- In the set that is the object's own at the time
   set the customPropertySet of button "Thing" to "Second"
   TestSetObjectProperty tButton, "uColor", "blue"
   TestAssertIs "from the other set", TestObjectProperty(tButton, "uColor"), "blue"
   set the customPropertySet of button "Thing" to empty
   TestAssertIs "the first set is as it was", TestObjectProperty(tButton, "uColor"), "red"
end TestCustomProperties

on TestHandlersForAProperty
   local tButton
   put _MakeButton() into tButton
   set the script of button "Thing" to "getProp uTwice" & return & "return 2 * the uOnce of me" & return & \
         "end uTwice" & return & "setProp uTwice pValue" & return & "set the uOnce of me to pValue / 2" & \
         return & "end uTwice"
   TestSetObjectProperty tButton, "uTwice", 14
   TestAssertIs "setProp runs", the uOnce of button "Thing", 7
   set the uOnce of button "Thing" to 4
   TestAssertIs "getProp runs", TestObjectProperty(tButton, "uTwice"), 8
end TestHandlersForAProperty

on _SetTheRect pObject
   TestSetObjectProperty pObject, "rect", "this is none"
end _SetTheRect

on _SetTheId pObject
   TestSetObjectProperty pObject, "id", "seven"
end _SetTheId

on TestWhatFails
   local tButton, tError
   put _MakeButton() into tButton
   set the rect of button "Thing" to 10,20,110,50
   repeat for each item tHandler in "_SetTheRect,_SetTheId"
      put empty into tError
      try
         dispatch tHandler to me with tButton
      catch tError
      end try
      TestDiagnostic tError
      TestAssert tHandler && "is an error of the script", tError contains "script error"
   end repeat
   TestAssertIs "the object is as it was", the rect of button "Thing", "10,20,110,50"
end TestWhatFails
