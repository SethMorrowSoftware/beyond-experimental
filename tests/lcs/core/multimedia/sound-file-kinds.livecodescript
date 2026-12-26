script "CoreMultimediaSoundFileKinds"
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

/*
What an audioClip takes from a sound file: from a whole one of each kind that
the engine knows (WAV, AIFF, AU, and any other file as plain samples), from one
that is cut off, and from one that says of itself what cannot be.

The engine believed all that a file said. A chunk longer than the file, or a
file that ended early, ended the engine, had it look for ever, or gave a clip
with whatever came after the file in memory. (sound-files asks how a clip is
played and kept.)
*/

constant kStack = "Sound file kinds"
constant kSamples = "0123456789"

global gSoundFileKindsHeard

on TestSetup
   put empty into gSoundFileKindsHeard
   create invisible stack kStack
end TestSetup

on TestTeardown
   if there is a stack kStack then
      lock messages
      play stop
      delete stack kStack
      unlock messages
   end if
end TestTeardown

-- A chunk of a WAV file, and of an AIFF file. pLength is what it says of its
-- length, when that is not what it has. One of an odd length has a byte more
private function _WavChunk pName, pData, pLength
   if pLength is empty then put the number of bytes in pData into pLength
   return binaryEncode("a4I", pName, pLength) & pData & _Padding(pData)
end _WavChunk

private function _AiffChunk pName, pData, pLength
   if pLength is empty then put the number of bytes in pData into pLength
   return binaryEncode("a4M", pName, pLength) & pData & _Padding(pData)
end _AiffChunk

private function _Padding pData
   if the number of bytes in pData mod 2 is 1 then return numToByte(0)
   return empty
end _Padding

private function _Wav pChunks
   return _WavChunk("RIFF", "WAVE" & pChunks)
end _Wav

private function _WavFormat pChannels, pBits, pRate
   local tFrame
   put pChannels * pBits div 8 into tFrame
   return _WavChunk("fmt ", binaryEncode("SSIISS", 1, pChannels, pRate, pRate * tFrame, tFrame, pBits))
end _WavFormat

private function _Aiff pChunks
   return _AiffChunk("FORM", "AIFF" & pChunks)
end _Aiff

-- (400B is the exponent of a rate from 4096 to 8191, whose mantissa begins with
-- its highest bit)
private function _AiffFormat pChannels, pBits, pRate
   return _AiffChunk("COMM", binaryEncode("mMmH4MM", pChannels, 0, pBits, "400B", pRate * 2 ^ 19, 0))
end _AiffFormat

-- pSkip is how many bytes there are before the first sample
private function _AiffSamples pSamples, pLength, pSkip
   if pLength is empty then put 8 + the number of bytes in pSamples into pLength
   return _AiffChunk("SSND", binaryEncode("MM", pSkip + 0, 0) & pSamples, pLength)
end _AiffSamples

private function _Au pStart, pEncoding, pRate, pChannels, pRest
   return binaryEncode("a4MMMMM", ".snd", pStart, 0, pEncoding, pRate, pChannels) & pRest
end _Au

private function _FileWith pBytes
   local tPath
   put the tempName & " sound" into tPath
   put pBytes into url ("binfile:" & tPath)
   return tPath
end _FileWith

-- What a clip has of a file: its channels, bits and rate, and its samples as
-- the file has them. (A WAV file keeps them otherwise than the other two)
private function _Sound pBytes
   local tPath, tError, tFile, tChannels, tBits, tRate, tSize, tSamples, tNone
   put _FileWith(pBytes) into tPath
   set the defaultStack to kStack
   try
      import audioClip from file tPath
   catch tError
   end try
   delete file tPath
   if tError is not empty then
      if there is an audioClip 1 then return "a clip in spite of:" && tError
      if TestErrorMatches(tError, "EE_IMPORT_CANTREAD") then return "cannot be read"
      return tError
   end if
   if byte 1 to 4 of pBytes is "RIFF" then
      export audioClip 1 to tFile as wave
      get binaryDecode("x22SIx6S", tFile, tNone, tChannels, tRate, tNone, tBits)
      get binaryDecode("x40I", tFile, tNone, tSize)
      put byte 45 to 44 + tSize of tFile into tSamples
   else
      export audioClip 1 to tFile as ulaw
      get binaryDecode("x12MMM", tFile, tNone, tBits, tRate, tChannels)
      put item tBits of "mu-law,8,16,24" into tBits
      put byte 25 to -1 of tFile into tSamples
   end if
   delete audioClip 1
   return tChannels & comma & tBits & comma & tRate & ":" & tSamples
end _Sound

