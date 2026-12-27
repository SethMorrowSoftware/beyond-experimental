script "CoreFilesFileSettings"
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

-- What scripts can ask of the settings for files: the fileType, the
-- stackFileType and the serialControlString. (What a file on a Mac then has is
-- in mac-resources.livecodescript.)

local sFolder, sFileType, sStackFileType, sSerialControl

on TestSetup
   put the fileType into sFileType
   put the stackFileType into sStackFileType
   put the serialControlString into sSerialControl
end TestSetup

on TestTeardown
   set the fileType to sFileType
   set the stackFileType to sStackFileType
   set the serialControlString to sSerialControl
end TestTeardown

on TestFileSettingsBegin
   TestAssertIs "the fileType", the fileType, "ttxtTEXT"
   TestAssertIs "the serialControlString", the serialControlString, "baud=9600 parity=N data=8 stop=1"
   -- (an engine whose own file's name begins with "rev" has "MCRDMSTK")
   TestAssertIs "the stackFileType", the stackFileType, "RevoRSTK"
end TestFileSettingsBegin

on TestFileSettingsAreKept
   local tValue
   repeat for each item tValue in "ABCDefgh,ABCD,a longer text than eight,,été"
      set the fileType to tValue
      TestAssertIs "the fileType set to" && quote & tValue & quote, the fileType, tValue
      set the stackFileType to tValue
      TestAssertIs "the stackFileType set to" && quote & tValue & quote, the stackFileType, tValue
      set the serialControlString to tValue
      TestAssertIs "the serialControlString set to" && quote & tValue & quote, the serialControlString, tValue
   end repeat
   
   -- none of them is another's
   set the fileType to "one"
   set the stackFileType to "two"
   set the serialControlString to "three"
   TestAssertIs "the three of them", the fileType && the stackFileType && the serialControlString, "one two three"
end TestFileSettingsAreKept

-- A stack's file is made with the stackFileType. Scripts still have the fileType
-- that they set, whether or not the stack could be saved.
on TestFileTypeAfterASave
   local tStack
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
   put "FileSettingsStack" into tStack
   create invisible stack tStack
   set the fileType to "OXTbDATA"
   set the stackFileType to "OXTbSTAK"
   
   save stack tStack as (sFolder & "/one.livecode")
   TestAssertIs "the save", the result, empty
   TestAssertIs "the fileType after a save", the fileType, "OXTbDATA"
   TestAssertIs "the stackFileType after a save", the stackFileType, "OXTbSTAK"
   
   -- (over a file that is there: the old one is moved aside first)
   save stack tStack as (sFolder & "/one.livecode")
   TestAssertIs "the save again", the result, empty
   TestAssertIs "the fileType after a save again", the fileType, "OXTbDATA"
   
   save stack tStack as (sFolder & "/none/one.livecode")
   TestAssertIs "a save that fails", the result, "can't open stack file"
   TestAssertIs "the fileType after a save that fails", the fileType, "OXTbDATA"
   TestAssertIs "the stackFileType after a save that fails", the stackFileType, "OXTbSTAK"
   
   delete stack tStack
end TestFileTypeAfterASave
