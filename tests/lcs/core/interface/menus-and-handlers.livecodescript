script "CoreInterfaceMenusAndHandlers"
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

-- What a handler does while a menu is open. It can close the stack of the
-- menu's button, leave its card, and close or delete the menu, which can be a
-- stack of the script's own. The menu closes then, the engine goes on, and the
-- next menu opens as ever. (The engine went on with the menu that was gone. It
-- crashed, or was left as if a menu were open for good: no stack got the mouse
-- or a key any more.)
--
-- "Menu handlers" has two cards, and on the first the button "Pop" with a menu
-- of three items. "Menu handlers menu" is the menu that is a stack. The
-- handlers are those of a button of "Menu handlers front": it is in the front
-- scripts, so that they can delete any of the others.

constant kStack = "Menu handlers"
constant kMenu = "Menu handlers menu"
constant kFront = "Menu handlers front"

global gMenuHandlersLog

local sTypingRate

on TestSetup
   TestSkipIfNot "ui"
   -- (There the mouse of these commands is not in the stack)
   TestSkipIf "platform", "HTML5"
   put empty into gMenuHandlersLog
   put the typingRate into sTypingRate
   set the typingRate to 0
   lock messages
   create stack kFront
   set the rect of stack kFront to 0,0,100,50
   set the defaultStack to kFront
   create button "Front"
   insert script of button "Front" of stack kFront into front
   unlock messages
end TestSetup

on TestTeardown
   local tName
   if sTypingRate is not empty then set the typingRate to sTypingRate
   lock messages
   if there is a stack kFront then remove script of button "Front" of stack kFront from front
   repeat for each item tName in kStack & comma & kMenu & comma & kFront
      if there is a stack tName then delete stack tName
   end repeat
   unlock messages
end TestTeardown

-- What the handler of pMessage does, the first time that it comes
private command _Handle pMessage, pDeed
   local tScript
   put empty into gMenuHandlersLog
   if pMessage is not empty then
      put "local sDone" & return & "global gMenuHandlersLog" & return & \
            "on" && pMessage & return & \
            "if sDone then pass" && pMessage & return & \
            "put true into sDone" & return & \
            "put the short name of the target into gMenuHandlersLog" & return & \
            _Deed(pDeed) & return & \
            "pass" && pMessage & return & \
            "end" && pMessage into tScript
   end if
   set the script of button "Front" of stack kFront to tScript
   if the result is not empty then throw the result
end _Handle

private function _Deed pDeed
   local tStack, tMenu
   put "stack" && quote & kStack & quote into tStack
   put "stack" && quote & kMenu & quote into tMenu
   switch pDeed
      case "closes the stack"
         return "close" && tStack
      case "opens the stack again"
         return "close" && tStack & return & "go" && tStack
      case "leaves the card"
         return "go card 2 of" && tStack
      case "leaves the card and comes back"
         return "go card 2 of" && tStack & return & "go card 1 of" && tStack
      case "closes the menu"
         return "close" && tMenu
      case "deletes the menu"
         return "close" && tMenu & return & "delete" && tMenu
   end switch
   throw "no such deed:" && pDeed
end _Deed

-- The stack that can be the menu
private command _MakeMenu
   local tItem, tName
   lock messages
   create stack kMenu
   set the defaultStack to kMenu
   set the rect of stack kMenu to 400,300,500,380
   repeat with tItem = 1 to 3
      put "item" & tItem into tName
      create button tName
      set the style of button tName to "opaque"
      set the autoArm of button tName to true
      set the rect of button tName to 0,(tItem - 1) * 20,100,tItem * 20
      set the label of button tName to "Item" && tItem
   end repeat
   close stack kMenu
   unlock messages
end _MakeMenu

-- Both stacks anew. pMode is the menuMode of the button, and pMenu its text or
-- "stack": its menu is a stack then. Or pMode is the command by which its
-- mouseDown opens the stack: "popup stack". With "popup button" the mouseDown of
-- another button opens the menu of "Pop"
private command _Make pMode, pMenu
   lock messages
   if there is a stack kStack then delete stack kStack
   if there is a stack kMenu then delete stack kMenu
   _MakeMenu
   lock messages
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 20,300,320,500
   create button "Pop"
   set the rect of button "Pop" to 20,20,120,60
   if pMode is "popup button" then
      create button "Opener"
      set the rect of button "Opener" to the rect of button "Pop"
      set the traversalOn of button "Opener" to false
      set the script of button "Opener" to "on mouseDown" & return & \
            "popup button" && quote & "Pop" & quote & return & "end mouseDown"
      set the rect of button "Pop" to 200,20,280,60
      put "popup" into pMode
   end if
   if pMode ends with " stack" then
      set the script of button "Pop" to "on mouseDown" & return & \
            pMode && quote & kMenu & quote & return & "end mouseDown"
   else
      set the style of button "Pop" to "menu"
      set the menuMode of button "Pop" to pMode
      if pMenu is "stack" then set the menuName of button "Pop" to kMenu
      else set the text of button "Pop" to pMenu
   end if
   create card
   go card 1 of stack kStack
   unlock messages
   set the defaultStack to kStack