on TestWaveFiles
   local tData
   put _WavChunk("data", kSamples) into tData
   TestAssertIs "of 8 bit", _Sound(_Wav(_WavFormat(1, 8, 8000) & tData)), "1,8,8000:" & kSamples
   TestAssertIs "of 16 bit, stereo: whole frames", _Sound(_Wav(_WavFormat(2, 16, 44100) & tData)), "2,16,44100:01234567"
   TestAssertIs "of 24 bit", _Sound(_Wav(_WavFormat(1, 24, 48000) & tData)), "1,24,48000:012345678"
   TestAssertIs "other chunks before and between", \
         _Sound(_Wav(_WavChunk("LIST", "abcd") & _WavFormat(1, 8, 8000) & _WavChunk("fact", "abcdef") & tData)), \
         "1,8,8000:" & kSamples
   TestAssertIs "a chunk after the samples", _Sound(_Wav(_WavFormat(1, 8, 8000) & tData & _WavChunk("LIST", "abcd"))), \
         "1,8,8000:" & kSamples
   TestAssertIs "a longer description", \
         _Sound(_Wav(_WavChunk("fmt ", binaryEncode("SSIISSS", 1, 1, 8000, 8000, 1, 8, 0)) & tData)), \
         "1,8,8000:" & kSamples
   TestAssertIs "no samples", _Sound(_Wav(_WavFormat(1, 8, 8000) & _WavChunk("data", empty))), "1,8,8000:"
end TestWaveFiles

-- A chunk of an odd length should have a byte more, which many a program has
-- left out
on TestWaveFileWithAChunkOfAnOddLength
   local tData
   put _WavChunk("data", kSamples) into tData
   TestAssertIs "with the byte more", _Sound(_Wav(_WavFormat(1, 8, 8000) & _WavChunk("LIST", "abc") & tData)), "1,8,8000:" & kSamples
   TestAssertIs "without it", _Sound(_Wav(_WavFormat(1, 8, 8000) & byte 1 to -2 of _WavChunk("LIST", "abc") & tData)), \
         "1,8,8000:" & kSamples
   TestAssertIs "an odd number of samples", _Sound(_Wav(_WavFormat(1, 8, 8000) & _WavChunk("data", "abc"))), "1,8,8000:abc"
end TestWaveFileWithAChunkOfAnOddLength

-- (Until OXT-Beyond an AIFF file's samples began 4 bytes too early, with the
-- number before them, and the last 4 bytes were lost: noise, of 24 bit)
on TestAiffFiles
   local tData
   put _AiffSamples(kSamples) into tData
   TestAssertIs "of 8 bit", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & tData)), "1,8,8000:" & kSamples
   TestAssertIs "of 16 bit, stereo: whole frames", _Sound(_Aiff(_AiffFormat(2, 16, 5000) & tData)), "2,16,5000:01234567"
   TestAssertIs "other chunks before and between, one of an odd length", \
         _Sound(_Aiff(_AiffChunk("ANNO", "abc") & _AiffFormat(1, 8, 8000) & _AiffChunk("ANNO", "ab") & tData)), \
         "1,8,8000:" & kSamples
   TestAssertIs "no description", _Sound(_Aiff(tData)), "1,8,8000:" & kSamples
   TestAssertIs "a chunk after the samples", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & tData & _AiffChunk("ANNO", "ab"))), \
         "1,8,8000:" & kSamples
   TestAssertIs "an AIFF file by its first word alone", _Sound("FORM" & binaryEncode("M", 0) & "abcd" & tData), "1,8,8000:" & kSamples
   TestAssertIs "bytes before the first sample", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & _AiffSamples("abc" & kSamples, 21, 3))), \
         "1,8,8000:" & kSamples
   TestAssertIs "no samples", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & _AiffSamples(empty))), "1,8,8000:"
end TestAiffFiles

on TestAuFiles
   TestAssertIs "mu-law", _Sound(_Au(24, 1, 8000, 1, kSamples)), "1,mu-law,8000:" & kSamples
   TestAssertIs "of 8 bit", _Sound(_Au(24, 2, 11025, 1, kSamples)), "1,8,11025:" & kSamples
   TestAssertIs "of 16 bit, stereo: whole frames", _Sound(_Au(24, 3, 44100, 2, kSamples)), "2,16,44100:01234567"
   TestAssertIs "of 24 bit", _Sound(_Au(24, 4, 48000, 1, kSamples)), "1,24,48000:012345678"
   TestAssertIs "words before the samples", _Sound(_Au(28, 2, 8000, 1, "abcd" & kSamples)), "1,8,8000:" & kSamples
   TestAssertIs "no samples", _Sound(_Au(24, 2, 8000, 1)), "1,8,8000:"
end TestAuFiles

on TestAnyOtherFile
   TestAssertIs "its bytes are the samples", _Sound(kSamples), "1,8,11000:" & kSamples
   TestAssertIs "one byte", _Sound("0"), "1,8,11000:0"
   TestAssertIs "a RIFF file of another kind", _Sound("0123RIFFabcd"), "1,8,11000:0123RIFFabcd"
   TestAssertIs "an empty file", _Sound(empty), "cannot be read"
end TestAnyOtherFile

-- (Each of these is one test, for the engine that is ended by it)
on TestWaveFileThatIsCutOff
   TestAssertIs "the samples that are there", _Sound(_Wav(_WavFormat(1, 8, 8000) & _WavChunk("data", kSamples, 1000000))), \
         "1,8,8000:" & kSamples
