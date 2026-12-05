script "OXTWindowFrameCheck"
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

-- The stacks tools/ci/window_frame_check.py looks at and clicks from
-- outside (Windows): their windows' frames and minimize buttons. It runs
--
--    <standalone engine> tools/ci/window-frame-check.livecodescript
--
-- Environment:
--    OXT_FRAME_LOG   the file to append lines to: WINDOW <name> <windowID>
--                    for each stack, READY when they are all open, an
--                    ICONIFY <name> for each iconifyStack a stack gets,
--                    a CLICK <name> for each mouseUp in its card,
--                    a SUSPEND <name> or RESUME <name> for each
--                    suspendStack and resumeStack, HIDDEN <name>
--                    <visible> for the stack that is never shown, then
--                    DONE
--    OXT_FRAME_GO    a file window_frame_check.py writes when it is
--                    finished with the windows; the script then quits
--
-- Each stack is made invisible, so that it is first seen as it is meant to
-- be, and a stack made that way stays hidden when it is opened: the three
-- that are to be seen are shown as soon as they are opened ("show stack").
-- Until 10 November 2026 they were not, so no window was ever on the
-- screen: no click could reach one (the clicks were reported as skipped),
-- and none was ever the active window.
--
-- Every stack fits a screen of 1024 by 768, the CI runners': the pointer
-- stops at the screen's edge, so a minimize button beyond it cannot be
-- clicked (FrameFaded's was, at x = 1119, until that day).
--
-- The stacks:
--    FramePlain  a stack with a title bar and minimize box, opened as any
--                stack is: the control
--    FrameFaded  opened the way the IDE opens its menubar
--                (revmenubar.livecodescript): at blendLevel 99 with no
--                decorations, moved and sized while it is translucent,
--                given "title,menu,minimize,close" a moment later under
--                lock screen and lock messages, and then set to
--                blendLevel 0. Up to 0.2.7-rc.6.11 the IDE's menubar,
--                opened like this, ignored a click on its minimize button
--                on Windows 11
--    FrameFadedTitled  at blendLevel 99 with its decorations from the
--                start, moved and sized, then set to blendLevel 0
--    FrameHidden opened invisible and never shown: up to the first build
--                of #380 a stack that went back to blendLevel 0 while it
--                was active left Windows to pick the next active window,
--                the stacks were suspended and resumed, and the IDE,
--                answering resumeStack, showed a stack like this one. So
--                no stack may be suspended or resumed when one goes back
--                to blendLevel 0, and this one must stay hidden
--
-- Quits when OXT_FRAME_GO appears, or after 180 seconds.

constant kDecorations = "title,menu,minimize,close"

local sStacks, sStep

-- A point window_frame_check.py records the frames at: logs STEP <n>
-- <label> and the stacks' windowIDs, and waits (up to 10 seconds) for it
-- to write <OXT_FRAME_GO>.<n>
command stepPoint pLabel
   local tLine, tEnd
   add 1 to sStep
   put "STEP" && sStep && pLabel into tLine
   repeat for each line tName in sStacks
      if the windowID of stack tName is an integer then put space & tName & "=" & the windowID of stack tName after tLine
   end repeat
   logLine tLine
   put the milliseconds + 10000 into tEnd
   repeat while the milliseconds < tEnd and there is not a file ($OXT_FRAME_GO & "." & sStep)
      wait 50 milliseconds with messages
   end repeat
end stepPoint

command logLine pText
   put pText & return after URL ("binfile:" & $OXT_FRAME_LOG)
end logLine

-- Called by each stack's iconifyStack handler
command frameCheckIconified pName
   logLine "ICONIFY" && pName
end frameCheckIconified

-- Called by each stack's mouseUp handler: window_frame_check.py clicks
-- into a stack's card first, to find out whether this machine delivers its
-- synthesized clicks at all
command frameCheckClicked pName
   logLine "CLICK" && pName
end frameCheckClicked

-- Called by each stack's suspendStack and resumeStack handlers
command frameCheckFocus pWhat, pName
   logLine pWhat && pName
end frameCheckFocus

private function stackScript
   return "on mouseUp" & return & \
         "   dispatch" && quote & "frameCheckClicked" & quote && "to stack" && quote & "OXTWindowFrameCheck" & quote && "with the short name of me" & return & \
         "end mouseUp" & return & \
         "on iconifyStack" & return & \
         "   dispatch" && quote & "frameCheckIconified" & quote && "to stack" && quote & "OXTWindowFrameCheck" & quote && "with the short name of me" & return & \
         "   pass iconifyStack" & return & \
         "end iconifyStack" & return & \
         "on suspendStack" & return & \
         "   dispatch" && quote & "frameCheckFocus" & quote && "to stack" && quote & "OXTWindowFrameCheck" & quote && "with" && quote & "SUSPEND" & quote & ", the short name of me" & return & \
         "   pass suspendStack" & return & \
         "end suspendStack" & return & \
         "on resumeStack" & return & \
         "   dispatch" && quote & "frameCheckFocus" & quote && "to stack" && quote & "OXTWindowFrameCheck" & quote && "with" && quote & "RESUME" & quote & ", the short name of me" & return & \
         "   pass resumeStack" & return & \
         "end resumeStack"
end stackScript

private command makeStack pName, pRect
   create invisible stack pName
   set the script of stack pName to stackScript()
   set the rect of stack pName to pRect
   set the backgroundColor of stack pName to "#3060A0"
   put pName & return after sStacks
end makeStack

on startup
   logLine "INFO platform=" & the platform & " version=" & the version & " systemVersion=" & the systemVersion
   try
      makeStack "FrameHidden", "700,420,1000,600"
      set the decorations of stack "FrameHidden" to kDecorations
      go invisible stack "FrameHidden"

      makeStack "FramePlain", "80,120,580,320"
      set the decorations of stack "FramePlain" to kDecorations
      go stack "FramePlain"
      show stack "FramePlain"

      -- As revmenubar.livecodescript's preOpenStack, then
      -- mbAdjustWindowSize and mbWindowDecorations, then
      -- home.livecodescript when the IDE has started
      makeStack "FrameFaded", "600,120,900,320"
      set the blendLevel of stack "FrameFaded" to 99
      set the decorations of stack "FrameFaded" to empty
      go stack "FrameFaded"
      show stack "FrameFaded"
      wait 200 milliseconds with messages
      stepPoint "faded-opened"
      set the rect of stack "FrameFaded" to 0,0,400,110
      set the topLeft of stack "FrameFaded" to 600,120
      wait 200 milliseconds with messages
      stepPoint "faded-sized"
      lock screen
      lock messages
      set the decorations of stack "FrameFaded" to kDecorations
      set the top of stack "FrameFaded" to 120
      set the left of stack "FrameFaded" to 600
      unlock messages
      unlock screen
      wait 300 milliseconds with messages
      stepPoint "faded-decorated"
      set the blendLevel of stack "FrameFaded" to 0
      wait 200 milliseconds with messages
      stepPoint "faded-opaque"

      makeStack "FrameFadedTitled", "80,420,580,620"
      set the decorations of stack "FrameFadedTitled" to kDecorations
      set the blendLevel of stack "FrameFadedTitled" to 99
      go stack "FrameFadedTitled"
      show stack "FrameFadedTitled"
      wait 200 milliseconds with messages
      stepPoint "titled-opened"
      set the rect of stack "FrameFadedTitled" to 80,420,640,560
      wait 200 milliseconds with messages
      stepPoint "titled-sized"
      set the blendLevel of stack "FrameFadedTitled" to 0
      wait 200 milliseconds with messages
      stepPoint "titled-opaque"

      wait 500 milliseconds with messages
      logLine "HIDDEN FrameHidden" && the visible of stack "FrameHidden"
      repeat for each line tName in sStacks
         logLine "WINDOW" && tName && the windowID of stack tName
      end repeat
      logLine "READY"
   catch tError
      replace return with " | " in tError
      logLine "ERROR " & tError
   end try

   local tEnd
   put the milliseconds + 180000 into tEnd
   repeat while the milliseconds < tEnd and there is not a file $OXT_FRAME_GO
      wait 100 milliseconds with messages
   end repeat
   logLine "DONE"
   quit 0
end startup
