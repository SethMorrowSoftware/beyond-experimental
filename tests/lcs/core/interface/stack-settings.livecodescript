script "CoreInterface_StackSettings"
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
Settings of a stack that are kept in another one (the boxes of its title bar
are words of its decorations), and those that stand for something that is
gone and give the same answer since: a script that asks for one must go on.
*/

on TestSetup
   create invisible stack "StackSettings"
   set the defaultStack to "StackSettings"
end TestSetup

on TestTeardown
   if there is a stack "StackSettings" then delete stack "StackSettings"
end TestTeardown

private command __Is pProperty, pExpected
   local tValue
   do "put the" && pProperty && "of stack" && quote & "StackSettings" & quote && "into tValue"
   TestAssertIs "the" && pProperty, tValue, pExpected
end __Is

-- The words of the decorations that a box of the title bar sets
on TestBoxesOfTheTitleBar
   set the decorations of stack "StackSettings" to "title,menu,minimize,maximize,close"
   __Is "closeBox", true
   __Is "zoomBox", true
   __Is "maximizeBox", true
   __Is "minimizeBox", true
   __Is "collapseBox", true
   __Is "draggable", true

   set the closeBox of stack "StackSettings" to false
   __Is "decorations", "title,menu,minimize,maximize"
   __Is "closeBox", false
   set the zoomBox of stack "StackSettings" to false
   __Is "decorations", "title,menu,minimize"
   __Is "zoomBox", false
   __Is "maximizeBox", false
   set the maximizeBox of stack "StackSettings" to true
   __Is "decorations", "title,menu,minimize,maximize"
   __Is "zoomBox", true
   set the collapseBox of stack "StackSettings" to false
   __Is "decorations", "title,menu,maximize"
   set the minimizeBox of stack "StackSettings" to true
   __Is "decorations", "title,menu,minimize,maximize"
   set the minimizeBox of stack "StackSettings" to false
   __Is "decorations", "title,menu,maximize"
   set the closeBox of stack "StackSettings" to true
   __Is "decorations", "title,menu,maximize,close"

   -- Both of these are true for every window with a title bar, as in
   -- LiveCode, also for one without the box
   __Is "minimizeBox", true
   __Is "collapseBox", true

   set the decorations of stack "StackSettings" to empty
   __Is "closeBox", false
   __Is "zoomBox", false
   __Is "minimizeBox", false
   __Is "collapseBox", false
   __Is "draggable", false
end TestBoxesOfTheTitleBar

on TestOtherWordsOfTheDecorations
   set the decorations of stack "StackSettings" to "title,menu,minimize,maximize,close"
   set the metal of stack "StackSettings" to true
   __Is "decorations", "title,menu,minimize,maximize,close,metal"
   set the systemWindow of stack "StackSettings" to true
   __Is "decorations", "title,menu,minimize,maximize,close,metal,system"
   set the shadow of stack "StackSettings" to false
   __Is "decorations", "title,menu,minimize,maximize,close,metal,system,noshadow"
   __Is "metal", true
   __Is "systemWindow", true
   __Is "shadow", false
   set the shadow of stack "StackSettings" to true
   set the systemWindow of stack "StackSettings" to false
   set the metal of stack "StackSettings" to false
   __Is "decorations", "title,menu,minimize,maximize,close"

   -- (that a window can be dragged comes from its title bar alone)
   set the draggable of stack "StackSettings" to false
   __Is "decorations", "title,menu,minimize,maximize,close"
   __Is "draggable", true
end TestOtherWordsOfTheDecorations

