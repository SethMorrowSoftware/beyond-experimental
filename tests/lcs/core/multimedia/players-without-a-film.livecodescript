script "CoreMultimediaPlayersWithoutAFilm"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
What a player says before it has a film, and what the words that play, prepare and
record do when there is nothing to play. The films themselves are played by
tools/ci/media_check.py.
*/

on TestSetup
   create invisible stack "NoFilm"
   set the defaultStack to "NoFilm"
   create player "Empty"
end TestSetup

on TestTeardown
   if there is a stack "NoFilm" then delete stack "NoFilm"
   if there is a stack "Film" then delete stack "Film"
end TestTeardown

-- The players of macOS and Windows keep a volume for each side and a mirrored picture;
-- those of the other systems do not
private function __HasBalance
   return the platform is among the items of "MacOS,Win32"
end __HasBalance

on TestNoFilmHasNoTime
   set the defaultStack to "NoFilm"
   repeat for each item tProperty in "currentTime,duration,loadedTime,timeScale,trackCount," & \
         "formattedWidth,formattedHeight,movieControllerId,currentNode,pan,tilt,zoom"
      TestAssertIs tProperty, the tProperty of player "Empty", 0
   end repeat
   repeat for each item tProperty in "tracks,enabledTracks,mediaTypes,nodes,hotSpots,filename," & \
         "startTime,endTime,callbacks"
      TestAssertIs tProperty, the tProperty of player "Empty", empty
   end repeat
end TestNoFilmHasNoTime

on TestWhatNeedsAFilmStaysAsItIs
   set the defaultStack to "NoFilm"
   set the currentTime of player "Empty" to 500
   if the platform is "HTML5" then
      -- (there it is the time that was set last, while there is no film)
      TestAssertIs "currentTime", the currentTime of player "Empty", 500
   else
      TestAssertIs "currentTime", the currentTime of player "Empty", 0
   end if
   set the currentNode of player "Empty" to 2
   TestAssertIs "currentNode", the currentNode of player "Empty", 0
   set the pan of player "Empty" to 20
   TestAssertIs "pan", the pan of player "Empty", 0
   set the tilt of player "Empty" to 20
   TestAssertIs "tilt", the tilt of player "Empty", 0
   set the zoom of player "Empty" to 20
   TestAssertIs "zoom", the zoom of player "Empty", 0
   set the enabledTracks of player "Empty" to "1"
   TestAssertIs "enabledTracks", the enabledTracks of player "Empty", empty
   set the movieControllerId of player "Empty" to 5
   TestAssertIs "movieControllerId", the movieControllerId of player "Empty", 0
end TestWhatNeedsAFilmStaysAsItIs

on TestSettingsOfAPlayer
   set the defaultStack to "NoFilm"
   TestAssertIs "playLoudness", the playLoudness of player "Empty", 100
   set the playLoudness of player "Empty" to 40
   TestAssertIs "playLoudness set", the playLoudness of player "Empty", 40
   set the playLoudness of player "Empty" to 140
   TestAssertIs "playLoudness set too high", the playLoudness of player "Empty", 100

   TestAssertIs "dontRefresh", the dontRefresh of player "Empty", false
   set the dontRefresh of player "Empty" to true
   TestAssertIs "dontRefresh set", the dontRefresh of player "Empty", true

   TestAssertIs "traversalOn", the traversalOn of player "Empty", true
   set the traversalOn of player "Empty" to false
   TestAssertIs "traversalOn set", the traversalOn of player "Empty", false

   set the dontUseQT of player "Empty" to true
   TestAssertIs "dontUseQT set", the dontUseQT of player "Empty", true
   set the dontUseQT of player "Empty" to false
   TestAssertIs "dontUseQT set again", the dontUseQT of player "Empty", false
end TestSettingsOfAPlayer

-- A click makes it the control that has the keyboard, unless it is out of the tab order
on TestAClickGivesItTheKeyboard
   TestSkipIfNot "ui"
   create stack "Film"
   set the defaultStack to "Film"
   set the rect of stack "Film" to 60, 60, 360, 260
   create field "Other"
   set the rect of field "Other" to 10, 10, 110, 40
   create player "Empty"
   set the rect of player "Empty" to 20, 60, 180, 160
   choose browse tool
   set the script of player "Empty" to "on focusIn" & return & \
         "set the uTimes of me to the uTimes of me + 1" & return & "end focusIn" & return & \
         "on mouseDown" & return & "end mouseDown"
   set the uTimes of player "Empty" to 0

   focus on field "Other"
   set the traversalOn of player "Empty" to false
   click at the loc of player "Empty"
   TestAssertIs "out of the tab order", the uTimes of player "Empty", 0
   set the traversalOn of player "Empty" to true
   click at the loc of player "Empty"
   TestAssertIs "in it", the uTimes of player "Empty", 1
   click at the loc of player "Empty"
   TestAssertIs "it has it already", the uTimes of player "Empty", 1
