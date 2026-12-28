script "oxt_menu_handlers_check"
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

-- The stack of tools/ci/menu_handlers_check.py: the menu of a button is open,
-- and a handler of a key or of the mouse closes the stack, goes to another
-- card or deletes the menu. The engine is still at work on the button then, and
-- up to 0.2.10 it crashed.
--
-- Environment: OXT_MENU_HANDLERS_LOG (the file the lines go to),
-- OXT_MENU_HANDLERS_KIND (pulldown, popup, option; panel for a button whose
-- menu is a stack; command for "popup button" from the mouseDown of another
-- button), OXT_MENU_HANDLERS_MESSAGE (the message) and OXT_MENU_HANDLERS_DEED
-- (what its handler does). On the screen the button's middle is at 160,140
-- and the one of the plain button, in a stack of its own, at 700,140.

local sDone

on startup
   local tKind, tDeed, tItem, tScript
   put $OXT_MENU_HANDLERS_KIND into tKind
   lock messages
   create stack "Panel"
   set the rect of stack "Panel" to 0,0,120,80
   set the defaultStack to "Panel"
   repeat with tItem = 1 to 3
      create button ("Item" && tItem)
      set the style of button ("Item" && tItem) to "transparent"
      set the autoArm of button ("Item" && tItem) to true
      set the rect of button ("Item" && tItem) to 0,tItem * 25 - 23,120,tItem * 25 + 2
   end repeat
   close stack "Panel"
   
   create stack "Other"
   create stack "Handlers"
   set the rect of stack "Handlers" to 100,100,500,400
   set the defaultStack to "Handlers"
   create field "Text"
   set the rect of field "Text" to 10,200,300,280
   create button "Menu"
   set the rect of button "Menu" to 10,20,110,60
   if tKind is "command" then
      create button "Opener"
      set the rect of button "Opener" to 10,20,110,60
      set the traversalOn of button "Opener" to false
      set the script of button "Opener" to "on mouseDown" & return & \
            "popup button" && quote & "Menu" & quote & return & "end mouseDown"
      set the rect of button "Menu" to 200,20,300,60
   end if
   set the style of button "Menu" to "menu"
   if tKind is "panel" then
      set the menuMode of button "Menu" to "pulldown"
      set the menuName of button "Menu" to "Panel"
   else
      if tKind is "command" then set the menuMode of button "Menu" to "popup"
      else set the menuMode of button "Menu" to tKind
      set the text of button "Menu" to "One" & return & "Two" & return & "Three"
   end if
   create card
   go card 1 of stack "Handlers"
   
   create stack "Plain"
   set the rect of stack "Plain" to 600,100,800,300
   set the defaultStack to "Plain"
   create button "Plain"
   set the rect of button "Plain" to 50,20,150,60
   
   -- (The field and the stack get a focusIn too: the keyboard comes to the
   -- button only as its menu opens)
   put "on" && $OXT_MENU_HANDLERS_MESSAGE & return & \
         "if the short name of the target is" && quote & "Menu" & quote && \
         "or not" && ($OXT_MENU_HANDLERS_MESSAGE is "focusIn") && "then send" && \
         quote & "handlersDeed" & quote && "to me" & return & \
         "pass" && $OXT_MENU_HANDLERS_MESSAGE & return & \
         "end" && $OXT_MENU_HANDLERS_MESSAGE & return into tScript
   set the defaultStack to the short name of me
   create button "Front"
   set the script of button "Front" to tScript
   if the result is not empty then logLine "SCRIPT" && the result
   insert script of button "Front" into front
   insert script of me into back
   go stack "Handlers"
   unlock messages
   logLine "WINDOW" && the windowId of stack "Handlers"
   logLine "READY"
end startup

-- What the handler does, once
on handlersDeed
   if sDone then exit handlersDeed
   put true into sDone
   try
      switch $OXT_MENU_HANDLERS_DEED
         case "closes the stack"
            close stack "Handlers"
            break
         case "opens the stack again"
            close stack "Handlers"
            go stack "Handlers"
            break
         case "leaves the card"
            go card 2 of stack "Handlers"
            break
         case "deletes the menu"
            close stack "Panel"
            delete stack "Panel"
            break
         case "deletes another stack"
            delete stack "Other"
            break
      end switch
      logLine "DEED"
   catch tError
      logLine "DEED ERROR" && item 1 of line 1 of tError
   end try
end handlersDeed

-- The menu goes on after another stack is deleted
on menuPick pItem
   logLine "PICK"
   pass menuPick
end menuPick

-- The plain button, which has to hear a click after all that
on mouseUp
   if the short name of the target is "Plain" then \
         logLine "CLICK" && quote & the menuObject & quote
end mouseUp

on logLine pLine
   open file $OXT_MENU_HANDLERS_LOG for append
   write pLine & linefeed to file $OXT_MENU_HANDLERS_LOG
   close file $OXT_MENU_HANDLERS_LOG
end logLine
