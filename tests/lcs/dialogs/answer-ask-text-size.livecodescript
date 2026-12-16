script "TestAnswerAskTextSize"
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
The text size and colours of the Answer and Ask dialogs
(ide/Toolset/palettes/revanswerdialog.rev and revaskdialog.rev; the patches
answer-dialog-text-size.txt and ask-dialog-text-size.txt in
tools/oxt/ide-stack-patches). Each dialog gave its words the platform's size
every time it opened, so a size a script set on its field was lost on a Mac
and Linux (LittleNemo, openxtalk.org p=27667; richmond62, p=27632), and the
Answer dialog took away every foregroundColor as it opened, so a dialog a
script made white kept the dark appearance's white words (p=27669).

The dialogs are opened as the engine opens them: the dialogData it gives
them, then their preOpenStack and openStack. With no size chosen they must
be drawn as before; with the dialogTextSize of their stack, larger, with
room for the larger words; and closing puts back what they had.
*/

-- Whether the stacks were in memory before the test, which leaves them so
local sFoundAnswer, sFoundAsk

constant kAnswer = "Answer Dialog"
constant kAsk = "Ask Dialog"

on TestSetup
   TestSkipIfNot "ide"
   put there is a stack kAnswer into sFoundAnswer
   put there is a stack kAsk into sFoundAsk
   get the long id of stack (TestGetIDERepositoryPath() & "/Toolset/palettes/revanswerdialog.rev")
   get the long id of stack (TestGetIDERepositoryPath() & "/Toolset/palettes/revaskdialog.rev")
   set the dialogTextSize of stack kAnswer to empty
   set the dialogTextSize of stack kAsk to empty
end TestSetup

on TestTeardown
   set the dialogData to empty
   if sFoundAnswer is not true and there is a stack kAnswer then
      delete stack kAnswer
   end if
   if sFoundAsk is not true and there is a stack kAsk then
      delete stack kAsk
   end if
end TestTeardown

-- The Answer dialog opened as the engine opens it for
-- answer information pPrompt with "Cancel" or "OK" titled "Title".
-- Returns empty, or the error
private function __OpenAnswer pPrompt
   local tData, tError
   put "answer information" & numToChar(0) & "Title" & numToChar(0) & pPrompt & \
         numToChar(0) & "Cancel" & return & "OK" & numToChar(0) & "false" into tData
   set the dialogData to tData
   set the defaultStack to kAnswer
   try
      dispatch "preOpenStack" to card 1 of stack kAnswer
      dispatch "openStack" to card 1 of stack kAnswer
   catch tError
      return tError
   end try
   return empty
end __OpenAnswer

-- The Ask dialog opened as the engine opens it for ask pPrompt with "x"
private function __OpenAsk pPrompt
   local tData, tError
   put "ask plain" & numToChar(0) & "Title" & numToChar(0) & pPrompt & \
         numToChar(0) & "x" & numToChar(0) & "false" into tData
   set the dialogData to tData
   set the defaultStack to kAsk
   try
      dispatch "preOpenStack" to card 1 of stack kAsk
      dispatch "openStack" to card 1 of stack kAsk
   catch tError
      return tError
   end try
   return empty
end __OpenAsk

-- Closes either dialog as its buttons do
private command __Close pStack
   if pStack is kAnswer then
      dispatch "revCleanUpAnswerDialog" to card 1 of stack kAnswer
   else
      dispatch "revCleanUpAskDialog" to card 1 of stack kAsk
   end if
end __Close

-- The rect of each button the Answer dialog shows (those on the card)
private function __ShownButtons pStack
   local tList, tButton
   repeat with tButton = 3 to the number of buttons of card 1 of stack pStack
      if item 1 of the loc of button tButton of card 1 of stack pStack > 0 then
         put tButton & return after tList
      end if
   end repeat
   return line 1 to -1 of tList
end __ShownButtons

