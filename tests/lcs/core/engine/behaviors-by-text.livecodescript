script "CoreEngineBehaviorsByText"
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

-- "set the behavior of X to T": what the text T may say, which object it means,
-- and what happens when it means none. The engine reads it as it reads the name
-- of an object in a script, and looks for that object. So it can be relative to
-- the defaultStack, and it can open the file of a stack that no script has used.
--
-- "Behaviors by text" has on its first card the button "First", the group "Group"
-- with the button "Inside", and the field "Field"; on its second card it has the
-- button "Second". "Behaviors user" has the card that gets the behaviors.

constant kStack = "Behaviors by text"
constant kUser = "Behaviors user"
constant kLibrary = "Behaviors library"
constant kSub = "Behaviors sub"
constant kScriptOnly = "BehaviorsScriptOnly"

local sFolder

on TestSetup
   create invisible stack kUser
   create invisible stack kStack
   set the defaultStack to kStack
   create button "First"
   create group "Group"
   create button "Inside" in group "Group"
   create field "Field"
   create card "Two"
   create button "Second"
   go card 1 of stack kStack
end TestSetup

on TestTeardown
   local tName
   repeat for each item tName in kUser & comma & kStack & comma & kLibrary & comma & kScriptOnly
      if there is a stack tName then delete stack tName
   end repeat
   if sFolder is not empty then TestRemoveFolder sFolder
   put empty into sFolder
end TestTeardown

private function _Quoted pText
   return quote & pText & quote
end _Quoted

-- The object that is the behavior, by its short name
private function _Behavior
   local tBehavior
   put the behavior of card 1 of stack kUser into tBehavior
   if tBehavior is empty then return empty
   return the short name of tBehavior
end _Behavior

-- The card has the behavior pHas ("" for none), and gets the text pText. Returns
-- what it has then, and after a colon the error
private function _Set pText, pHas
   local tError
   set the behavior of card 1 of stack kUser to empty
   if pHas is not empty then set the behavior of card 1 of stack kUser to pHas
   try
      set the behavior of card 1 of stack kUser to pText
   catch tError
   end try
   return _Behavior() & ":" & item 1 of line 1 of tError
end _Set

-- pText means the object pName, whether the card has a behavior or not
private command _TestMeans pText, pName
   TestAssertIs pText && "is" && pName, _Set(pText), pName & ":"
   TestAssertIs pText && "is" && pName && "in place of another", _Set(pText, the long id of button "Second" of card 2 of stack kStack), pName & ":"
end _TestMeans

-- pText means nothing that can be a behavior. A card that has one keeps it, and
-- the error is pError. pAlone is the error where it has none, or "none"
private command _TestMeansNothing pText, pError, pAlone
   local tResult
   if pAlone is empty then put pError into pAlone
   put _Set(pText) into tResult
   TestAssertIs pText && "gives no behavior", char 1 to offset(":", tResult) of tResult, ":"
   if pAlone is "none" then
      TestAssertIs pText && "is no error without a behavior", tResult, ":"
   else
      TestAssert pText && "is the error" && pAlone, TestErrorMatches(_After(tResult), pAlone)
   end if
   put _Set(pText, the long id of button "Second" of card 2 of stack kStack) into tResult
   TestAssertIs pText && "leaves the behavior", char 1 to offset(":", tResult) of tResult, "Second:"
   TestAssert pText && "is the error" && pError && "with a behavior", TestErrorMatches(_After(tResult), pError)
end _TestMeansNothing

private function _After pResult
   return char offset(":", pResult) + 1 to -1 of pResult
end _After

on TestTheNamesOfAnObject
   local tForm
   repeat for each item tForm in "long id,abbreviated id,long name,abbreviated name"
      set the defaultStack to kStack
      _TestMeans _Name(tForm), "First"
   end repeat
   -- (these need no defaultStack)
   set the defaultStack to kUser
   _TestMeans _Name("long id"), "First"
   _TestMeans _Name("long name"), "First"
   _TestMeans "stack" && _Quoted(kStack), kStack
   _TestMeans "STACK" && _Quoted(toUpper(kStack)), kStack
end TestTheNamesOfAnObject

private function _Name pForm
   switch pForm
      case "long id"
         return the long id of button "First" of card 1 of stack kStack
      case "abbreviated id"
         return the abbreviated id of button "First" of card 1 of stack kStack
      case "long name"
         return the long name of button "First" of card 1 of stack kStack
      case "abbreviated name"
         return the abbreviated name of button "First" of card 1 of stack kStack
   end switch
end _Name

on TestWordsOfAScript
   set the defaultStack to kStack
   _TestMeans "btn 1", "First"
   _TestMeans "button (1)", "First"
   _TestMeans "  button 1  ", "First"
   _TestMeans "button 1 -- the first", "First"
   _TestMeans "the last button", "Inside"
   _TestMeans "control 1", "First"
   _TestMeans "button" && _Quoted("Inside") && "of group 1", "Inside"
   _TestMeans "button 1 of card id" && the short id of card 1 of stack kStack, "First"
   _TestMeans "button 1 of card" && _Quoted("Two"), "Second"
   _TestMeans "button" && _Quoted("Second") && "of card 2", "Second"
   _TestMeans "this stack", kStack
   -- (a part of its text is the object)
   _TestMeans "char 1 of button 1", "First"
