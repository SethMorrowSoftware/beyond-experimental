script "oxt_field_keys_check"
-- Copyright (C) 2026 OXT-Beyond contributors.
--
-- This file is part of OXT-Beyond.
--
-- OXT-Beyond is free software; you can redistribute it and/or modify it under
-- the terms of the GNU General Public License v3 as published by the Free
-- Software Foundation.
--
-- OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
-- WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
-- FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
-- details.
--
-- You should have received a copy of the GNU General Public License
-- along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

-- The stack of tools/ci/field_keys_check.py: a field in which keys are pressed on
-- the system's keyboard (xdotool), between edits that a script makes. After each
-- the window must show what it shows when all of it is drawn again. And a scrollbar,
-- which the keys must take where they say.
--
-- Environment: OXT_FIELD_KEYS_LOG (the file the lines go to: PASS or FAIL and the
-- name of a check, with what was done to the field when it failed, and END).

constant kText = "The quick brown fox jumps over the lazy dog and runs away from the farm; then it comes back.|Second is short||Fourth after an empty one, with enough words to wrap twice at this width, certainly more than once."
constant kFields = 16
constant kSteps = 16

local sDone, sKeys, sReleased

on startup
   local tError
   try
      -- (the caret must be on the screen or not, but not in between)
      set the blinkRate to 60000
      set the typingRate to 0
      create stack "FieldKeys"
      set the rect of stack "FieldKeys" to 100,100,350,330
      set the defaultStack to "FieldKeys"
      set the backgroundColor of this card to "white"
      go stack "FieldKeys"
      -- (for its rawKeyUp)
      insert the script of me into back
      wait 300 milliseconds with messages

      checkCaret
      checkScrollbar
      checkPasteKeys
      checkTextArrows
      checkLocked
      checkHilitedLine
      checkHiddenLine
      repeat with tField = 1 to kFields
         checkAnything tField
      end repeat
   catch tError
      logLine "FAIL the script runs:" && replaceText(tError, return, "/") && "after:" && whatWasDone()
   end try
   logLine "KEYS" && sKeys
   logLine "END"
   quit
end startup

-- the keys arrive, or nothing below says anything
command checkCaret
   local tChunk
   makeField
   doStep "select before char 5 of field" && quote & "Text" & quote
   pressKey "Right"
   pressKey "shift+End"
   put the selectedChunk into tChunk
   if word 2 of tChunk is 6 and word 4 of tChunk > 10 then
      logLine "PASS the keys move the caret and extend the selection"
   else
      logLine "FAIL the keys move the caret and extend the selection:" && tChunk
   end if
end checkCaret

-- The keys of a scrollbar that has the keyboard. Home is where it begins. It was 0,
-- also when that is its middle or its end. The third item of a range is the size of the
-- thumb where a line and a page are what that made of them, a sixteenth of it and all of
-- it: in a scrollbar that runs backwards the keys went the other way then
command checkScrollbar
   local tRange, tBar, tKey, tWay, tValues, tExpected, tLine, tPage
   repeat for each line tRange in "0,1000" & return & "-100,100" & return & "100,0" & return & "0,100,16" & return & "100,0,16"
      put empty into sDone
      create scrollbar "Bar"
      put the long id of scrollbar "Bar" into tBar
      set the rect of tBar to 10,230,210,250
      set the style of tBar to "scale"
      set the startValue of tBar to item 1 of tRange
      set the endValue of tBar to item 2 of tRange
      if item 3 of tRange is empty then
         put 10 into tLine
         put 20 into tPage
         set the lineIncrement of tBar to tLine
         set the pageIncrement of tBar to tPage
      else
         put item 3 of tRange / 16 into tLine
         put item 3 of tRange into tPage
         set the thumbSize of tBar to tPage
      end if
      set the traversalOn of tBar to true
      doStep "set the thumbPosition of scrollbar" && quote & "Bar" & quote && "to 50"
      focus on tBar
      put empty into tValues
      repeat for each item tKey in "End,Home,Next,Down,Up,Prior"
         pressKey tKey
         put the thumbPosition of tBar & comma after tValues
      end repeat
      if item 2 of tRange > item 1 of tRange then put 1 into tWay
      else put -1 into tWay
      put item 2 of tRange, item 1 of tRange, item 1 of tRange + tPage * tWay, item 1 of tRange + (tPage + tLine) * tWay, \
            item 1 of tRange + tPage * tWay, item 1 of tRange into tExpected
      put "scrollbar from" && item 1 of tRange && "to" && item 2 of tRange & ":" && tValues & return after sDone
      reportCheck "the keys of a scrollbar from" && replaceText(tRange, comma, " to "), tValues is tExpected & comma
      delete tBar
   end repeat