on TestAnswerWithNoSizeIsAsBefore
   local tPlatformSize, tButton
   TestAssert "the dialog opens", __OpenAnswer("Something happened") is empty
   -- The platform's own size, as the dialog gave it before (Linux 12, a Mac 13)
   if the platform is "MacOS" then put 13 into tPlatformSize
   else if the platform is "Linux" then put 12 into tPlatformSize
   else put the textSize of field 1 of card 1 of stack kAnswer into tPlatformSize
   TestAssert "the message has the platform's size", \
         the effective textSize of field 1 of card 1 of stack kAnswer is tPlatformSize
   TestAssert "a short message: 400 wide", the width of stack kAnswer is 400
   TestAssert "two buttons are shown", the number of lines of __ShownButtons(kAnswer) is 2
   repeat for each line tButton in __ShownButtons(kAnswer)
      if the platform is "Linux" then
         TestAssert "button" && tButton && "is 20 high, as before", the height of button tButton of card 1 of stack kAnswer is 20
      end if
   end repeat
   -- the message's height and 58, or more for an icon taller than that
   -- (a Mac shows the application's icon: Bug 17001 in the card script)
   if there is a button "Icon" of card 1 of stack kAnswer \
         and the visible of button "Icon" of card 1 of stack kAnswer then
      TestAssert "the height: at least the message's and 58", \
            the height of stack kAnswer >= the formattedHeight of field 1 of card 1 of stack kAnswer + 58
      TestAssert "the height: at least the icon's", \
            the height of stack kAnswer >= the bottom of button "Icon" of card 1 of stack kAnswer
   else
      TestAssert "the height: the message's and 58", \
            the height of stack kAnswer is the formattedHeight of field 1 of card 1 of stack kAnswer + 58
   end if
   __Close kAnswer
end TestAnswerWithNoSizeIsAsBefore

on TestAnswerWithAChosenSize
   local tPlainHeight, tButton, tBottom
   TestAssert "the dialog opens", __OpenAnswer("Something happened") is empty
   put the height of button 3 of card 1 of stack kAnswer into tPlainHeight
   __Close kAnswer

   set the dialogTextSize of stack kAnswer to 24
   TestAssert "the dialog opens with a size", __OpenAnswer("Something happened") is empty
   TestAssert "the message has the size", the effective textSize of field 1 of card 1 of stack kAnswer is 24
   TestAssert "so do the buttons", the effective textSize of button 3 of card 1 of stack kAnswer is 24
   TestAssert "the buttons are taller", the height of button 3 of card 1 of stack kAnswer > tPlainHeight
   TestAssert "the dialog is wider", the width of stack kAnswer > 400
   put the bottom of field 1 of card 1 of stack kAnswer into tBottom
   repeat for each line tButton in __ShownButtons(kAnswer)
      TestAssert "button" && tButton && "is below the message", \
            the top of button tButton of card 1 of stack kAnswer >= tBottom
      TestAssert "button" && tButton && "is inside the dialog", \
            the bottom of button tButton of card 1 of stack kAnswer <= the height of stack kAnswer
   end repeat
   TestAssert "the message has room for its words", \
         the height of field 1 of card 1 of stack kAnswer >= the formattedHeight of field 1 of card 1 of stack kAnswer

   __Close kAnswer
   TestAssert "closing gives the message its size back", \
         the textSize of field 1 of card 1 of stack kAnswer is not 24
   TestAssert "and the stack its own", the textSize of stack kAnswer is not 24

   set the dialogTextSize of stack kAnswer to empty
   TestAssert "the dialog opens with none", __OpenAnswer("Something happened") is empty
   TestAssert "the buttons are as before", the height of button 3 of card 1 of stack kAnswer is tPlainHeight
   TestAssert "and so is the width", the width of stack kAnswer is 400
   __Close kAnswer
end TestAnswerWithAChosenSize

on TestAnswerSizeNotASizeIsNone
   local tPlain, tSize
   TestAssert "the dialog opens", __OpenAnswer("Hello") is empty
   put the effective textSize of field 1 of card 1 of stack kAnswer into tPlain
   __Close kAnswer
   repeat for each item tSize in "huge,0,200,12.5"
      set the dialogTextSize of stack kAnswer to tSize
      TestAssert "the dialog opens with" && tSize, __OpenAnswer("Hello") is empty
      TestAssert "size" && tSize && "is none", the effective textSize of field 1 of card 1 of stack kAnswer is tPlain
      __Close kAnswer
   end repeat
   set the dialogTextSize of stack kAnswer to empty
end TestAnswerSizeNotASizeIsNone

-- A size a script gives the message on its own (on Windows the dialog
-- never set it) is what the message has once the dialog has closed, as
-- after a dialog with no size chosen
on TestAnswerScriptSizeOfTheFieldStays
   local tOwn, tAfterNone
   put the textSize of field 1 of card 1 of stack kAnswer into tOwn
   set the textSize of field 1 of card 1 of stack kAnswer to 17
   TestAssert "the dialog opens", __OpenAnswer("Hello") is empty
   __Close kAnswer
   put the textSize of field 1 of card 1 of stack kAnswer into tAfterNone
   if the platform is "Win32" then
      TestAssert "on Windows the field keeps its own size", tAfterNone is 17
   end if

   set the textSize of field 1 of card 1 of stack kAnswer to 17
   set the dialogTextSize of stack kAnswer to 30
   TestAssert "the dialog opens with a size", __OpenAnswer("Hello") is empty
   __Close kAnswer
   TestAssert "the field has what it has without a size", \
         the textSize of field 1 of card 1 of stack kAnswer is tAfterNone
   set the dialogTextSize of stack kAnswer to empty
   set the textSize of field 1 of card 1 of stack kAnswer to tOwn
end TestAnswerScriptSizeOfTheFieldStays

on TestAnswerColoursWithoutABackgroundGo
   set the backColor of stack kAnswer to empty
   set the foregroundColor of stack kAnswer to "red"
   set the foregroundColor of field 1 of card 1 of stack kAnswer to "red"
   TestAssert "the dialog opens", __OpenAnswer("Hello") is empty
   TestAssert "the stack's text colour is taken away", the foregroundColor of stack kAnswer is empty
   TestAssert "and the message's", the foregroundColor of field 1 of card 1 of stack kAnswer is empty
   __Close kAnswer
end TestAnswerColoursWithoutABackgroundGo

on TestAnswerColoursWithABackgroundStay
   set the backColor of stack kAnswer to "white"
   set the foregroundColor of stack kAnswer to "black"
   set the foregroundColor of field 1 of card 1 of stack kAnswer to "black"
   TestAssert "the dialog opens", __OpenAnswer("Hello") is empty
   TestAssert "the stack's text colour stays", the foregroundColor of stack kAnswer is "black"
   TestAssert "and the message's", the foregroundColor of field 1 of card 1 of stack kAnswer is "black"
   __Close kAnswer
   set the backColor of stack kAnswer to empty
   set the foregroundColor of stack kAnswer to empty
   set the foregroundColor of field 1 of card 1 of stack kAnswer to empty

   set the backColor of card 1 of stack kAnswer to "white"
   set the foregroundColor of field 1 of card 1 of stack kAnswer to "black"
   TestAssert "the dialog opens", __OpenAnswer("Hello") is empty
   TestAssert "a card's background keeps the message's colour", \
         the foregroundColor of field 1 of card 1 of stack kAnswer is "black"
   __Close kAnswer
   set the backColor of card 1 of stack kAnswer to empty
   set the foregroundColor of field 1 of card 1 of stack kAnswer to empty
end TestAnswerColoursWithABackgroundStay

on TestAskWithNoSizeIsAsBefore
   TestAssert "the dialog opens", __OpenAsk("Your name?") is empty
   TestAssert "the buttons have 13", the textSize of button "OK" of card 1 of stack kAsk is 13
   TestAssert "the answer's field is 21 high", the height of field 2 of card 1 of stack kAsk is 21
   TestAssert "a short prompt: 450 wide", the width of stack kAsk is 450
   TestAssert "the height: the prompt's and 88", \
         the height of stack kAsk is the height of field 1 of card 1 of stack kAsk + 88
   __Close kAsk
end TestAskWithNoSizeIsAsBefore

on TestAskWithAChosenSize
   set the dialogTextSize of stack kAsk to 26
   TestAssert "the dialog opens with a size", __OpenAsk("Your name?") is empty
   TestAssert "the prompt has the size", the effective textSize of field 1 of card 1 of stack kAsk is 26
   TestAssert "so does the answer", the effective textSize of field 2 of card 1 of stack kAsk is 26
   TestAssert "and the buttons", the textSize of button "OK" of card 1 of stack kAsk is 26
   TestAssert "the answer's field is taller", the height of field 2 of card 1 of stack kAsk > 21
   TestAssert "the dialog is wider", the width of stack kAsk > 450
   TestAssert "the buttons are below the answer", \
         the top of button "OK" of card 1 of stack kAsk > the bottom of field 2 of card 1 of stack kAsk
   TestAssert "and inside the dialog", the bottom of button "OK" of card 1 of stack kAsk <= the height of stack kAsk
   __Close kAsk
   TestAssert "closing puts the field's height back", the height of field 2 of card 1 of stack kAsk is 21
   TestAssert "and its size", the textSize of field 2 of card 1 of stack kAsk is not 26

   set the dialogTextSize of stack kAsk to empty
   TestAssert "the dialog opens with none", __OpenAsk("Your name?") is empty
   TestAssert "the buttons have 13 again", the textSize of button "OK" of card 1 of stack kAsk is 13
   TestAssert "and the width is 450", the width of stack kAsk is 450
   __Close kAsk
end TestAskWithAChosenSize
