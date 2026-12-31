script "CoreEngineOxtWords"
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
The engine's properties that begin with "oxt". Each is one more word for a property that
begins with "rev", and the old word stays. Those that only the IDE's engine has are in
ide/tests/core/enginewords.livecodescript.
*/

on TestSetup
   create button "Behavior"
   set the script of it to "command ofTheBehavior; end ofTheBehavior"
   create button "Test"
   set the script of it to "local sOne; global gTwo; function second pThree; put 1 into tFour; end second; command first; end first"
   set the behavior of it to the long id of button "Behavior"
end TestSetup

on TestTeardown
   delete button "Test"
   delete button "Behavior"
end TestTeardown

private function _Same pOld, pNew
   local tOld, tNew
   put value(pOld) into tOld
   put value(pNew) into tNew
   if the keys of tOld is not empty then return (tOld is an array and tOld is tNew)
   return (tOld is not an array and tNew is not an array and tOld is tNew)
end _Same

-- pOld and pNew: the word, and pHas is something that its value has
private command _TestOf pOld, pNew, pOf, pHas
   local tForm, tOld
   repeat for each item tForm in "the ,the effective "
      put tForm & pOld && pOf into tOld
      TestAssert tForm & pNew && pOf && "is" && tOld, _Same(tOld, tForm & pNew && pOf)
      TestAssert "   and has" && pHas, value(tOld) contains pHas or pHas is among the keys of value(tOld)
   end repeat
end _TestOf

on TestOxtAvailableHandlers
   local tObject
   _TestOf "revAvailableHandlers", "oxtAvailableHandlers", "of button" && quote & "Test" & quote, " second "
   repeat for each item tObject in "this stack,this card"
      TestAssert "the oxtAvailableHandlers of" && tObject, \
            _Same("the effective revAvailableHandlers of" && tObject, "the effective oxtAvailableHandlers of" && tObject)
   end repeat
end TestOxtAvailableHandlers

on TestOxtAvailableVariables
   get the revAvailableHandlers of button "Test"
   TestAssertIs "the names of the script", the oxtAvailableVariables of button "Test", "sOne" & return & "gTwo"
   TestAssertIs "   as the old word has them", the oxtAvailableVariables of button "Test", the revAvailableVariables of button "Test"
   TestAssert "the names of a handler", the oxtAvailableVariables["F,second"] of button "Test" contains "pThree"
   TestAssertIs "   as the old word has them", the oxtAvailableVariables["F,second"] of button "Test", \
         the revAvailableVariables["F,second"] of button "Test"
end TestOxtAvailableVariables

on TestOxtScriptDescription
   local tOld, tNew
   put the revScriptDescription of button "Test" into tOld
   put the oxtScriptDescription of button "Test" into tNew
   TestAssert "it has the handlers", tNew["handlers"]["second"] is an array
   TestAssert "as the old word has them", tNew is tOld
   put the effective revScriptDescription of button "Test" into tOld
   put the effective oxtScriptDescription of button "Test" into tNew
   TestAssert "the effective one has the object", tNew[the number of elements of tNew] is an array
   TestAssert "as the old word has it", tNew is tOld
end TestOxtScriptDescription

on TestOxtBehaviorUses
   local tNew
   put the oxtBehaviorUses of button "Behavior" into tNew
   TestAssertIs "the object that uses it", the number of elements of tNew, 1
   TestAssert "as the old word has it", tNew is the revBehaviorUses of button "Behavior"
end TestOxtBehaviorUses

on TestOxtLibraryMapping
   set the oxtLibraryMapping["oxtwords_new"] to "/new"
   TestAssertIs "what the new word sets, the old one has", the revLibraryMapping["oxtwords_new"], "/new"
   set the revLibraryMapping["oxtwords_old"] to "/old"
   TestAssertIs "what the old word sets, the new one has", the oxtLibraryMapping["oxtwords_old"], "/old"
end TestOxtLibraryMapping

on TestOxtLicense
   local tOld, tNew
   TestAssertIs "the info", the oxtLicenseInfo, the revLicenseInfo
   put the revLicenseInfo["expiry"] into tOld
   put the oxtLicenseInfo["expiry"] into tNew
   TestAssert "a part of the info", tNew is tOld
   put the revLicenseLimits into tOld
   put the oxtLicenseLimits into tNew
   TestAssert "the limits", tNew is tOld
end TestOxtLicense

-- Each old word is there still, and has a new one. The runtime behaviour is a setting that
-- nothing reads any more (kept-settings.livecodescript)
on TestOxtWordsBesideTheOldOnes
   local tWord, tNames, tOld
   put the propertyNames into tNames
   repeat for each line tWord in tNames
      if tWord begins with "rev" and tWord is not "revRuntimeBehaviour" then
         add 1 to tOld
         TestAssert tWord && "has a new word", "oxt" & char 4 to -1 of tWord is among the lines of tNames
      else if tWord begins with "oxt" then
         TestAssert tWord && "has its old word", "rev" & char 4 to -1 of tWord is among the lines of tNames
      end if
   end repeat
   TestAssert "the words are found", tOld >= 7
   -- (these would take a name from the handlers of a stack)
   repeat for each line tWord in the functionNames & return & the commandNames
      if tWord begins with "oxt" then TestAssert tWord && "is no handler's name", false
   end repeat
end TestOxtWordsBesideTheOldOnes