end checkScrollbar

-- the keys that paste do it in the field that has the keyboard, where the caret is
command checkPasteKeys
   local tKey
   repeat for each item tKey in "ctrl+v,shift+Insert"
      makeField
      set the clipboardData["text"] to "pasted"
      doStep "select after char 4 of field" && quote & "Text" & quote
      pressKey tKey
      reportCheck tKey && "pastes where the caret is", char 1 to 15 of field "Text" is "The pastedquick" and \
            the selectedChunk is "char 11 to 10 of field 1" and isDrawn()
   end repeat
end checkPasteKeys

-- with textArrows false the arrow keys are only told
command checkTextArrows
   makeField
   doStep "select after char 4 of field" && quote & "Text" & quote
   doStep "set the textArrows to false"
   pressKey "Right"
   put the selectedChunk & return after sDone
   reportCheck "an arrow key leaves the caret where it is while the textArrows are false", the selectedChunk is "char 5 to 4 of field 1"
   doStep "set the textArrows to true"
   pressKey "Right"
   put the selectedChunk & return after sDone
   reportCheck "and takes it on when they are true again", the selectedChunk is "char 6 to 5 of field 1"
end checkTextArrows

-- a field that is locked while it has the keyboard keeps it, and its text
command checkLocked
   local tText
   makeField
   put field "Text" into tText
   doStep "select after char 4 of field" && quote & "Text" & quote
   reportCheck "a field that is selected in has the keyboard", word 1 of the focusedObject is "field"
   doStep "set the lockText of field" && quote & "Text" & quote && "to true"
   pressKey "x"
   reportCheck "one that is locked meanwhile keeps it, and its text", word 1 of the focusedObject is "field" and field "Text" is tText
   doStep "set the lockText of field" && quote & "Text" & quote && "to false"
   pressKey "x"
   reportCheck "and is typed in again when it is not", field "Text" is not tText
end checkLocked

-- a line of a list that still has its hilite when an edit took the selection from the
-- list (one that has the keyboard, but would not get it again)
command checkHilitedLine
   makeField
   doStep "set the listBehavior of field" && quote & "Text" & quote && "to true"
   doStep "select line 4 of field" && quote & "Text" & quote
   doStep "set the traversalOn of field" && quote & "Text" & quote && "to false"
   doStep "set the spaceAbove of line 2 of field" && quote & "Text" & quote && "to 3"
   pressKey "Prior"
   reportCheck "a hilite goes from the line that had it", isDrawn() and the hilitedLines of field "Text" is 1
end checkHilitedLine

-- a hidden line has no height, so the one after it is where it is
command checkHiddenLine
   makeField
   doStep "set the hidden of line 1 of field" && quote & "Text" & quote && "to true"
   doStep "select before char 5 of field" && quote & "Text" & quote
   pressKey "shift+Right"
   reportCheck "a selection goes on from a hidden line", isDrawn()
end checkHiddenLine

-- edits and keys by chance, but the same in every run
command checkAnything pField
   local tGood
   makeField
   put true into tGood
   repeat with tStep = 1 to kSteps
      -- (what the engine does with chance itself must not change what follows)
      set the randomSeed to pField * 7919 + tStep * 104729
      doStep anyEdit()
      doStep "select after" && anyChar()
      repeat random(3) times
         pressKey anyKey()
      end repeat
      put isDrawn() into tGood
      if not tGood then exit repeat
   end repeat
   reportCheck "edits and keys, field" && pField, tGood
end checkAnything

command makeField
   put empty into sDone
   if there is a field "Text" then delete field "Text"
   create field "Text"
   set the rect of field "Text" to 10,10,210,210
   set the dontWrap of field "Text" to false
   set the fixedLineHeight of field "Text" to false
   set the textFont of field "Text" to "Liberation Sans"
   set the textSize of field "Text" to 12
   set the text of field "Text" to replaceText(kText, "\|", return)
end makeField

command doStep pStatement
   put pStatement & return after sDone
   do pStatement
end doStep

-- a key has done what it does when the engine has seen it released
command pressKey pKey
   local tKeys, tEnd
   put "press" && pKey & return after sDone
   put the number of items of replaceText(pKey, "\+", comma) into tKeys
   put 0 into sReleased
   get shell("xdotool key" && pKey)
   put the milliseconds + 2000 into tEnd
   repeat until sReleased >= tKeys or the milliseconds > tEnd
      wait 2 milliseconds with messages
   end repeat
   if sReleased < tKeys then throw "the key" && pKey && "did not arrive"
   add 1 to sKeys