end _Make

private function _Text
   return "First" & return & "Second" & return & "Third"
end _Text

private function _Pop
   return "button" && quote & "Pop" & quote
end _Pop

-- The stack with its first card, and the menu of its button
private command _Open pWhat
   lock messages
   go card 1 of stack kStack
   unlock messages
   set the defaultStack to kStack
   click at 60,40
   TestAssertIs pWhat & ": the menu opens", the menuObject, _Pop()
   set the defaultStack to kStack
end _Open

private command _TestTheMenuIsClosed pWhat
   TestAssert pWhat & ": the message came", gMenuHandlersLog is not empty
   TestAssertIs pWhat & ": no menu is open", the menuObject, empty
end _TestTheMenuIsClosed

-- A key while the menu is open, and a handler of its messages. Each time the
-- menu has to open again, and so it does after the last one.
on TestAKeyWhoseHandlerClosesTheStack
   _TestKeys "closes the stack,opens the stack again"
end TestAKeyWhoseHandlerClosesTheStack

on TestAKeyWhoseHandlerLeavesTheCard
   _TestKeys "leaves the card,leaves the card and comes back"
end TestAKeyWhoseHandlerLeavesTheCard

private command _TestKeys pDeeds
   local tModes, tMode, tKey, tMessage, tDeed, tWhat, tCase
   put "pulldown,popup,option" into tModes
   -- (A phone has a list of its own for an option menu, and waits until the user picks)
   if the platform is among the items of "android,iphone" then put "pulldown,popup" into tModes
   repeat for each item tMode in tModes
      _Make tMode, "First" & return & "Second" & return & "Third"
      repeat for each line tKey in _Keys()
         repeat for each item tMessage in item 3 to -1 of tKey
            repeat for each item tDeed in pDeeds
               add 1 to tCase
               if not TestTakesCase(tCase, 5) then
                  next repeat
               end if
               put tMode & "," && tMessage && "of" && item 1 of tKey && tDeed into tWhat
               _Handle empty
               _Open tWhat
               _Handle tMessage, tDeed
               type numToChar(item 2 of tKey)
               _TestTheMenuIsClosed tWhat
            end repeat
         end repeat
      end repeat
      _Handle empty
      _Open tMode & ", at the end"
      type numToChar(27)
      TestAssertIs tMode & ", at the end: it closes", the menuObject, empty
   end repeat
end _TestKeys

-- Name, code and messages
private function _Keys
   return "a letter,97,rawKeyDown,keyDown,rawKeyUp" & return & \
         "return,13,returnKey" & return & \
         "escape,27,escapeKey" & return & \
         "tab,9,tabKey"
end _Keys

-- The menu is a stack, and a handler of the messages that open it does it
on TestAHandlerWhileAStackOpensAsTheMenu
   local tMode, tMessage, tDeed, tWhat
   repeat for each item tMode in "pulldown,popup"
      repeat for each item tMessage in "preOpenStack,openStack,openCard,focusIn"
         repeat for each item tDeed in "closes the stack,opens the stack again,leaves the card,deletes the menu"
            put tMode & "," && tMessage && tDeed into tWhat
            _Make tMode, "stack"
            _Handle tMessage, tDeed
            click at 60,40
            _TestTheMenuIsClosed tWhat
            TestAssert tWhat & ": the stack of the menu is closed", kMenu is not among the lines of the openStacks
         end repeat
      end repeat
      _TestTheNextOne tMode, "stack"
   end repeat
end TestAHandlerWhileAStackOpensAsTheMenu

-- An item of it is clicked
on TestAHandlerWhileAStackThatIsTheMenuIsClicked
   local tMode, tMessage, tDeed, tWhat
   repeat for each item tMode in "pulldown,popup"
      repeat for each item tMessage in "mouseUp,suspendStack,closeStack"
         repeat for each item tDeed in "closes the stack,opens the stack again,leaves the card,closes the menu,deletes the menu"
            put tMode & "," && tMessage && tDeed into tWhat
            _TestAClickOnAnItem tWhat, tMode, "stack", tMessage, tDeed
         end repeat
      end repeat
      _TestTheNextOne tMode, "stack"
   end repeat
