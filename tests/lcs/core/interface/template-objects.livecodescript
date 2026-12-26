script "CoreInterfaceTemplateObjects"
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

-- What is created is a copy of the template object of its type, and so is much
-- of what the engine makes itself. (No object can be created that is a copy of
-- the templateAudioClip or the templateVideoClip)

constant kMade = "button,field,graphic,scrollbar,player,image,EPS,group"
constant kTemplates = "Stack,Card,Button,Field,Group,Graphic,Scrollbar,Player,Image,EPS,AudioClip,VideoClip"
-- One pixel
constant kPicture = "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg=="

local sFile

on TestSetup
   create invisible stack "TemplateObjectsTest"
end TestSetup

on TestTeardown
   local tTemplate
   repeat for each item tTemplate in kTemplates
      do "reset the template" & tTemplate
   end repeat
   repeat while there is a stack "TemplateObjectsChild"
      delete stack "TemplateObjectsChild"
   end repeat
   if there is a stack "TemplateObjectsTest" then delete stack "TemplateObjectsTest"
   if there is a stack "TemplateObjectsMore" then delete stack "TemplateObjectsMore"
   if sFile is not empty and there is a file sFile then delete file sFile
   put empty into sFile
end TestTeardown

private command __Mark pTemplate, pMark
   do "set the uMark of the template" & pTemplate && "to pMark"
end __Mark

private function __MarkOf pTemplate
   local tMark
   do "put the uMark of the template" & pTemplate && "into tMark"
   return tMark
end __MarkOf

-- Creates one, and returns the mark of what was made
private function __Create pType, pName
   do "create" && pType && "pName"
   return the uMark of it
end __Create

on TestControlsAreCopies
   local tType
   set the defaultStack to "TemplateObjectsTest"
   repeat for each item tType in kMade
      TestAssertIs tType && "before", __Create(tType, "one"), empty
      __Mark tType, "of the" && tType
      TestAssertIs tType && "with a template that was changed", __Create(tType, "two"), "of the" && tType
      TestAssertIs tType && "again", __Create(tType, "three"), "of the" && tType
      do "reset the template" & tType
      TestAssertIs tType && "after the reset", __Create(tType, "four"), empty
   end repeat
end TestControlsAreCopies

on TestTheirPropertiesAreCopied
   set the defaultStack to "TemplateObjectsTest"
   set the style of the templateButton to "checkbox"
   set the rect of the templateButton to 10,20,110,60
   set the lockText of the templateField to true
   set the style of the templateGraphic to "oval"
   set the endValue of the templateScrollbar to 500
   set the looping of the templatePlayer to true
   set the borderWidth of the templateImage to 7
   set the showBorder of the templateGroup to true
   create button "b"
   TestAssertIs "style", the style of button "b", "checkbox"
   TestAssertIs "rect", the rect of button "b", "10,20,110,60"
   create field "f"
   TestAssertIs "lockText", the lockText of field "f", true
   create graphic "g"
   TestAssertIs "graphic's style", the style of graphic "g", "oval"
   create scrollbar "s"
   TestAssertIs "endValue", the endValue of scrollbar "s", 500
   create player "p"
   TestAssertIs "looping", the looping of player "p", true
   create image "i"
   TestAssertIs "borderWidth", the borderWidth of image "i", 7
   create group "r"
   TestAssertIs "showBorder", the showBorder of group "r", true

   -- The template is not the copy
   set the style of button "b" to "menu"
   TestAssertIs "the template's style", the style of the templateButton, "checkbox"
   set the style of the templateButton to "standard"
   TestAssertIs "the copy's style", the style of button "b", "menu"
end TestTheirPropertiesAreCopied

on TestMenusAreCopiesOfTheTemplateButton
   set the defaultStack to "TemplateObjectsTest"
   __Mark "Button", "a menu"
   create group "bar"
   set the menubar of this stack to "bar"
   create menu "One"
   TestAssertIs "the menu", the uMark of it, "a menu"
   TestAssertIs "is a button", word 1 of it, "button"
end TestMenusAreCopiesOfTheTemplateButton

on TestStacksAndCardsAreCopies
   set the defaultStack to "TemplateObjectsTest"
   __Mark "Stack", "a stack"
   __Mark "Card", "a card"
   set the resizable of the templateStack to false
   set the width of the templateStack to 234
   create invisible stack "TemplateObjectsChild"
   TestAssertIs "the stack", the uMark of stack "TemplateObjectsChild", "a stack"
   TestAssertIs "its size", the width of stack "TemplateObjectsChild", 234
   TestAssertIs "whether it is resizable", the resizable of stack "TemplateObjectsChild", false
   TestAssertIs "its first card", the uMark of card 1 of stack "TemplateObjectsChild", "a card"
   create card "second"
   TestAssertIs "a card", the uMark of it, "a card"
   reset the templateCard
   create card "third"
   TestAssertIs "a card after the reset", the uMark of it, empty
   delete stack "TemplateObjectsChild"
   reset the templateStack
   create invisible stack "TemplateObjectsChild"
   TestAssertIs "a stack after the reset", the uMark of stack "TemplateObjectsChild", empty
   TestAssertIs "whether that is resizable", the resizable of stack "TemplateObjectsChild", true
end TestStacksAndCardsAreCopies

