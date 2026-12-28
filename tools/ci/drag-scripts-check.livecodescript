script "oxt_drag_scripts_check"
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

-- The second stack of tools/ci/drag_drop_check.py: one drag, in the middle of
-- which a handler deletes, closes or empties what is dragged or what it is
-- over.
--
-- Environment: OXT_DRAG_LOG (the file the lines go to), OXT_DRAG_ON (a
-- message) and OXT_DRAG_DO (what its handler does, the first time that the
-- message comes). The stack "Drags" is 400 by 300, at 100,100. Button "Source"
-- is dragged and button "Takes" takes it, their middles at 60,40 and 160,40.
-- Field "one" is at 20,100,180,160 and field "two" at 200,100,380,160; the
-- first two words of field "one" are selected, and the engine itself drags
-- them and drops them in fields.
--
-- The lines: READY; DONE when that handler has done it; and once there is a
-- file OXT_DRAG_LOG with .ask after its name, LEFT and the text of the fields
-- with | between them (- for one that is not there).

local sDone

on startup
   insert the script of me into back
   create stack "Drags"
   set the rect of stack "Drags" to 100, 100, 500, 400
   set the defaultStack to "Drags"
   dragsButton "Source", "60,40"
   dragsButton "Takes", "160,40"
   dragsField "one", "20,100,180,160", "one two three"
   dragsField "two", "200,100,380,160", "alpha beta"
   go stack "Drags"
   wait 150 milliseconds with messages
   focus on field "one"
   select word 1 to 2 of field "one"
   put false into sDone
   logLine "READY"
   send "lookForAsk" to me in 20 milliseconds
end startup

private command dragsButton pName, pLoc
   create button pName
   set the rect of button pName to 0, 0, 80, 40
   set the loc of button pName to pLoc
end dragsButton

private command dragsField pName, pRect, pText
   create field pName
   set the rect of field pName to pRect
   set the text of field pName to pText
end dragsField

on lookForAsk
   if there is a file ($OXT_DRAG_LOG & ".ask") then
      logLine "LEFT" && textOf("one") & "|" & textOf("two")
      quit
      exit lookForAsk
   end if
   send "lookForAsk" to me in 20 milliseconds
end lookForAsk

private function textOf pName
   if there is a stack "Drags" and there is a field pName of stack "Drags" then
      return the text of field pName of stack "Drags"
   end if
   return "-"
end textOf

-- Does what the check asks for in this message
private command doIt pMessage
   if sDone is not false or pMessage is not $OXT_DRAG_ON then exit doIt
   put true into sDone
   do $OXT_DRAG_DO
   logLine "DONE"
end doIt

on dragStart
   if the short name of the target is "Source" then
      set the dragData["text"] to "words"
      set the allowableDragActions to "copy,move"
      doIt "dragStart"
      exit dragStart
   end if
   pass dragStart
end dragStart

on dragEnter
   if the short name of the target is "Takes" then set the dragAction to "copy"
   doIt "dragEnter"
   pass dragEnter
end dragEnter

on dragMove
   doIt "dragMove"
   pass dragMove
end dragMove

on dragLeave
   doIt "dragLeave"
   pass dragLeave
end dragLeave

on dragDrop
   doIt "dragDrop"
   pass dragDrop
end dragDrop

on dragEnd
   doIt "dragEnd"
   pass dragEnd
end dragEnd

on mouseLeave
   doIt "mouseLeave"
   pass mouseLeave
end mouseLeave

on mouseRelease
   doIt "mouseRelease"
   pass mouseRelease
end mouseRelease

on exitField
   doIt "exitField"
   pass exitField
end exitField

on textChanged
   doIt "textChanged"
   pass textChanged
end textChanged

on logLine pLine
   open file $OXT_DRAG_LOG for "UTF-8" append
   write pLine & linefeed to file $OXT_DRAG_LOG
   close file $OXT_DRAG_LOG
end logLine