end TestWordsOfAScript

on TestTextThatIsNoObject
   set the defaultStack to kStack
   -- What cannot be read. There is no error where there was no behavior
   _TestMeansNothing "garbage", "EE_PARENTSCRIPT_BADOBJECT", "none"
   _TestMeansNothing "button 1 junk", "EE_PARENTSCRIPT_BADOBJECT", "none"
   _TestMeansNothing "button 1;", "EE_PARENTSCRIPT_BADOBJECT", "none"
   _TestMeansNothing "button 1 + 0", "EE_PARENTSCRIPT_BADOBJECT", "none"
   _TestMeansNothing "button" && _Quoted("Fir") && "&" && _Quoted("st"), "EE_PARENTSCRIPT_BADOBJECT", "none"
   -- What is not there
   _TestMeansNothing "button 99", "EE_CHUNK_NOOBJECT"
   _TestMeansNothing "button 1 of stack" && _Quoted("Behaviors nowhere"), "EE_CHUNK_NOSTACK"
   -- No handler of an object runs that asks for it
   _TestMeansNothing "me", "EE_CHUNK_NOTARGET"
   _TestMeansNothing "button 1 of me", "EE_CHUNK_NOTARGET"
end TestTextThatIsNoObject

on TestObjectsThatCanBeNoBehavior
   local tText
   set the defaultStack to kStack
   repeat for each item tText in "field 1,group 1,card 2,this card,char 1 of field 1"
      _TestMeansNothing tText, "EE_PARENTSCRIPT_BADOBJECT"
   end repeat
end TestObjectsThatCanBeNoBehavior

-- Stacks in files: "Behaviors library" with a button and the substack "Behaviors
-- sub" with a button, and a stack that is a script only
private command _MakeFiles
   put TestMakeFolder() into sFolder
   create invisible stack kLibrary
   set the defaultStack to kLibrary
   set the script of stack kLibrary to "on preOpenStack" & return & "throw" && _Quoted("opened") & return & "end preOpenStack"
   create button "In library"
   create invisible stack kSub
   set the mainStack of stack kSub to kLibrary
   set the defaultStack to kSub
   create button "In sub"
   set the defaultStack to kStack
   save stack kLibrary as _File("library")
   if the result is not empty then throw the result
   delete stack kLibrary
   put "script" && _Quoted(kScriptOnly) & return & "on libraryHandler" & return & "end libraryHandler" & return into url ("file:" & _File("script"))
end _MakeFiles

private function _File pWhich
   if pWhich is "library" then return sFolder & "/library.oxtstack"
   return sFolder & "/script.livecodescript"
end _File

private command _TestFile pText, pStack, pName
   local tOpen
   if there is a stack kLibrary then delete stack kLibrary
   if there is a stack kScriptOnly then delete stack kScriptOnly
   put the openStacks into tOpen
   set the defaultStack to kStack
   TestAssertIs pText && "is" && pName, _Set(pText), pName & ":"
   TestAssert pText & ": its stack is in memory", pStack is among the lines of the mainStacks
   TestAssertIs pText & ": and not open", the openStacks, tOpen
   TestAssertIs pText & ": the defaultStack stays", the short name of the defaultStack, kStack
end _TestFile

on TestAFileThatIsNotOpen
   local tLibrary, tSub, tScript
   _MakeFiles
   put "stack" && _Quoted(_File("library")) into tLibrary
   put "stack" && _Quoted(kSub) into tSub
   put "stack" && _Quoted(_File("script")) into tScript
   _TestFile tLibrary, kLibrary, kLibrary
   _TestFile "button 1 of" && tLibrary, kLibrary, "In library"
   _TestFile "button" && _Quoted("In library") && "of card 1 of" && tLibrary, kLibrary, "In library"
   _TestFile tSub && "of" && tLibrary, kLibrary, kSub
   _TestFile "button 1 of" && tSub && "of" && tLibrary, kLibrary, "In sub"
   _TestFile tScript, kScriptOnly, kScriptOnly

   -- The files that the stack knows
   set the stackFiles of stack kStack to kLibrary & comma & _File("library") & return & kScriptOnly & comma & _File("script")
   _TestFile "button 1 of stack" && _Quoted(kLibrary), kLibrary, "In library"
   _TestFile "stack" && _Quoted(kScriptOnly), kScriptOnly, kScriptOnly
   set the stackFiles of stack kStack to empty

   delete stack kScriptOnly
   if there is a stack kLibrary then delete stack kLibrary
   _TestMeansNothing "stack" && _Quoted(sFolder & "/nowhere.oxtstack"), "EE_CHUNK_NOSTACK"
   _TestMeansNothing "stack" && _Quoted(kLibrary), "EE_CHUNK_NOSTACK"
   _TestMeansNothing "button 1 of" && tScript, "EE_CHUNK_NOOBJECT"
end TestAFileThatIsNotOpen