end TestAHandlerWhileAStackThatIsTheMenuIsClicked

-- The commands that open a stack as a menu
on TestAHandlerWhileAStackThatACommandOpenedIsClicked
   local tMode, tMessage, tDeed, tWhat
   repeat for each item tMode in "popup stack,pulldown stack,option stack"
      repeat for each item tMessage in "closeCard,closeStack"
         repeat for each item tDeed in "closes the stack,leaves the card,closes the menu,deletes the menu"
            put tMode & "," && tMessage && tDeed into tWhat
            _TestAClickOnAnItem tWhat, tMode, "stack", tMessage, tDeed
         end repeat
      end repeat
      _TestTheNextOne tMode, "stack"
   end repeat
end TestAHandlerWhileAStackThatACommandOpenedIsClicked

-- A stack that is deleted while it is open as a menu, and not by a handler of
-- what is clicked. (Its button had a menu until the next click, which it lost.
-- When that did not come, no stack could be opened as a menu any more)
on TestAStackThatIsDeletedWhileItIsOpenAsAMenu
   local tMode, tHow
   repeat for each item tMode in "popup stack,pulldown stack,option stack"
      repeat for each item tHow in "at once,after it was closed"
         _Handle empty
         _Make tMode, "stack"
         click at 60,40
         TestAssertIs tMode & "," && tHow & ": the menu opens", the menuObject, _Pop()
         if tHow is "after it was closed" then close stack kMenu
         delete stack kMenu
         TestAssertIs tMode & "," && tHow & ": no menu is open", the menuObject, empty
         _MakeMenu
         set the defaultStack to kStack
         click at 200,150
         click at 60,40
         TestAssertIs tMode & "," && tHow & ": the next one opens", the menuObject, _Pop()
         TestAssert tMode & "," && tHow & ": its stack is open", kMenu is among the lines of the openStacks
         set the defaultStack to kStack
         type numToChar(27)
         TestAssertIs tMode & "," && tHow & ": it closes", the menuObject, empty
      end repeat
   end repeat
end TestAStackThatIsDeletedWhileItIsOpenAsAMenu

-- The menu of a button that the mouseDown of another one opens
on TestAHandlerWhileACommandOpensAPopupMenu
   local tDeed, tWhat
   _Make "popup button", "First" & return & "Second" & return & "Third"
   repeat for each item tDeed in "closes the stack,opens the stack again,leaves the card,leaves the card and comes back"
      put "focusIn" && tDeed into tWhat
      lock messages
      go card 1 of stack kStack
      set the defaultStack to kStack
      focus on nothing
      unlock messages
      _Handle "focusIn", tDeed
      click at 60,40
      TestAssert tWhat & ": the message came", gMenuHandlersLog is not empty
      -- (On its card again, the button opens its menu)
      if tDeed is "leaves the card and comes back" then
         TestAssertIs tWhat & ": the menu opens", the menuObject, _Pop()
         set the defaultStack to kStack
         -- (On a phone it stays open after a click of a script that is elsewhere, and a
         -- key goes to what has the focus, which is no control on a card that was left)
         if the platform is among the items of "android,iphone" then
            focus on button "Pop"
            type numToChar(27)
         else
            click at 280,180
         end if
      end if
      TestAssertIs tWhat & ": no menu is open", the menuObject, empty
      
      put "rawKeyDown" && tDeed into tWhat
      _Handle empty
      _Open tWhat
      _Handle "rawKeyDown", tDeed
      type "a"
      _TestTheMenuIsClosed tWhat
   end repeat
   _TestTheNextOne "popup button", "First" & return & "Second"
end TestAHandlerWhileACommandOpensAPopupMenu

private command _TestAClickOnAnItem pWhat, pMode, pMenu, pMessage, pDeed
   _Handle empty
   _Make pMode, pMenu
   click at 60,40
   TestAssertIs pWhat & ": the menu opens", the menuObject, _Pop()
   _Handle pMessage, pDeed
   set the defaultStack to kMenu
   click at 50,30
   _TestTheMenuIsClosed pWhat
   TestAssert pWhat & ": the stack of the menu is closed", kMenu is not among the lines of the openStacks
end _TestAClickOnAnItem

private command _TestTheNextOne pMode, pMenu
   _Handle empty
   _Make pMode, pMenu
   _Open pMode & ", the next one"
   type numToChar(27)
   TestAssertIs pMode & ", the next one: it closes", the menuObject, empty
end _TestTheNextOne