-- What is always the same: the size and the freeSize of a stack in its file
-- (HyperCard's), that it is no HyperCard stack once it is open, and that it is
-- saved compressed
on TestSettingsThatAreAlwaysTheSame
   __Is "size", 10000
   __Is "freeSize", 0
   __Is "hcStack", false
   __Is "saveCompressed", true
   set the saveCompressed of stack "StackSettings" to false
   __Is "saveCompressed", true
   __Is "externalPackages", empty
   __Is "number", 0
   __Is "layer", 0
end TestSettingsThatAreAlwaysTheSame

on TestLabels
   set the label of stack "StackSettings" to "Label"
   TestAssertIs "the unicodeLabel is the label in UTF-16", \
         the unicodeLabel of stack "StackSettings", uniEncode("Label")
   set the unicodeLabel of stack "StackSettings" to uniEncode("Other")
   __Is "label", "Other"
   set the unicodeLabel of stack "StackSettings" to textEncode(numToCodepoint(960) & "r", "UTF16")
   __Is "label", numToCodepoint(960) & "r"
   set the unicodeLabel of stack "StackSettings" to empty
   __Is "label", empty

   create group "group"
   set the unicodeLabel of group "group" to uniEncode("A group")
   TestAssertIs "the label of a group", the label of group "group", "A group"
   TestAssertIs "the unicodeLabel of a group", the unicodeLabel of group "group", uniEncode("A group")
end TestLabels

on TestTheDocumentOfAWindow
   __Is "documentFilename", empty
   __Is "modifiedMark", false
   set the modifiedMark of stack "StackSettings" to true
   __Is "modifiedMark", true
   set the modifiedMark of stack "StackSettings" to false
   __Is "modifiedMark", false

   set the documentFilename of stack "StackSettings" to specialFolderPath("temporary") & "/a document.txt"
   TestAssert "the documentFilename", the documentFilename of stack "StackSettings" ends with "/a document.txt"
   set the documentFilename of stack "StackSettings" to empty
   __Is "documentFilename", empty
end TestTheDocumentOfAWindow

-- How a stack is drawn that has its own layers: its type is empty until it
-- has acceleratedRendering, which setting one of them does not turn on but for
-- the type
on TestCompositor
   local tError, tValue
   __Is "acceleratedRendering", false
   __Is "compositorType", empty
   __Is "compositorTileSize", empty
   __Is "compositorCacheLimit", empty

   set the compositorType of stack "StackSettings" to "Software"
   __Is "compositorType", "Software"
   __Is "acceleratedRendering", true
   repeat for each item tValue in "16,32,64,128,256"
      set the compositorTileSize of stack "StackSettings" to tValue
      __Is "compositorTileSize", tValue
   end repeat
   set the compositorCacheLimit of stack "StackSettings" to 1000000
   __Is "compositorCacheLimit", 1000000

   repeat for each item tValue in "15,33,512,0"
      put "none" into tError
      try
         set the compositorTileSize of stack "StackSettings" to tValue
      catch tError
      end try
      -- (744: a size no tile can have)
      TestAssertIs "the compositorTileSize" && tValue, item 1 of tError, 744
   end repeat
   put "none" into tError
   try
      set the compositorType of stack "StackSettings" to "no such type"
   catch tError
   end try
   TestAssertIs "a compositorType that there is not", item 1 of tError, 855
   __Is "compositorType", "Software"
   __Is "compositorTileSize", 256

   set the acceleratedRendering of stack "StackSettings" to false
   __Is "acceleratedRendering", false
   __Is "compositorType", empty
end TestCompositor

on TestDeferScreenUpdates
   __Is "deferScreenUpdates", false
   __Is "effective deferScreenUpdates", false
   set the deferScreenUpdates of stack "StackSettings" to true
   __Is "deferScreenUpdates", true
   set the deferScreenUpdates of stack "StackSettings" to false
   __Is "deferScreenUpdates", false
end TestDeferScreenUpdates

on TestEditingABackground
   -- (only a stack that is open can be edited)
   TestSkipIfNot "ui"
   go stack "StackSettings"
   __Is "editBackground", false
   set the editBackground of stack "StackSettings" to true
   __Is "editBackground", false

   create group "back"
   set the backgroundBehavior of group "back" to true
   create button "in it" in group "back"
   set the editBackground of stack "StackSettings" to true
   __Is "editBackground", true
   set the editBackground of stack "StackSettings" to false
   __Is "editBackground", false
   TestAssert "the group is still there", there is a group "back"

   -- (the word without a stack is for the one that is the defaultStack)
   set the editBackground to true
   __Is "editBackground", true
   TestAssertIs "the editBackground without a stack", the editBackground, true
   set the editBackground to false
   __Is "editBackground", false
end TestEditingABackground

-- The textHeight that was not set is what the objects come to by themselves
on TestTextHeights
   local tObject, tValue
   create button "button"
   create group "group"
   repeat for each item tObject in "stack 'StackSettings',card 1,button 'button',group 'group'"
      replace "'" with quote in tObject
      do "set the textHeight of" && tObject && "to 30"
      do "put the textHeight of" && tObject && "into tValue"
      TestAssertIs "the textHeight of" && tObject, tValue, 30
   end repeat
end TestTextHeights