on TestWhatTheEngineMakesIsACopy
   set the defaultStack to "TemplateObjectsTest"
   create button "a"
   create button "b"
   __Mark "Group", "a group"
   group button "a" and button "b"
   TestAssertIs "of the group command", the uMark of the owner of button "a", "a group"

   put the tempName & ".png" into sFile
   put base64Decode(kPicture) into url ("binfile:" & sFile)
   __Mark "Image", "an image"
   import paint from file sFile
   TestAssertIs "of the import command", the uMark of the last image, "an image"
   TestAssertIs "with what was in the file", the formattedWidth of the last image, 1
end TestWhatTheEngineMakesIsACopy

on TestResetMakesThemNew
   local tTemplate
   set the defaultStack to "TemplateObjectsTest"
   repeat for each item tTemplate in kTemplates
      __Mark tTemplate, "changed"
      TestAssertIs tTemplate && "changed", __MarkOf(tTemplate), "changed"
   end repeat
   -- one at a time: the others stay as they are
   repeat with i = 1 to the number of items of kTemplates
      do "reset the template" & item i of kTemplates
      repeat with j = 1 to the number of items of kTemplates
         get __MarkOf(item j of kTemplates)
         if j <= i then
            TestAssertIs item j of kTemplates && "after the reset of" && item i of kTemplates, it, empty
         else
            TestAssertIs item j of kTemplates && "before its reset, after that of" && item i of kTemplates, it, "changed"
         end if
      end repeat
   end repeat
end TestResetMakesThemNew

-- In statements that are sent to it, me is still the one that they were sent to
on TestResetByItself
   local tTemplate
   global gTemplateBack
   set the defaultStack to "TemplateObjectsTest"
   repeat for each item tTemplate in kTemplates
      put empty into gTemplateBack
      do "set the name of the template" & tTemplate && "to" && quote & "changed" & quote
      do "send" && quote & "reset the template" & tTemplate & \
            ";global gTemplateBack;put the short name of me into gTemplateBack" & quote && \
            "to the template" & tTemplate
      TestAssertIs tTemplate && "in the message", gTemplateBack, "changed"
      do "put the short name of the template" & tTemplate && "into gTemplateBack"
      TestAssert tTemplate && "after it", gTemplateBack is not "changed"
   end repeat
end TestResetByItself

on TestResetWhenItsScriptIsInserted
   local tWhere, tList
   set the defaultStack to "TemplateObjectsTest"
   repeat for each item tWhere in "front,back"
      do "insert the script of the templateButton into" && tWhere
      put value("the" && tWhere & "Scripts") into tList
      TestAssert tWhere & ": it is in the list", "the templateButton" is among the lines of tList
      reset the templateButton
      put value("the" && tWhere & "Scripts") into tList
      TestAssert tWhere & ": the new one is not", "the templateButton" is not among the lines of tList
      -- (messages go by where it was)
      create button "x"
      TestAssert tWhere & ": messages go on", there is a button "x"
      delete button "x"
   end repeat
end TestResetWhenItsScriptIsInserted

on TestResetWithAMessageOnItsWay
   global gTemplateBack
   set the defaultStack to "TemplateObjectsTest"
   put empty into gTemplateBack
   __Mark "Button", "sent"
   send "global gTemplateBack;put the uMark of me into gTemplateBack" to the templateButton in 5 milliseconds
   wait 20 milliseconds with messages
   TestAssertIs "it gets a message", gTemplateBack, "sent"

   put empty into gTemplateBack
   send "global gTemplateBack;put the uMark of me into gTemplateBack" to the templateButton in 5 milliseconds
   TestAssert "one is on its way", the pendingMessages contains "the templateButton"
   reset the templateButton
   TestAssert "it is gone with the button", not (the pendingMessages contains "the templateButton")
   put "none came" into gTemplateBack
   wait 20 milliseconds with messages
   TestAssertIs "and does not come", gTemplateBack, "none came"
end TestResetWithAMessageOnItsWay

on TestEditTheTemplateGroup
   set the defaultStack to "TemplateObjectsTest"
   start editing the templateGroup
   create button "x"
   stop editing
   create group "one"
   TestAssertIs "what was created is in it", the number of buttons of group "one", 1

   -- What is made new during that has them too
   start editing the templateGroup
   create button "y"
   reset the templateGroup
   stop editing
   create group "two"
   TestAssertIs "after a reset", the number of buttons of group "two", 2
end TestEditTheTemplateGroup

on TestTheTemplateClips
   set the defaultStack to "TemplateObjectsTest"
   set the scale of the templateVideoClip to 2.5
   set the dontRefresh of the templateVideoClip to true
   TestAssertIs "scale", the scale of the templateVideoClip, 2.5
   TestAssertIs "dontRefresh", the dontRefresh of the templateVideoClip, true
   reset the templateVideoClip
   TestAssertIs "scale after the reset", the scale of the templateVideoClip, 1
   TestAssertIs "dontRefresh after the reset", the dontRefresh of the templateVideoClip, false

   set the playLoudness of the templateAudioClip to 40
   TestAssertIs "playLoudness", the playLoudness of the templateAudioClip, 40
   reset the templateAudioClip
   TestAssertIs "playLoudness after the reset", the playLoudness of the templateAudioClip, 100
end TestTheTemplateClips
