script "CoreInterfaceModifierRawKeys"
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

/*
On macOS the engine has never sent rawKeyDown or rawKeyUp for Shift,
Control, Option, Command or Caps Lock pressed alone (Windows and Linux
do). The global modifierRawKeys, false by default so stacks see what they
always saw, turns them on. The mapping of the Mac's key events to key
codes is tested in C++ (engine/test/test_mac_modifier_keys.cpp); this
pins the property and that its name is free as before.
*/

on TestModifierRawKeysProperty
   TestAssert "the modifierRawKeys is false by default", \
         the modifierRawKeys is false
   set the modifierRawKeys to true
   TestAssert "it can be set to true", the modifierRawKeys is true
   set the modifierRawKeys to "false"
   TestAssert "it takes a string false", the modifierRawKeys is false

   local tError
   try
      set the modifierRawKeys to "sometimes"
   catch tError
   end try
   TestAssert "a value that is not a boolean is refused", tError is not empty
   TestAssert "and the property is as it was", the modifierRawKeys is false
end TestModifierRawKeysProperty

-- The name is no keyword: a custom property, a variable and a handler of
-- that name are as they were
on TestModifierRawKeysNameAsBefore
   local tButton
   create button "OXTModifierRawKeysProbe"
   put it into tButton
   set the modifierRawKeys of tButton to "mine"
   TestAssert "the modifierRawKeys of an object is its custom property", \
         the modifierRawKeys of tButton is "mine"
   TestAssert "and the global one is apart from it", \
         the modifierRawKeys is false
   delete tButton

   local modifierRawKeys
   put 41 into modifierRawKeys
   add 1 to modifierRawKeys
   TestAssert "a variable of that name is a variable", modifierRawKeys is 42
   TestAssert "a handler of that name is a handler", \
         _CallModifierRawKeys() is "called"
end TestModifierRawKeysNameAsBefore

private function _CallModifierRawKeys
   return modifierRawKeys("called")
end _CallModifierRawKeys

private function modifierRawKeys pValue
   return pValue
end modifierRawKeys