end TestAClickGivesItTheKeyboard

on TestVolumeOfEachSide
   set the defaultStack to "NoFilm"
   TestAssertIs "audioPan", the audioPan of player "Empty", 0
   if __HasBalance() then
      TestAssertIs "leftBalance", the leftBalance of player "Empty", 100
      TestAssertIs "rightBalance", the rightBalance of player "Empty", 100
      set the leftBalance of player "Empty" to 40
      set the rightBalance of player "Empty" to 130
      set the audioPan of player "Empty" to -150
      TestAssertIs "leftBalance set", the leftBalance of player "Empty", 40
      TestAssertIs "rightBalance set too high", the rightBalance of player "Empty", 100
      TestAssertIs "audioPan set too low", the audioPan of player "Empty", -100
   else
      TestAssertIs "leftBalance", the leftBalance of player "Empty", 1
      TestAssertIs "rightBalance", the rightBalance of player "Empty", 1
      set the leftBalance of player "Empty" to 40
      set the rightBalance of player "Empty" to 30
      set the audioPan of player "Empty" to 50
      TestAssertIs "leftBalance stays", the leftBalance of player "Empty", 1
      TestAssertIs "rightBalance stays", the rightBalance of player "Empty", 1
      TestAssertIs "audioPan stays", the audioPan of player "Empty", 0
   end if
end TestVolumeOfEachSide

on TestPlayingAPlayerWithoutAFilm
   set the defaultStack to "NoFilm"
   repeat for each line tLine in "play player" & return & "play pause player" & return & \
         "play resume player" & return & "play step forward player" & return & \
         "play step back player" & return & "play stop player" & return & "start player" & \
         return & "stop player" & return & "start playing player" & return & \
         "stop playing player" & return & "prepare player"
      do tLine && quote & "Empty" & quote & return & "TestAssertIs" && quote & tLine & quote & \
            ", the result, empty"
   end repeat
   TestAssertIs "the player is there still", the number of players of this card, 1
   play stop player "Nobody"
   TestAssertIs "a player that is not there", the result, "videoClip is not playing"
end TestPlayingAPlayerWithoutAFilm

on TestVideoClipsThatAreNotThere
   -- (the engines for phones hand a video clip to the system's own player)
   TestSkipIfNot "desktop"
   set the defaultStack to "NoFilm"
   play videoclip "Nobody"
   TestAssertIs "play", the result, "no data in videoClip"
   play videoclip "Nobody" looping at 10,10
   TestAssertIs "play looping at a place", the result, "no data in videoClip"
   prepare videoclip "Nobody"
   TestAssertIs "prepare", the result, "no data in videoClip"
   play stop videoclip "Nobody"
   TestAssertIs "stop", the result, "videoClip is not playing"
   play pause videoclip "Nobody"
   TestAssertIs "pause", the result, "videoClip is not playing"
   play stop videoclip id 5
   TestAssertIs "stop one by its id", the result, "videoClip is not playing"

   local tError
   try
      do "play stop videoclip id" && quote & "a b" & quote
   catch tError
   end try
   TestAssert "an id that is no number", TestErrorMatches(tError, "EE_PLAY_BADCLIP")
   TestAssertIs "no film plays", the movie, "done"
   TestAssertIs "no film plays, asked as a function", movie(), "done"
end TestVideoClipsThatAreNotThere

-- A command that says nothing, so that the result is empty after it
private command __SayNothing
end __SayNothing

on TestRecordWordsWhenNothingRecords
   TestSkipIfNot "desktop"
   __SayNothing
   record pause
   TestAssertIs "pause", the result, empty
   record resume
   TestAssertIs "resume", the result, empty
   stop recording
   TestAssertIs "stop", the result, empty
end TestRecordWordsWhenNothingRecords

on TestWhereSoundsPlay
   local tBefore
   put the playDestination into tBefore
   TestAssertIs "at first", tBefore, "internal"
   set the playDestination to "external"
   TestAssertIs "set", the playDestination, "external"
   set the playDestination to tBefore
   TestAssertIs "set back", the playDestination, "internal"
end TestWhereSoundsPlay

on TestTheRecordFormat
   -- a format that the system does not know is empty
   local tBefore, tFormat
   put the recordFormat into tBefore
   set the recordFormat to "no such format"
   TestAssertIs "an unknown one", the recordFormat, empty
   repeat for each line tFormat in the recordFormats
      set the recordFormat to tFormat
      TestAssertIs tFormat, the recordFormat, tFormat
   end repeat
   set the recordFormat to tBefore
end TestTheRecordFormat

on TestDialogsOfQuickTime
   -- (on macOS and Windows these show a window and wait)
   TestSkipIfNot "platform", "linux"
   answer effect
   TestAssertIs "answer effect", it, empty
   answer record
   TestAssertIs "answer record", the result, empty
end TestDialogsOfQuickTime
