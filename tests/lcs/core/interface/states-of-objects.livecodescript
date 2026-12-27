script "CoreInterfaceStatesOfObjects"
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
Properties of controls that say how something is now, and what nothing has to
draw for: a scrollbar's direction, what a layerMode comes to, a player with no
film, a clip's size. And "resolve image", which finds an image by name or id.
*/

local sFolder

on TestSetup
   put empty into sFolder
   create stack "StatesOfObjects"
   set the defaultStack to "StatesOfObjects"
end TestSetup

on TestTearDown
   if there is a stack "StatesOfObjects" then
      delete stack "StatesOfObjects"
   end if
   if sFolder is not empty then
      TestRemoveFolder sFolder
   end if
end TestTearDown

private function __Orientation pRect
   set the rect of scrollbar "S" to pRect
   import snapshot from scrollbar "S"
   delete last image
   return the orientation of scrollbar "S"
end __Orientation

on TestOrientation
   TestSkipIfNot "ui"
   local tError, tOrientation
   set the defaultStack to "StatesOfObjects"
   create scrollbar "S"
   TestAssertIs "higher than wide", __Orientation("0,0,20,200"), "vertical"
   TestAssertIs "wider than high", __Orientation("0,0,200,20"), "horizontal"
   TestAssertIs "as high as wide", __Orientation("0,0,20,20"), "vertical"
   set the style of scrollbar "S" to "scale"
   TestAssertIs "a slider", __Orientation("0,0,200,20"), "horizontal"
   lock screen
   set the rect of scrollbar "S" to "0,0,20,200"
   put the orientation of scrollbar "S" into tOrientation
   unlock screen
   TestAssertBroken "before it has been drawn", tOrientation is "vertical", \
         "the direction is found when the scrollbar is drawn"
   try
      set the orientation of scrollbar "S" to "vertical"
   catch tError
   end try
   TestAssert "it cannot be set", tError is not empty
end TestOrientation

on TestEffectiveLayerMode
   -- (without an accelerated compositor every layer is "static")
   local tMode
   set the defaultStack to "StatesOfObjects"
   create button "B"
   TestAssertIs "a new one", the layerMode of button "B" & "," & the effective layerMode of button "B", "static,static"
   repeat for each item tMode in "dynamic,scrolling,container"
      if tMode is "dynamic" then
         set the layerMode of button "B" to tMode
         TestAssertIs tMode, the layerMode of button "B" & "," & the effective layerMode of button "B", "dynamic,static"
      else
         create group tMode
         set the layerMode of group tMode to tMode
         TestAssertIs tMode, the layerMode of group tMode & "," & the effective layerMode of group tMode, tMode & ",static"
      end if
   end repeat
end TestEffectiveLayerMode

on TestPlayerWithoutAFilm
   set the defaultStack to "StatesOfObjects"
   create player "P"
   -- (a player that has no film is paused, but not on Linux)
   TestAssertIs "paused", the paused of player "P", the platform is not "Linux"
   TestAssertIs "traversalOn", the traversalOn of player "P", true
   set the traversalOn of player "P" to false
   TestAssertIs "traversalOn, set", the traversalOn of player "P", false
   TestAssertIs "tracks", the tracks of player "P", empty
   TestAssertIs "nodes", the nodes of player "P", empty
   TestAssertIs "hotspots", the hotspots of player "P", empty
   TestAssertIs "currentNode", the currentNode of player "P", 0
   TestAssertIs "pan, tilt and zoom", the pan of player "P" & "," & the tilt of player "P" & "," & the zoom of player "P", \
         "0,0,0"
end TestPlayerWithoutAFilm

on TestTraversalOnOfAField
   set the defaultStack to "StatesOfObjects"
   create field "F"
   TestAssertIs "a new one", the traversalOn of field "F", true
   set the traversalOn of field "F" to false
   TestAssertIs "off", the traversalOn of field "F", false
   set the traversalOn of field "F" to true
   TestAssertIs "on", the traversalOn of field "F", true
end TestTraversalOnOfAField

on TestSizeOfAVideoClip
   local tFile
   set the defaultStack to "StatesOfObjects"
   put TestMakeFolder() into sFolder
   put sFolder & "/clip.avi" into tFile
   put "RIFF" & binaryEncode("i", 100) & "AVI " into url ("binfile:" & tFile)
   import videoClip from file tFile
   TestAssertIs "in bytes", the size of videoClip 1 of this stack, 12
end TestSizeOfAVideoClip

on TestResolveImage
   local tFound, tError
   set the defaultStack to "StatesOfObjects"
   create image "Here"
   create button "B"
   resolve image "Here" relative to button "B"
   put it into tFound
   TestAssertIs "by its name", tFound, the long id of image "Here"
   resolve image id (the id of image "Here") relative to button "B"
   put it into tFound
   TestAssertIs "by its id", tFound, the long id of image "Here"
   resolve image "Nowhere" relative to button "B"
   put it into tFound
   TestAssertIs "a name that no image has", tFound, empty
   resolve image id 999999 relative to button "B"
   put it into tFound
   TestAssertIs "an id that no image has", tFound, empty
end TestResolveImage

on TestOldPropertiesOfAStack
   -- (what an X11 program could draw a window's picture with is no more, and
   -- no script is kept from looking behind a stack)
   set the defaultStack to "StatesOfObjects"
   TestAssertIs "pixmapID", the pixmapID of stack "StatesOfObjects", 0
   set the cantPeek of stack "StatesOfObjects" to true
   TestAssertIs "cantPeek, set", the cantPeek of stack "StatesOfObjects", true
   set the cantPeek of stack "StatesOfObjects" to false
   TestAssertIs "cantPeek, set back", the cantPeek of stack "StatesOfObjects", false
end TestOldPropertiesOfAStack

on TestStatementsThatDoNothing
   -- (kept from other times, so that old scripts go on)
   local tBefore
   set the defaultStack to "StatesOfObjects"
   create button "B"
   put the properties of button "B" into tBefore
   assert true
   assert false
   redo
   compact stack "StatesOfObjects"
   TestAssert "nothing has changed", the properties of button "B" is tBefore
end TestStatementsThatDoNothing
