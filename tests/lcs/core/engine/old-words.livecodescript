script "CoreEngineOldWords"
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
Words of older engines, and of HyperCard, that do nothing any more. A stack that still
has them goes on without an error: each has a value, and to set it changes nothing, or
is kept and has no effect.
*/

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

-- Each line: the word, its value, what it is set to, and its value then
private function __Words
   return \
         "multiEffect,false,true,false;" & \
         "bufferMode,millions,2,millions;" & \
         "colorMap,fixed,x,fixed;" & \
         "editMenus,true,false,true;" & \
         "stackFiles,,a,;" & \
         "printTextFont,,Courier,;" & \
         "printTextSize,,20,;" & \
         "printTextStyle,,bold,;" & \
         "printTextHeight,,30,;" & \
         "printTextAlign,,center,;" & \
         "textFont,,Courier,;" & \
         "textSize,,20,;" & \
         "textHeight,,30,"
end __Words

on TestWordsWithoutAnEffect
   local tWord
   set the lineDelimiter to ";"
   repeat for each line tLine in __Words()
      put item 1 of tLine into tWord
      TestAssertIs tWord, value("the" && tWord), item 2 of tLine
      do "set the" && tWord && "to" && quote & item 3 of tLine & quote
      TestAssertIs tWord && "after it is set", value("the" && tWord), item 4 of tLine
   end repeat
end TestWordsWithoutAnEffect

on TestWordsOfTextThatAreRefused
   TestAssertIs "the textAlign", the textAlign, empty
   __AssertRefused "set the textAlign to" && quote & "center" & quote, "EE_PROPERTY_CANTSET", \
         "the textAlign is not set"
end TestWordsOfTextThatAreRefused

on TestSelectedButton
   create invisible stack "OldWords"
   set the defaultStack to "OldWords"
   create button "One"
   create button "Two"
   create button "Three"
   TestAssertIs "no family", the selectedButton of card family 1, empty
   repeat with tButton = 1 to 3
      set the style of button tButton to "radioButton"
      set the family of button tButton to 1
   end repeat
   TestAssertIs "no button is hilited", the selectedButton of card family 1, empty
   set the hilite of button "Two" to true
   TestAssertIs "a button is hilited", the selectedButton of card family 1, "card button 2"
   TestAssertIs "another family", the selectedButton of card family 2, empty
   TestAssertIs "a family of the background", the selectedButton of background family 1, empty
   TestAssertIs "of a card", the selectedButton of card family 1 of card 1 of stack "OldWords", "card button 2"
   TestAssertIs "of a stack", the selectedButton of card family 1 of stack "OldWords", "card button 2"
   __AssertRefused "get the selectedButton of card family 1 of button" && quote & "One" & quote, \
         "EE_SELECTEDBUTTON_BADPARENT", "of a button"
   delete stack "OldWords"
end TestSelectedButton

on TestCompactStack
   create invisible stack "OldWords"
   set the defaultStack to "OldWords"
   create field "Text"
   set the text of field "Text" to "kept"
   compact this stack
   compact stack "OldWords"
   TestAssertIs "what is in the stack", the text of field "Text" of stack "OldWords", "kept"
   delete stack "OldWords"
end TestCompactStack
