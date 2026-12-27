script "CoreExecutionErrorsAfterTrying"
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

-- Much is only tried: "there is a" looks for a control and wants no error when there
-- is none, a sort goes on when its function fails for a line. The engine locks its
-- errors for that long. After it, whatever goes wrong has its text again, in the
-- same script. (What an app on a phone exports to its album: core/multimedia/export-to-album)

local sTried

private command _ErrorHasText pWhat
   local tError
   try
      get 1 / 0
   catch tError
   end try
   TestAssert "an error has a text after" && pWhat, item 1 of line 1 of tError is a number
end _ErrorHasText

function failsFor pEach
   add 1 to sTried
   return pEach + "no number"
end failsFor

on TestErrorsAfterSortAndFilter
   local tX
   put 0 into sTried
   put "b,a" into tX
   try
      sort items of tX by failsFor(each)
   end try
   TestAssert "the sort has asked", sTried > 0
   _ErrorHasText "a sort whose function fails"

   put 0 into sTried
   try
      filter items of tX where failsFor(each)
   end try
   TestAssert "the filter has asked", sTried > 0
   _ErrorHasText "a filter whose function fails"

   put 0 into sTried
   put "b" into tX["b"]
   try
      filter elements of tX where failsFor(each)
   end try
   TestAssert "the filter of an array has asked", sTried > 0
   _ErrorHasText "a filter of an array whose function fails"
end TestErrorsAfterSortAndFilter

on TestErrorsAfterCards
   local tX
   create stack "Cards"
   set the defaultStack to "Cards"
   create card
   put 0 into sTried
   try
      sort cards of stack "Cards" by failsFor(the short name of this card)
   end try
   TestAssert "the sort of cards has asked", sTried > 0
   _ErrorHasText "a sort of cards whose function fails"

   put 0 into sTried
   try
      mark cards where failsFor(1)
   end try
   TestAssert "the mark has asked", sTried > 0
   _ErrorHasText "a mark whose function fails"

   create field "there"
   find "nothing" in field "none"
   _ErrorHasText "a find in a field that is not there"
   find "nothing" in field "there"
   _ErrorHasText "a find of what is not there"
   put "nothing" into field "there"
   find "nothing" in field "there"
   _ErrorHasText "a find"
end TestErrorsAfterCards

on TestErrorsAfterObjects
   local tX, tError
   create stack "Objects"
   set the defaultStack to "Objects"
   create button "a"
   create graphic "g"
   create group "all"

   get there is a button "none"
   _ErrorHasText "there is a"
   get exists(button "none")
   _ErrorHasText "exists"

   put "red" into tX["backColor"]
   put "none" into tX["lineSize"]
   put "none" into tX["id"]
   set the properties of button "a" to tX
   _ErrorHasText "setting properties, some of them wrong"
   get the properties of button "a"
   _ErrorHasText "the properties"

   put 3 into tX["type"]
   put "x" into tX["ramp"]
   try
      set the fillGradient of graphic "g" to tX
   end try
   _ErrorHasText "a gradient with wrong values"
   get the fillGradient of graphic "g"
   _ErrorHasText "the fillGradient"

   set the disabled of group "all" to true
   _ErrorHasText "disabling a group"

   try
      set the behavior of button "a" to "button" && quote & "none" & quote
   catch tError
   end try
   _ErrorHasText "a behavior that is not there"

   try
      go stack "there is none of this name"
   catch tError
   end try
   _ErrorHasText "going to a stack that is not there"

   put "group" && quote & "none" & quote into tX
   try
      create button "b" in tX
   catch tError
   end try
   _ErrorHasText "creating in a group that is not there"
end TestErrorsAfterObjects

on TestErrorsAfterText
   local tX, tError, tText
   get merge("[[1 +]]<?put (?>[[failsFor(1)]]")
   _ErrorHasText "a merge of what does not compile, and of what fails"
   put "a" && quote & "b" into tText
   get token 2 of tText
   _ErrorHasText "a token without its end"
   repeat for each token tX in tText
   end repeat
   _ErrorHasText "each token without its end"
   convert "no date" to seconds
   _ErrorHasText "a convert of what is no date"
   try
      do "put ("
   catch tError
   end try
   _ErrorHasText "a do of what does not compile"
   try
      send ("failsFor 1," && quote & ", 2 +") to me
   catch tError
   end try
   _ErrorHasText "a send with parameters that do not compile"
end TestErrorsAfterText

on TestErrorsAfterStatementsThatAreTried
   -- (the words of these can be read in more than one way: the first is only tried)
   local tScripts, tScript, tError, tTimes
   put "get the microseconds" & return & \
         "beep 0" & return & \
         "convert it to seconds" & return & \
         "get the noSuchProperty of the templateButton" & return & \
         "stop editing" & return & \
         "put empty into tA; union tA with tA" & return & \
         "put empty into tA; filter tA with 1" & return & \
         "select empty" & return & \
         "copy" into tScripts
   repeat for each line tScript in tScripts
      add 1 to tTimes
      replace ";" with return in tScript
      try
         do tScript
      catch tError
      end try
      _ErrorHasText tTimes && "a statement:" && line 1 of tScript
   end repeat
end TestErrorsAfterStatementsThatAreTried
