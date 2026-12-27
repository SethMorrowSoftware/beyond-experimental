script "ScriptEditorCustomColours"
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

-- OXT-Beyond: the script colours a person picks (Preferences > Script
-- Editor, the scheme Custom) are kept on every desktop system. Their file is
-- two folders down from the person's preferences. "create folder" makes only
-- the last folder of a path, so on Windows and macOS the file had no place,
-- and was neither written nor read, unless there was an "xtalk" folder
-- (OpenXTalk Lite's) already.
--
-- The scripts ask which system they are on, where its folders are and which
-- colour the person picks. Each test gives them the answers of one system,
-- with new folders of its own, and leaves the rest of the scripts alone.

constant kPicked = "1,2,3"
constant kPickedLine = 5

local sFolder, sPopup, sUtilities, sSwatchScript, sUpdateScript, sScheme, sBackground
local sFont, sFontSize

on TestSetup
   put the temporary folder & "/oxt-custom-colours-" & the milliseconds into sFolder
   create folder sFolder
   create folder sFolder & "/Roaming"
   create folder sFolder & "/Library-Preferences"
   create folder sFolder & "/Home"

   put revIDEGetPreference("cScriptEditor,colorization,scheme") into sScheme
   put revIDEGetPreference("cScriptEditor,editor,backgroundcolor") into sBackground
   -- (as they are saved, not what stands for one that is not)
   put __Saved("cScriptEditor,editor,font") into sFont
   put __Saved("cScriptEditor,editor,fontsize") into sFontSize

   -- the popup is a substack of the preferences' stack file
   get the short name of stack "revPreferencesGUI"
   put the long id of card 1 of stack "CustomScriptCol" into sPopup
   put the script of graphic "cSwatch" of sPopup into sSwatchScript
   put the script of button "update" of sPopup into sUpdateScript
   set the cClickedPart of graphic "cSwatch" of sPopup to empty
   -- (its card would fill it once more when nothing else happens)
   set the hasFired of sPopup to true

   create invisible stack "customcolours utilities"
   put the long id of it into sUtilities
end TestSetup

on TestTeardown
   close stack "CustomScriptCol"
   set the script of graphic "cSwatch" of sPopup to sSwatchScript
   set the script of button "update" of sPopup to sUpdateScript
   delete sUtilities
   revIDESetPreference "cScriptEditor,colorization,scheme", sScheme
   revIDESetPreference "cScriptEditor,editor,backgroundcolor", sBackground
   revIDESetPreference "cScriptEditor,editor,font", sFont
   revIDESetPreference "cScriptEditor,editor,fontsize", sFontSize
   revDeleteFolder sFolder
end TestTeardown

private function __Saved pName
   return the pName of stack "revPreferences"
end __Saved

-- The script, with the answers that system would give it
private function __On pPlatform, pScript
   replace "the platform" with quote & pPlatform & quote in pScript
   replace "specialFolderPath(0x001a)" with quote & sFolder & "/Roaming" & quote in pScript
   replace "specialFolderPath(" & quote & "Preferences" & quote & ")" \
         with quote & sFolder & "/Library-Preferences" & quote in pScript
   replace "specialFolderPath(" & quote & "Home" & quote & ")" with quote & sFolder & "/Home" & quote in pScript
   replace "answer color with (the backgroundColor of me)" with "put" && quote & kPicked & quote && "into it" in pScript
   return pScript
end __On

-- What the script editor loads for the scheme Custom, or "its own" when it
-- keeps the colours it has
private function __Loaded
   local tPrefs
   put "its own" into tPrefs["colorization,config"]
   dispatch "seColorizationLoadScheme" to sUtilities with "Custom", tPrefs
   return tPrefs["colorization,config"]
end __Loaded

-- How well the colour pOne is read on pOther, 1 to 21 (WCAG 2)
private function __Contrast pOne, pOther
   local tLight, tDark
   put max(__Luminance(pOne), __Luminance(pOther)) into tLight
   put min(__Luminance(pOne), __Luminance(pOther)) into tDark
   return (tLight + 0.05) / (tDark + 0.05)
end __Contrast

private function __Luminance pColour
   local tSum, tValue, i
   put 0 into tSum
   repeat with i = 1 to 3
      put item i of pColour / 255 into tValue
      if tValue <= 0.03928 then
         put tValue / 12.92 into tValue
      else
         put ((tValue + 0.055) / 1.055) ^ 2.4 into tValue
      end if
      add tValue * item i of "0.2126,0.7152,0.0722" to tSum
   end repeat
   return tSum
end __Luminance

-- (pBackground is the editor's: the colours to start from are those of the
-- window for a dark one, and the light scheme's for a light one)
private command __ColoursAreKept pPlatform, pFile, pBackground
   local tKept, tLine, tStart, tScheme, tWorst, tEnd

   if pBackground is empty then put "30,30,30" into pBackground
   revIDESetPreference "cScriptEditor,editor,backgroundcolor", pBackground
   put field "defaultCustom" of sPopup into tStart
   if pBackground is "255,255,255" then
      put empty into tScheme
      dispatch "seColorizationLoadScheme" to stack "revSEUtilities" with "default", tScheme
      put tScheme["colorization,config"] into tStart
   end if
   -- (the two lists have the same names in the same order)
   TestAssert "the colours to start from name the same words:" && pPlatform, \
         the number of lines of tStart is the number of lines of field "defaultCustom" of sPopup and \
         word 1 to 3 of line kPickedLine of tStart is word 1 to 3 of line kPickedLine of field "defaultCustom" of sPopup
   put 21 into tWorst
   repeat for each line tLine in tStart
      if the number of items of the last word of tLine is not 3 then next repeat
      put min(tWorst, __Contrast(the last word of tLine, pBackground)) into tWorst
   end repeat
   TestDiagnostic pPlatform & ", on" && pBackground & ": the least that can be read," && round(tWorst, 1)
   TestAssert "and can be read on the editor's background:" && pPlatform, tWorst >= 3

   set the script of sUtilities to __On(pPlatform, the script of stack "revSEUtilities")
   set the script of graphic "cSwatch" of sPopup to __On(pPlatform, sSwatchScript)
   set the script of button "update" of sPopup to __On(pPlatform, sUpdateScript)

   -- The editor may be the first to ask. There are no colours yet
   TestAssert "no colours before any are picked:" && pPlatform, __Loaded() is "its own"

   -- The window opens with the colours to start from, and keeps them. It
   -- picks its first line a moment later, by a message that comes after those
   -- the IDE had waiting: by the clock, as a busy machine takes seconds
   lock messages
   open stack "CustomScriptCol"
   unlock messages
   send "mousedown" to button "update" of sPopup
   put the seconds + 30 into tEnd
   repeat while the cClickedPart of graphic "cSwatch" of sPopup is empty and the seconds < tEnd
      wait 50 milliseconds with messages
   end repeat
   put URL ("file:" & sFolder & pFile) into tKept
   TestAssert "the colours to start from are kept:" && pPlatform, \
         the number of lines of tKept > kPickedLine and tKept is tStart

   -- (the names are on the editor's background, each in its colour, and
   -- the chosen one is on a colour near it)
   TestAssert "the names are on the editor's background:" && pPlatform, \
         the backgroundColor of field "iHateArrays" of sPopup is pBackground
   TestAssert "the chosen name's row is near it:" && pPlatform, \
         __Contrast(the hiliteColor of field "iHateArrays" of sPopup, pBackground) < 1.7

   TestAssert "the first line is picked:" && pPlatform, \
         the hilitedLine of field "iHateArrays" of sPopup is 1 and the cClickedPart of graphic "cSwatch" of sPopup is 1

   -- A colour that is picked is kept, and is what the editor loads
   set the cClickedPart of graphic "cSwatch" of sPopup to kPickedLine
   send "mouseUp" to graphic "cSwatch" of sPopup
   put URL ("file:" & sFolder & pFile) into tKept
   put line kPickedLine of tKept into tLine
   TestAssert "a picked colour is kept:" && pPlatform, the last word of tLine is kPicked
   TestAssert "the other colours are as they were:" && pPlatform, \
         line 1 to kPickedLine - 1 of tKept is line 1 to kPickedLine - 1 of tStart
   TestAssert "the script editor loads the picked colour:" && pPlatform, \
         __Loaded() is tKept and tKept is not empty
end __ColoursAreKept

on TestCustomColoursOnWindows
   __ColoursAreKept "Win32", "/Roaming/xtalk/Preferences/customScriptColours.dat"
end TestCustomColoursOnWindows

on TestCustomColoursOnMacOS
   __ColoursAreKept "MacOS", "/Library-Preferences/xtalk/Preferences/customScriptColours.dat"
end TestCustomColoursOnMacOS

-- The file's name begins with "Preferences" here, and stays so: it is where
-- the colours are that people have
on TestCustomColoursOnLinux
   __ColoursAreKept "Linux", "/Home/.runrev/xtalk/PreferencescustomScriptColours.dat"
end TestCustomColoursOnLinux

-- On a light editor the colours to start from are those of the light
-- scheme: the window's own, yellow, pale green and light grey, could hardly
-- be read there
on TestCustomColoursOnALightEditor
   __ColoursAreKept "Win32", "/Roaming/xtalk/Preferences/customScriptColours.dat", "255,255,255"
end TestCustomColoursOnALightEditor

-- With the folder there already, as after OpenXTalk Lite, nothing changes:
-- the colours in it are the ones that load
on TestColoursThatAreThereAlready
   local tFile, tColours
   put sFolder & "/Roaming/xtalk/Preferences" into tFile
   create folder sFolder & "/Roaming/xtalk"
   create folder tFile
   put "/customScriptColours.dat" after tFile
   put "class comment none 1,1,1" & return & "class identifier none 2,2,2" & return & \
         "class literal none 3,3,3" & return into tColours
   put tColours into URL ("file:" & tFile)

   set the script of sUtilities to __On("Win32", the script of stack "revSEUtilities")
   TestAssert "the colours that are there are loaded", __Loaded() is tColours
   TestAssert "and are left as they are", URL ("file:" & tFile) is tColours
end TestColoursThatAreThereAlready

-- The window's list of names, each in its own colour, on a background that
-- it can be read on. A file of colours is for one kind of background: a
-- person who opened the window on a light desktop has it still when the
-- desktop is dark, and the names were dark words on near black.
on TestTheNamesCanBeRead
   local tField, tStarts, tFor, tBackground, tColour, tLine, tRead, tShown
   set the defaultStack to "CustomScriptCol"
   put the long id of field "iHateArrays" of sPopup into tField
   put text of field "defaultCustom" of sPopup into tStarts["dark"]
   revIDESetPreference "cScriptEditor,editor,backgroundcolor", "255,255,255"
   dispatch function "revSECustomSchemeStart" to stack "revSEUtilities" with empty
   put the result into tStarts["light"]
   repeat for each item tFor in "light,dark"
      filter lines of tStarts[tFor] without empty
      TestAssert "colours for a" && tFor && "editor", the number of lines of tStarts[tFor] is 31
      repeat with tLine = 1 to the number of lines of tStarts[tFor]
         set the textColor of line tLine of tField to the last word of line tLine of tStarts[tFor]
      end repeat
      repeat for each line tBackground in "255,255,255" & return & "30,30,30"
         revIDESetPreference "cScriptEditor,editor,backgroundcolor", tBackground
         dispatch "getSEBkgndCol" to button "update" of sPopup
         put the backgroundColor of tField into tShown
         put 0 into tRead
         repeat for each line tLine in tStarts[tFor]
            put the last word of tLine into tColour
            if __Contrast(tColour, tShown) >= 3 then add 1 to tRead
         end repeat
         TestDiagnostic "colours for a" && tFor && "editor on" && tBackground & ": the names are on" && \
               tShown & "," && tRead && "of" && the number of lines of tStarts[tFor] && "can be read, the chosen row is" && \
               the hiliteColor of tField
         TestAssert "the names of a" && tFor && "scheme on" && tBackground && "can be read", tRead >= 29
         TestAssert "the sample has the editor's background", \
               the backgroundColor of field "scriptPreview" of sPopup is tBackground
         if (tFor is "light") is (tBackground is "255,255,255") then
            TestAssert "and so have the names that are made for it", tShown is tBackground
         end if
         TestAssert "the chosen row is near the names' background", \
               __Contrast(the hiliteColor of tField, tShown) < 1.6
      end repeat
   end repeat

   -- a person's own colours stay on the editor's background while half of
   -- them can be read there
   revIDESetPreference "cScriptEditor,editor,backgroundcolor", "30,30,30"
   repeat with tLine = 1 to 31
      put "0,0,90" into tColour
      if tLine <= 16 then put "240,240,240" into tColour
      set the textColor of line tLine of tField to tColour
   end repeat
   dispatch "getSEBkgndCol" to button "update" of sPopup
   TestAssert "half of them can be read: the editor's background", the backgroundColor of tField is "30,30,30"
end TestTheNamesCanBeRead

-- The sample is in the font and size of the script editor. With no font
-- chosen it was in the font "16": the name of the size's setting begins as
-- the font's does, and the window took the first that it found
on TestTheSampleIsInTheEditorsFont
   local tSample, tFont, tCase
   put the long id of field "scriptPreview" of sPopup into tSample
   set the script of button "update" of sPopup to __On("Linux", sUpdateScript)
   lock messages
   open stack "CustomScriptCol"
   unlock messages

   repeat for each line tCase in tab & "16" & return & "Courier" & tab & "18" & return & tab & "13"
      revIDESetPreference "cScriptEditor,editor,font", item 1 of __Items(tCase)
      revIDESetPreference "cScriptEditor,editor,fontsize", item 2 of __Items(tCase)
      put item 1 of __Items(tCase) into tFont
      if tFont is empty and "Source Code Pro" is among the lines of the fontNames then put "Source Code Pro" into tFont
      send "mousedown" to button "update" of sPopup
      TestDiagnostic "chosen:" && quote & tCase & quote & ", the sample is in" && quote & the textFont of tSample & quote && the textSize of tSample
      TestAssert "the sample is in the editor's font", the textFont of tSample is tFont
      TestAssert "and in its size", the textSize of tSample is item 2 of __Items(tCase)
   end repeat
end TestTheSampleIsInTheEditorsFont

private function __Items pCase
   replace tab with comma in pCase
   return pCase
end __Items
