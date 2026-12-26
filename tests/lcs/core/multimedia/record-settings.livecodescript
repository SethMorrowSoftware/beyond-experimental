script "CoreMultimediaRecordSettings"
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

-- What a recording has: its recordSampleSize, its recordChannels and its
-- recordRate. A script can ask for anything, and gets the nearest of what a
-- recording can have.

local sSize, sChannels, sRate

on TestSetup
   put the recordSampleSize into sSize
   put the recordChannels into sChannels
   put the recordRate into sRate
end TestSetup

on TestTeardown
   set the recordSampleSize to sSize
   set the recordChannels to sChannels
   set the recordRate to sRate
end TestTeardown

on TestRecordSettingsBegin
   TestAssertIs "the recordSampleSize", the recordSampleSize, 8
   TestAssertIs "the recordChannels", the recordChannels, 1
   TestAssertIs "the recordRate", the recordRate, 22.05
end TestRecordSettingsBegin

on TestRecordSampleSize
   local tPair
   repeat for each word tPair in "16:16 8:8 9:16 0:8 1:8 24:16 65535:16"
      set the recordSampleSize to char 1 to (offset(":", tPair) - 1) of tPair
      TestAssertIs "the recordSampleSize of" && tPair, the recordSampleSize, char (offset(":", tPair) + 1) to -1 of tPair
   end repeat
   TestAssertThrow "the recordSampleSize of more than 16 bits hold", "_SetSampleSize", the long id of me, "EE_PROPERTY_NAN", 65536
   TestAssertIs "the recordSampleSize after that", the recordSampleSize, 16
end TestRecordSampleSize

on _SetSampleSize pValue
   set the recordSampleSize to pValue
end _SetSampleSize

on TestRecordChannels
   local tPair
   repeat for each word tPair in "2:2 1:1 0:1 3:2 65535:2"
      set the recordChannels to char 1 to (offset(":", tPair) - 1) of tPair
      TestAssertIs "the recordChannels of" && tPair, the recordChannels, char (offset(":", tPair) + 1) to -1 of tPair
   end repeat
end TestRecordChannels

on TestRecordRate
   local tPair, tRates
   put "44.1:44.1 0:8 -5:8 8:8 9.5:8 9.6:11.025 11:11.025 11.1:12 12:12 16.5:12 16.6:22.05 22:22.05" into tRates
   put " 22.2:24 24:24 27:24 27.2:32 32:32 38:32 38.1:44.1 46:44.1 46.1:48 48:48 96:48 44100:48" after tRates
   repeat for each word tPair in tRates
      set the recordRate to char 1 to (offset(":", tPair) - 1) of tPair
      TestAssertIs "the recordRate of" && tPair, the recordRate, char (offset(":", tPair) + 1) to -1 of tPair
   end repeat
end TestRecordRate
