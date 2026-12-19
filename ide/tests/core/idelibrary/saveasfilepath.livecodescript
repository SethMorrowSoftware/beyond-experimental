script "IDESaveAsFilePath"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: the extension File > Save As gives a stack's file outside
-- macOS (revIDESaveAsFilePath). OpenXTalk Lite 0.91 took only .rev,
-- .oxtstack and .livecodescript as an extension, so "x.livecode" was saved
-- as "x.livecode.oxtstack", and a script only stack named without one got
-- ".oxtstackscript". LiveCode Community took .livecode as it was and gave a
-- script only stack .livecodescript.

on TestAStackKeepsTheExtensionItWasGiven
   repeat for each item tPlatform in "Win32,Linux"
      repeat for each item tExtension in ".oxtstack,.livecode,.rev"
         TestAssert tPlatform && tExtension, \
               revIDESaveAsFilePath("/s/x" & tExtension, false, tPlatform) is "/s/x" & tExtension
      end repeat
      repeat for each item tExtension in ".livecodescript,.oxtscript"
         TestAssert tPlatform && "script only" && tExtension, \
               revIDESaveAsFilePath("/s/x" & tExtension, true, tPlatform) is "/s/x" & tExtension
      end repeat
   end repeat
end TestAStackKeepsTheExtensionItWasGiven

on TestAStackWithoutOneGetsOne
   repeat for each item tPlatform in "Win32,Linux"
      TestAssert tPlatform && "stack", revIDESaveAsFilePath("/s/x", false, tPlatform) is "/s/x.oxtstack"
      TestAssert tPlatform && "script only stack", \
            revIDESaveAsFilePath("/s/x", true, tPlatform) is "/s/x.livecodescript"
   end repeat
end TestAStackWithoutOneGetsOne

on TestMacOSAddsItsOwn
   TestAssert "macOS: the path the dialog answered", revIDESaveAsFilePath("/s/x", false, "MacOS") is "/s/x"
   TestAssert "a cancelled dialog stays empty", revIDESaveAsFilePath(empty, false, "Linux") is empty
end TestMacOSAddsItsOwn
