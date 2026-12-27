script "ScriptEditorSnippetViewer"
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

-- OXT-Beyond: the Snippet Viewer, which shows a piece of code from the
-- guides. The code was in the font of the IDE's windows, whose letters are
-- not all as wide as each other; it is in the Script Editor's now.

constant kViewer = "revIDESnippetViewer"
constant kBehavior = "revIDESnippetViewerBehavior"
constant kPrefs = "editor,font|editor,fontsize"

local sPrefs, sLoaded

on TestSetup
   local tPref
   put the mainStacks into sLoaded
   -- the viewer's stack, after the script that is its behavior, and what the
   -- Script Editor's words are set in. (A stack that is loaded before its
   -- behavior stays without it, and the IDE loads the viewer by itself when it
   -- builds the documentation, as it does in a new checkout: loaded anew)
   lock messages
   if kViewer is among the lines of the mainStacks then delete stack kViewer
   unlock messages
   get the number of cards of stack (revEnvironmentToolsetPath() & "/palettes/snippet viewer/behaviors/revidesnippetviewerbehavior.livecodescript")
   get the number of cards of stack (revEnvironmentToolsetPath() & "/palettes/snippet viewer/revidesnippetviewer.livecode")
   set the itemDelimiter to "|"
   repeat for each item tPref in kPrefs
      put __Pref(tPref) into sPrefs[tPref]
   end repeat
end TestSetup

on TestTeardown
   local tPref, tStack
   set the itemDelimiter to "|"
   repeat for each item tPref in kPrefs
      __SetPref tPref, sPrefs[tPref]
   end repeat
   lock messages
   repeat for each item tStack in kViewer & "|" & kBehavior
      if tStack is among the lines of the mainStacks and tStack is not among the lines of sLoaded then delete stack tStack
   end repeat
   unlock messages
end TestTeardown

private function __Pref pName
   dispatch function "sePrefGet" to stack "revSEUtilities" with pName
   return the result
end __Pref

private command __SetPref pName, pValue
   dispatch "sePrefSet" to stack "revSEUtilities" with pName, pValue
end __SetPref

on TestTheCodeIsInTheScriptEditorsFont
   local tField, tCode, tSize
   put the long id of field "Snippet" of stack kViewer into tField
   put "on mouseUp" & return & "   answer " & quote & "Hello" & quote & return & "end mouseUp" into tCode
   repeat for each item tSize in "11,15"
      __SetPref "editor,font", "Helvetica"
      __SetPref "editor,fontsize", tSize
      dispatch "revIDESnippetViewerSetSnippet" to stack kViewer with tCode
      TestAssert "the viewer took the code:" && tSize, it is "handled"
      TestAssert "the code is there as it was given:" && tSize, the text of tField is tCode
      TestDiagnostic "the code is in" && the textFont of tField && the textSize of tField
      TestAssert "the code is in the Script Editor's font:" && tSize, the textFont of tField is "Helvetica"
      TestAssert "and in its size:" && tSize, the textSize of tField is tSize
   end repeat
end TestTheCodeIsInTheScriptEditorsFont

on TestTheCodeWithoutAFontOfTheScriptEditors
   -- (the Script Editor's own font, which this engine does not have, is what
   -- it uses when nobody has chosen another)
   __SetPref "editor,font", empty
   dispatch "revIDESnippetViewerSetSnippet" to stack kViewer with "beep"
   TestAssert "the viewer took the code", it is "handled"
   TestAssert "the code is there", the text of field "Snippet" of stack kViewer is "beep"
end TestTheCodeWithoutAFontOfTheScriptEditors