end pressKey

on rawKeyUp
   add 1 to sReleased
   pass rawKeyUp
end rawKeyUp

function whatWasDone
   return replaceText(sDone, return, "; ")
end whatWasDone

function isDrawn
   local tShown
   put screenOf() into tShown
   lock screen
   set the backgroundColor of this card to "255,255,254"
   set the backgroundColor of this card to "white"
   unlock screen
   return looksTheSame(screenOf(), tShown)
end isDrawn

function screenOf
   local tImage, tPicture
   wait 0 milliseconds with messages
   import snapshot from rect (globalLoc("0,0"), globalLoc("240,220"))
   put it into tImage
   put the imageData of tImage into tPicture
   delete tImage
   return tPicture
end screenOf

-- (a colour can be rounded otherwise when a part is drawn, by a step of 255)
function looksTheSame pOne, pOther
   if pOne is pOther then return true
   if the length of pOne is not the length of pOther then return false
   repeat with tByte = 1 to the length of pOne
      if byte tByte of pOne is byte tByte of pOther then next repeat
      if abs(byteToNum(byte tByte of pOne) - byteToNum(byte tByte of pOther)) > 2 then return false
   end repeat
   return true
end looksTheSame

function anyChar
   return "char" && random(max(1, the number of chars of field "Text")) && "of field" && quote & "Text" & quote
end anyChar

function anyChars
   local tFrom
   put random(max(1, the number of chars of field "Text")) into tFrom
   return "char" && tFrom && "to" && tFrom + random(20) && "of field" && quote & "Text" & quote
end anyChars

function anyLine
   return "line" && random(max(1, the number of lines of field "Text")) && "of field" && quote & "Text" & quote
end anyLine

function anyKey
   return any item of ",,shift+" & any item of "Left,Right,Up,Down,Home,End,Prior,Next,Up,Down,Return,BackSpace,Delete,a,space"
end anyKey

function anyEdit
   switch random(18)
      case 1
         return "put" && quote & any item of "word ,several words more , ,x" & quote && any item of "before,after" && anyChar()
      case 2
         if the number of chars of field "Text" < 40 then return "put" && quote & replaceText(kText, "\|", tab) & quote && "after" && anyLine()
         return "delete" && anyChars()
      case 3
         return "set the textStyle of" && anyChars() && "to" && quote & any item of "bold,italic,underline,box,plain" & quote
      case 4
         return "set the textSize of" && anyChars() && "to" && any item of "9,12,18,30"
      case 5
         return "set the textShift of" && anyChars() && "to" && any item of "-6,0,4"
      case 6
         return "set the hidden of" && anyLine() && "to" && any item of "true,false"
      case 7
         return "set the listBehavior of field" && quote & "Text" & quote && "to" && any item of "true,false,false"
      case 8
         return "set the hilitedLines of field" && quote & "Text" & quote && "to" && random(4)
      case 9
         return "set the" && any item of "spaceAbove,spaceBelow,leftIndent,firstIndent,borderWidth,padding" && \
               "of" && anyLine() && "to" && any item of "0,3,12"
      case 10
         return "set the textAlign of" && anyLine() && "to" && quote & any item of "left,center,right,justify" & quote
      case 11
         return "set the listStyle of" && anyLine() && "to" && quote & any item of "disc,decimal,circle" & quote
      case 12
         return "set the" && any item of "hGrid,vGrid" && "of field" && quote & "Text" & quote && "to" && any item of "true,false"
      case 13
         return "set the" && any item of "vScrollbar,hScrollbar,dontWrap,autoTab" && "of field" && quote & "Text" & quote && \
               "to" && any item of "true,false"
      case 14
         return "set the fixedLineHeight of field" && quote & "Text" & quote && "to" && any item of "true,false"
      case 15
         return "set the backgroundColor of" && anyLine() && "to" && quote & any item of "yellow,lightblue," & quote
      case 16
         return "put" && quote & quote && "& return into" && anyChar()
      case 17
         return "set the tabStops of" && anyLine() && "to" && quote & any item of "40,120," & quote
      case 18
         return "set the height of field" && quote & "Text" & quote && "to" && 60 + random(140)
   end switch
end anyEdit

command reportCheck pName, pGood
   if pGood then
      logLine "PASS" && pName
   else
      logLine "FAIL" && pName & ":" && whatWasDone()
   end if
end reportCheck

command logLine pLine
   open file $OXT_FIELD_KEYS_LOG for append
   write pLine & linefeed to file $OXT_FIELD_KEYS_LOG
   close file $OXT_FIELD_KEYS_LOG
end logLine
