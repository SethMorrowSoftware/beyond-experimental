script "OXTStackRectCheck"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- The stacks for tools/ci/stack_rect_check.py (see there), which runs
--
--    <standalone engine> tools/ci/stack-rect-check.livecodescript
--
-- on Linux under Xvfb and a window manager.
-- Environment:
--    OXT_SRC_DIR   a folder: the script appends its lines to log.txt there:
--                  RECT case wanted stack window
--                  OPEN case wanted rect
--                  MAXIMIZED true|false: whether the title bar's clicks did that
--                  ERROR ..., DONE

constant kRect = "220,140,700,520"

-- How often each stack is made and opened: a window manager is as fast as the
-- computer lets it be, and one try can be right by luck
constant kTimes = 8

local sCount

command logLine pText
   put pText & return after URL ("binfile:" & $OXT_SRC_DIR & "/log.txt")
end logLine

on startup
   try
      runCheck
   catch tError
      logLine "ERROR " & line 1 of tError
   end try
   logLine "DONE"
   quit
end startup

-- What the window manager does with a window arrives as events
command settle
   wait 500 milliseconds with messages
end settle

-- The rect of the window of a stack, without its frame, as the screen has it.
-- (xdotool adds the width of the frame to a window's place once too often.)
function windowRect pName
   local tSaid, tValue
   repeat for each line tLine in shell("xwininfo -id" && the windowId of stack pName)
      set the itemDelimiter to ":"
      put word 1 to -1 of item 2 of tLine into tValue[word 1 to -1 of item 1 of tLine]
   end repeat
   put tValue["Absolute upper-left X"], tValue["Absolute upper-left Y"], \
         tValue["Width"], tValue["Height"] into tSaid
   set the itemDelimiter to comma
   repeat for each item tItem in tSaid
      if tItem is not an integer then return "none"
   end repeat
   add item 1 of tSaid to item 3 of tSaid
   add item 2 of tSaid to item 4 of tSaid
   return tSaid
end windowRect

-- Says where a stack is, and whether that is where it should be. A computer
-- that is busy is given some seconds more to come to it.
function isThere pCase, pName, pWanted
   local tRect, tWindow
   repeat with tTry = 1 to 10
      put the rect of stack pName into tRect
      put windowRect(pName) into tWindow
      if tRect is pWanted and tWindow is pWanted then exit repeat
      wait 300 milliseconds with messages
   end repeat
   logLine "RECT" && pCase && pWanted && tRect && tWindow
   return tRect is pWanted and tWindow is pWanted
end isThere

-- A stack that says its rect in its openStack handler
command makeStack
   add 1 to sCount
   create stack ("SRC" & sCount)
   set the script of stack ("SRC" & sCount) to \
         "on openStack" & return & \
         "send" && quote & "saidOpen" && quote & " & quote & the rect of me & quote to stack" && \
         quote & "OXTStackRectCheck" & quote & return & \
         "end openStack"
   return "SRC" & sCount
end makeStack

local sCase

on saidOpen pRect
   logLine "OPEN" && sCase && kRect && pRect
end saidOpen

command dropStack pName
   lock messages
   delete stack pName
   unlock messages
end dropStack

-- A script makes a stack, gives it its size and opens it, all in one go
command makeAndOpen pCase
   local tName
   repeat kTimes times
      put pCase into sCase
      makeStack
      put the result into tName
      set the rect of stack tName to kRect
      switch pCase
         case "made-went"
            go stack tName
            break
         case "made-closed-went"
            close stack tName
            go stack tName
            break
      end switch
      put empty into sCase
      settle
      get isThere(pCase, tName, kRect)
      dropStack tName
      if not it then exit repeat
   end repeat
end makeAndOpen

-- What a script asks of an open stack, all in one go
command change pCase, pName
   local tWanted
   put the rect of stack pName into tWanted
   switch pCase
      case "wider-narrower"
         set the width of stack pName to 600
         set the width of stack pName to 480
         break
      case "taller-shorter"
         set the height of stack pName to 600
         set the height of stack pName to 380
         break
      case "there-and-back"
         set the topLeft of stack pName to 260,200
         set the topLeft of stack pName to item 1 to 2 of tWanted
         break
      case "hidden-shown"
         hide stack pName
         show stack pName
         break
      case "moved-hidden"
         put "260,180,700,560" into tWanted
         hide stack pName
         set the rect of stack pName to tWanted
         show stack pName
         break
      case "closed-opened"
         close stack pName
         go stack pName
         break
      case "larger"
         put "180,150,760,600" into tWanted
         set the rect of stack pName to tWanted
         break
      case "smaller"
         put kRect into tWanted
         set the width of stack pName to 700
         set the rect of stack pName to tWanted
         break
   end switch
   settle
   get isThere(pCase, pName, tWanted)
end change

-- How high the title bar is that the window manager has given a window; 0 when it
-- has none (yet)
function titleHeight pName
   local tSaid
   put shell("xprop -id" && the windowId of stack pName && "_NET_FRAME_EXTENTS") into tSaid
   if "=" is not in tSaid then return 0
   set the itemDelimiter to "="
   put item 2 of tSaid into tSaid
   set the itemDelimiter to comma
   return word 1 of item 3 of tSaid
end titleHeight

-- A person clicks the title bar twice, which maximizes a window and restores it
-- (here xdotool does). Returns whether the window has another size then
function titleClickedTwice pName
   local tRect, tHeight
   put windowRect(pName) into tRect
   put titleHeight(pName) into tHeight
   if tHeight is 0 then return false
   get shell("xdotool mousemove" && item 1 of tRect + 100 && item 2 of tRect - tHeight div 2 && \
         "click --repeat 2 --delay 50 1")
   repeat 40 times
      wait 50 milliseconds with messages
      if windowRect(pName) is not tRect then return true
   end repeat
   return false
end titleClickedTwice

-- A stack is maximized just after it opened, a script gives it another width, and
-- it is restored: it has its size of before again
command maximizeAndRestore
   local tName, tIsMaximized
   makeStack
   put the result into tName
   set the rect of stack tName to kRect
   repeat 40 times
      if titleHeight(tName) is not 0 and windowRect(tName) is kRect then exit repeat
      wait 50 milliseconds with messages
   end repeat
   put titleClickedTwice(tName) into tIsMaximized
   if tIsMaximized then
      set the width of stack tName to 520
      wait 300 milliseconds with messages
      -- (A window manager that is still busy with the window may miss the clicks)
      if not titleClickedTwice(tName) then get titleClickedTwice(tName)
   end if
   logLine "MAXIMIZED" && tIsMaximized
   settle
   get isThere("maximized-restored", tName, kRect)
   dropStack tName
end maximizeAndRestore

-- A script puts a stack where the window manager may not leave it, most of it off
-- the screen, and then there again, twice. The script goes on waiting, and nothing
-- happens meanwhile: the stack knows where its window is all the same. (Asking for
-- the window's rect starts a program, and what comes of that is something that
-- happens: that is done at the end.)
command moveOffTheScreen pName
   local tRect, tWindow
   repeat 3 times
      set the loc of stack pName to item 3 of the screenRect - 6, item 4 of the screenRect - 8
      wait 1500 milliseconds with messages
      put the rect of stack pName & return after tRect
   end repeat
   put windowRect(pName) into tWindow
   repeat for each line tLine in tRect
      logLine "RECT off-the-screen" && tWindow && tLine && tWindow
   end repeat
end moveOffTheScreen

command runCheck
   local tName, tRect
   logLine "INFO platform=" & the platform & " version=" & the version

   makeAndOpen "made"
   makeAndOpen "made-went"
   makeAndOpen "made-closed-went"

   maximizeAndRestore

   makeStack
   put the result into tName
   set the rect of stack tName to kRect
   -- the window manager has long finished with the window
   wait 2500 milliseconds with messages
   get isThere("settled", tName, kRect)
   repeat for each item tCase in "wider-narrower,taller-shorter,there-and-back,hidden-shown,hidden-shown,hidden-shown,moved-hidden,closed-opened,closed-opened,larger,smaller"
      change tCase, tName
   end repeat

   -- A person moves the window (here xdotool does): the stack goes along, and
   -- stays there when it is hidden and shown
   get shell("xdotool windowmove" && the windowId of stack tName && "300 220")
   settle
   put windowRect(tName) into tRect
   get isThere("moved", tName, tRect)
   change "hidden-shown", tName
   change "wider-narrower", tName
   moveOffTheScreen tName
   dropStack tName
end runCheck
