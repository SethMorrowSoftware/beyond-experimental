script "CoreInterface_PixelColours"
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
Colours as numbers: the foregroundPixel, the backgroundPixel and the others
of an object are its foregroundColor, its backgroundColor and so on in
another form. The number is red + green * 256 + blue * 65536 on macOS,
Linux, Android and the web, and blue + green * 256 + red * 65536 on Windows,
so the numbers here are the same in both orders, or are asked of the engine
first.

The dictionary's borderPixel is a word that the engine does not know: it is
the fourthPixel that gives the borderColor.
*/

constant kPixels = "foregroundPixel,backgroundPixel,hilitePixel,fourthPixel,topPixel,bottomPixel,shadowPixel,focusPixel"
constant kColors = "foregroundColor,backgroundColor,hiliteColor,borderColor,topColor,bottomColor,shadowColor,focusColor"

on TestTeardown
   if there is a stack "PixelColours" then delete stack "PixelColours"
end TestTeardown

private command __Make
   create invisible stack "PixelColours"
   set the defaultStack to "PixelColours"
   create group "group"
   create button "button" in group "group"
   create field "field"
   create graphic "graphic"
   create image "image"
   create scrollbar "scrollbar"
   create player "player"
end __Make

private function __Get pProperty, pObject
   local tValue
   do "put the" && pProperty && "of" && pObject && "into tValue"
   return tValue
end __Get

private command __Set pProperty, pObject, pValue
   do "set the" && pProperty && "of" && pObject && "to pValue"
end __Set

on TestPixelsOfEveryObject
   local tObject, tPixel, tColor, tIndex, tNumber, tExpected, tWrong
   __Make
   repeat for each item tObject in "stack,card,group,button,field,graphic,image,scrollbar,player"
      if tObject is "stack" then
         put "stack" && quote & "PixelColours" & quote into tObject
      else if tObject is "card" then
         put "card 1" into tObject
      else
         put tObject && quote & tObject & quote into tObject
      end if

      put empty into tWrong
      repeat with tIndex = 1 to 8
         put item tIndex of kPixels into tPixel
         put item tIndex of kColors into tColor
         -- (a colour that was given by its name keeps no name)
         __Set tColor, tObject, "red"
         repeat for each word tNumber in "65280 16777215 0"
            put __ColorOf(tNumber) into tExpected
            __Set tPixel, tObject, tNumber
            if __Get(tColor, tObject) is not tExpected or __Get(tPixel, tObject) is not tNumber or \
                  __Get("effective" && tPixel, tObject) is not tNumber then
               put tPixel && tNumber & ":" && __Get(tColor, tObject) && __Get(tPixel, tObject) && \
                     __Get("effective" && tPixel, tObject) & return after tWrong
            end if
         end repeat
      end repeat
      TestAssertIs "the pixels of" && tObject && "are its colours", tWrong, empty
   end repeat
end TestPixelsOfEveryObject

private function __ColorOf pNumber
   switch pNumber
      case 65280
         return "0,255,0"
      case 16777215
         return "255,255,255"
      case 0
         return "0,0,0"
   end switch
end __ColorOf

on TestPixelTakenFromAnotherObject
   local tColor
   __Make
   repeat for each word tColor in "255,0,0 0,0,255 18,52,86 254,1,128"
      set the backgroundColor of button "button" to tColor
      set the backgroundPixel of field "field" to the backgroundPixel of button "button"
      TestAssertIs "the colour of the number of" && tColor, the backgroundColor of field "field", tColor
   end repeat
   set the backgroundColor of button "button" to "red"
   TestAssert "the number of red has red first or last", \
         the backgroundPixel of button "button" is among the items of "255,16711680"
end TestPixelTakenFromAnotherObject

-- An object without a colour of its own shows its owner's
on TestPixelsFromTheOwner
   __Make
   set the backgroundPixel of card 1 to 65280
   TestAssertIs "the effective backgroundPixel of a button in a group", \
         the effective backgroundPixel of button "button", 65280
   set the backgroundPixel of group "group" to 16777215
   TestAssertIs "with a colour of the group", the effective backgroundPixel of button "button", 16777215
   TestAssertIs "the button has still none of its own", the backgroundColor of button "button", empty
   TestAssertIs "a field on the card has the card's", the effective backgroundPixel of field "field", 65280
end TestPixelsFromTheOwner

on TestPixelsThatAreNoNumber
   local tValue, tError
   __Make
   set the backgroundPixel of field "field" to 65280
   repeat for each item tValue in "red,1.5x,true"
      put "none" into tError
      try
         set the backgroundPixel of field "field" to tValue
      catch tError
      end try
      -- (449: cannot set this property)
      TestAssertIs "the backgroundPixel" && quote & tValue & quote, item 1 of tError, 449
      TestAssertIs "it is what it was", the backgroundColor of field "field", "0,255,0"
   end repeat
   -- Empty is no error, and changes nothing: only the backgroundColor can
   -- be taken away again
   set the backgroundPixel of field "field" to empty
   TestAssertIs "the backgroundPixel set to empty", the backgroundColor of field "field", "0,255,0"
end TestPixelsThatAreNoNumber
