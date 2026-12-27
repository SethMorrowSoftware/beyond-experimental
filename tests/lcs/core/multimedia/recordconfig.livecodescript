script "CoreRecordConfig"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2017 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

private function HasQT
    if the platform is not "MacOS" and the platform is not "Win32" then
       return false
    end if
    
    if the qtversion is "0.0" then
       return false
    end if
    
    if the environment is "server" then
       return false
    end if
    
    return true
end HasQT

on TestRecordCompressionTypes
	if HasQT() then
       TestAssert "record compression types not empty", \
          the recordCompressionTypes is not empty
  	end if
  	
  	repeat for each line tCompressionType in the recordCompressionTypes
  		set the recordCompression to tCompressionType
  		TestAssert "set record compression to" && tCompressionType, \
  			the recordCompression is tCompressionType
  	end repeat
end TestRecordCompressionTypes

on TestRecordFormats
	if HasQT() then
	   local tExpectedFormats
	   put "aiff,wave,ulaw,movie" into tExpectedFormats
	   replace comma with return in tExpectedFormats
       TestAssert "QT record compression formats", \
          the recordFormats is tExpectedFormats
  	end if
  	
  	repeat for each line tFormat in the recordFormats
  		set the recordFormat to tFormat
  		TestAssert "set record format to" && tFormat, \
  			the recordFormat is tFormat
  	end repeat
end TestRecordFormats

-- OXT-Beyond: the recordCompression and the recordInput name a codec and a
-- device of QuickTime's by four characters. The engine only keeps them.
on TestRecordCodes
   local tName, tValue, tBefore
   repeat for each item tName in "recordCompression,recordInput"
      do "put the" && tName && "into tBefore"
      if not TestIsInStandalone() then
         if tName is "recordCompression" then
            TestAssertIs "the recordCompression begins as", tBefore, "raw "
         else
            TestAssertIs "the recordInput begins as", tBefore, "dflt"
         end if
      end if
      
      do "set the" && tName && "to" && quote & "ulaw" & quote
      do "put the" && tName && "into tValue"
      TestAssertIs "the" && tName && "is set", tValue, "ulaw"
      
      do "set the" && tName && "to" && quote & "abcdef" & quote
      do "put the" && tName && "into tValue"
      TestAssertIs "the" && tName && "is the first four of more", tValue, "abcd"
      
      -- It is always four characters: the engine put whatever lay in its
      -- memory in the place of those that a shorter text does not have
      local tShort, tRead
      repeat for each item tShort in "ab,,abc,a"
         do "set the" && tName && "to tShort"
         do "put the" && tName && "into tValue"
         put tShort into tRead
         repeat until the length of tRead is 4
            put numToChar(0) after tRead
         end repeat
         TestAssert "the" && tName && "set to" && quote & tShort & quote && "is filled up with zeros", tValue is tRead
      end repeat
      
      do "set the" && tName && "to tBefore"
      do "put the" && tName && "into tValue"
      TestAssertIs "the" && tName && "is set back", tValue, tBefore
   end repeat
end TestRecordCodes

-- OXT-Beyond: only a 32-bit Mac's QuickTime ever recorded, and the recording
-- is false whatever a script sets it to: false stops a recording, and true
-- does nothing
on TestRecordingIsFalse
   TestAssertIs "the recording is false", the recording, false
   set the recording to true
   TestAssertIs "true does not start one", the recording, false
   set the recording to false
   TestAssertIs "false stops none", the recording, false
end TestRecordingIsFalse
