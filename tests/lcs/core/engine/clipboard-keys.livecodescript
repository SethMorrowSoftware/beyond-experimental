script "CoreEngineClipboardKeys"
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
"is (not) among the keys of" each clipboard, and each clipboard as a whole, without the
name of a form in brackets. What each form holds is in clipboard.livecodescript, and
which clipboard a word is about in clipboards.livecodescript.
*/

-- (The same as those of clipboards.livecodescript)
on TestSetup
   TestSkipIf "environment", "server"
   if the platform is "Linux" then TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
   set the clipboardData to empty
   set the dragData to empty
end TestSetup

on TestTeardown
   set the clipboardData to empty
   set the dragData to empty
end TestTeardown

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestKeysOfTheClipboard
   set the clipboardData["text"] to "some text"
   TestAssertIs "text is there", "text" is not among the keys of the clipboardData, false
   TestAssertIs "html can be made of it", "html" is not among the keys of the clipboardData, false
   TestAssertIs "files are not there", "files" is not among the keys of the clipboardData, true
   TestAssertIs "nor is what is no form", "nonsense" is not among the keys of the clipboardData, true
   TestAssertIs "full: text is there", "text" is not among the keys of the fullClipboardData, false
   TestAssertIs "full: files are not there", "files" is not among the keys of the fullClipboardData, true
   TestAssertIs "full: nor is what is no form", "nonsense" is not among the keys of the fullClipboardData, true
end TestKeysOfTheClipboard

on TestKeysOfWhatIsDragged
   TestAssertIs "nothing yet", "text" is not among the keys of the dragData, true
   TestAssertIs "full: nothing yet", "text" is not among the keys of the fullDragData, true
   set the dragData["text"] to "some text"
   TestAssertIs "text is there", "text" is not among the keys of the dragData, false
   TestAssertIs "files are not there", "files" is not among the keys of the dragData, true
   TestAssertIs "full: text is there", "text" is not among the keys of the fullDragData, false
   TestAssertIs "full: files are not there", "files" is not among the keys of the fullDragData, true
end TestKeysOfWhatIsDragged

on TestKeysOfTheRawData
   local tKey
   lock clipboard
   set the clipboardData["text"] to "some text"
   put line 1 of the keys of the rawClipboardData into tKey
   TestAssert "a form of the system's own", tKey is not empty
   TestAssertIs "it is there", tKey is not among the keys of the rawClipboardData, false
   TestAssertIs "another is not", "org.openxtalk.none" is not among the keys of the rawClipboardData, true
   unlock clipboard
   set the dragData["text"] to "some text"
   TestAssertIs "dragged: another is not", "org.openxtalk.none" is not among the keys of the rawDragData, true
end TestKeysOfTheRawData

on TestAWholeClipboardAsText
   set the clipboardData to "copied"
   TestAssertIs "the text that is copied", the clipboardData, "copied"
   TestAssertIs "is its text form", the clipboardData["text"], "copied"
   set the dragData to "dragged"
   TestAssertIs "the text that is dragged", the dragData, "dragged"
   TestAssertIs "is its text form, too", the dragData["text"], "dragged"
   set the clipboardData to empty
   TestAssertIs "empty takes it off", the keys of the clipboardData, empty
end TestAWholeClipboardAsText

on TestTheOtherNamesHaveNoWhole
   set the clipboardData to "copied"
   __AssertRefused "get the fullClipboardData", "EE_CLIPBOARD_BADREP", "the fullClipboardData"
   __AssertRefused "get the fullDragData", "EE_CLIPBOARD_BADREP", "the fullDragData"
   __AssertRefused "get the rawClipboardData", "EE_CLIPBOARD_NOTLOCKED", "the rawClipboardData, not locked"
   __AssertRefused "set the rawClipboardData to empty", "EE_CLIPBOARD_NOTLOCKED", "set the rawClipboardData, not locked"
   lock clipboard
   __AssertRefused "get the rawClipboardData", "EE_CLIPBOARD_BADREP", "the rawClipboardData, locked"
   unlock clipboard
   __AssertRefused "get the rawDragData", "EE_CLIPBOARD_BADREP", "the rawDragData"
   TestAssertIs "what was copied is there still", the clipboardData["text"], "copied"
end TestTheOtherNamesHaveNoWhole

on TestSettingTheOtherNamesFromAnArray
   local tForms
   put "of an array" into tForms["text"]
   set the fullClipboardData to tForms
   TestAssertIs "the fullClipboardData", the clipboardData["text"], "of an array"
   set the fullDragData to tForms
   TestAssertIs "the fullDragData", the dragData["text"], "of an array"
   set the fullClipboardData to "no array"
   TestAssertIs "what is no array takes it off", the keys of the clipboardData, empty

   lock clipboard
   set the clipboardData["text"] to "some text"
   set the rawClipboardData to empty
   TestAssertIs "the rawClipboardData set to empty", the keys of the clipboardData, empty
   unlock clipboard
   set the dragData to "some text"
   set the rawDragData to empty
   TestAssertIs "the rawDragData set to empty", the keys of the dragData, empty
end TestSettingTheOtherNamesFromAnArray