end TestWaveFileThatIsCutOff

-- (as a program writes it that does not know how much is still to come)
on TestWaveFileOfAnyLength
   TestAssertIs "the samples that are there", _Sound(_Wav(_WavFormat(1, 8, 8000) & _WavChunk("data", kSamples, 4294967295))), \
         "1,8,8000:" & kSamples
end TestWaveFileOfAnyLength

on TestWaveFileThatEndsEarly
   TestAssertIs "in its description", _Sound(_Wav(byte 1 to 20 of _WavFormat(1, 8, 8000))), "cannot be read"
   TestAssertIs "before its description", _Sound(_Wav(empty)), "cannot be read"
   TestAssertIs "before its samples", _Sound(_Wav(_WavFormat(1, 8, 8000))), "cannot be read"
   TestAssertIs "in the name of its samples", _Sound(_Wav(_WavFormat(1, 8, 8000) & "dat")), "cannot be read"
end TestWaveFileThatEndsEarly

on TestWaveFileWithAChunkThatGoesBack
   TestAssertIs "a chunk of 4294967288 bytes", _Sound(_Wav(_WavChunk("LIST", "abcd", 4294967288))), "cannot be read"
end TestWaveFileWithAChunkThatGoesBack

on TestAiffFileThatIsCutOff
   TestAssertIs "the samples that are there", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & _AiffSamples(kSamples, 1000000))), \
         "1,8,8000:" & kSamples
end TestAiffFileThatIsCutOff

on TestAiffFileThatEndsEarly
   TestAssertIs "before its samples", _Sound(_Aiff(_AiffFormat(1, 8, 8000))), "cannot be read"
   TestAssertIs "before all", _Sound(_Aiff(empty)), "cannot be read"
   TestAssertIs "in its description", _Sound(_Aiff(byte 1 to 20 of _AiffFormat(1, 8, 8000))), "cannot be read"
   TestAssertIs "in the head of its samples", _Sound(_Aiff(byte 1 to 10 of _AiffSamples(empty))), "cannot be read"
end TestAiffFileThatEndsEarly

on TestAiffFileWithTooShortSamples
   TestAssertIs "samples of 4 bytes, with a head of 8", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & _AiffSamples(kSamples, 4))), "cannot be read"
   TestAssertIs "more bytes to pass over than there are", _Sound(_Aiff(_AiffFormat(1, 8, 8000) & _AiffSamples(kSamples, 18, 1000))), "cannot be read"
end TestAiffFileWithTooShortSamples

on TestAiffFileWithAChunkThatGoesBack
   TestAssertIs "a chunk of 4294967288 bytes", _Sound(_Aiff(_AiffChunk("ANNO", "abcd", 4294967288))), "cannot be read"
end TestAiffFileWithAChunkThatGoesBack

on TestAuFileThatEndsEarly
   TestAssertIs "samples after its end", _Sound(_Au(100000, 2, 8000, 1, kSamples)), "cannot be read"
   TestAssertIs "in its head", _Sound(byte 1 to 20 of _Au(24, 2, 8000, 1)), "cannot be read"
   TestAssertIs "after its name", _Sound(".snd"), "cannot be read"
end TestAuFileThatEndsEarly

-- A file that nothing is taken from is not played either
on TestPlayOfADamagedFile
   local tPath, tResult, tError
   TestSkipIf "mobile"
   put _FileWith(_Au(100000, 2, 8000, 1, kSamples)) into tPath
   set the defaultStack to kStack
   try
      play audioClip tPath
      put "played:" into tResult
   catch tError
      put "an error:" into tResult
   end try
   put space & the result after tResult
   delete file tPath
   TestAssertIs "the result says so", tResult, "an error: error reading audioClip"
   TestAssertIs "nothing plays", the sound, "done"
end TestPlayOfADamagedFile

-- (as a compressed WAV file, of 4 bits a sample, which the engine cannot play.
-- Its playStopped never came)
on TestAClipThatNothingCanPlay
   local tPath, tEnd
   TestSkipIf "mobile"
   put "global gSoundFileKindsHeard" & return & "on playStopped pClip" & return & \
         "put pClip into gSoundFileKindsHeard" & return & "end playStopped" into tEnd
   set the script of stack kStack to tEnd
   set the defaultStack to kStack
   put _FileWith(_Wav(_WavFormat(1, 4, 8000) & _WavChunk("data", kSamples))) into tPath
   import audioClip from file tPath
   delete file tPath
   set the name of audioClip 1 to "compressed"
   play audioClip "compressed"
   put the milliseconds + 5000 into tEnd
   repeat until gSoundFileKindsHeard is not empty or the milliseconds > tEnd
      wait 10 milliseconds with messages
   end repeat
   TestAssertIs "it is over at once, and says so", gSoundFileKindsHeard, "compressed"
   TestAssertIs "it does not play", the sound, "done"
end TestAClipThatNothingCanPlay
