script "CoreChunksNameAsAName"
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

// The name of an object, such as button "Last", is a name too: with it a script finds
// the object again. A player was not found that way, as the word that the engine looked
// for was "scrollbar".

private command _Start
   create invisible stack "Named"
   set the defaultStack to "Named"
end _Start

private function _IsThere pKind, pName
   local tIsThere
   do "put there is a" && pKind && "pName into tIsThere"
   return tIsThere
end _IsThere

on TestTheNameOfAnObject
   local tKind, tName
   _Start
   repeat for each item tKind in "button,field,scrollbar,player,image,graphic,group"
      do "create" && tKind && quote & "a b" & quote
      do "put the name of" && tKind && quote & "a b" & quote && "into tName"
      TestAssertIs "the name of a" && tKind, tName, tKind && quote & "a b" & quote
      TestAssert "   is a name of it", _IsThere(tKind, tName)
      TestAssert "   and of a control", _IsThere("control", tName)
      TestAssert "   also in capital letters", _IsThere(tKind, toUpper(tName))
      TestAssert "   but not with another name in it", \
            not _IsThere(tKind, tKind && quote & "a c" & quote)
   end repeat
end TestTheNameOfAnObject

on TestTheNameOfAnotherKind
   _Start
   create button "a"
   create field "a"
   create player "a"
   create scrollbar "a"
   TestAssert "the name of a field is none of a button", not _IsThere("button", the name of field "a")
   TestAssert "the name of a button is none of a field", not _IsThere("field", the name of button "a")
   TestAssert "the name of a button is none of a player", not _IsThere("player", the name of button "a")

   -- As it always was
   TestAssert "a player answers to the name of a scrollbar", _IsThere("player", the name of scrollbar "a")
   TestAssert "a scrollbar answers to that of anything", _IsThere("scrollbar", the name of button "a")
end TestTheNameOfAnotherKind
