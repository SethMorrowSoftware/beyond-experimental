script "CoreArraySetOpNotAContainer"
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
union, intersect and difference change their first array, so it must be a
variable. A name that is no variable (in the message box, or in a do, "a"
in "union a with b" when there is no variable a) is read as a literal, and
the engine crashed on it (QC 23415; neville, openxtalk.org p=27561). It is
now an error, as for any other destination that is not a container. These
tests are in a file of their own: on an engine with the crash, the crash
ends the file's run.
*/

private function _ErrorOf pStatement
   local tError
   try
      do pStatement
   catch tError
   end try
   return tError
end _ErrorOf

on TestSetOpOnANameThatIsNoVariableIsAnError
   local tStatement
   repeat for each line tStatement in \
         "union a with b" & return & \
         "intersect a with b" & return & \
         "difference a with b" & return & \
         "symmetric difference a with b" & return & \
         "union a with b recursively" & return & \
         "intersect a with b recursively"
      TestAssert tStatement && "is an error, not a crash", \
            _ErrorOf(tStatement) is not empty
   end repeat
end TestSetOpOnANameThatIsNoVariableIsAnError

on TestSetOpOnALiteralIsAnError
   TestAssert "a quoted literal is an error", \
         _ErrorOf("union " & quote & "a" & quote & " with b") is not empty
end TestSetOpOnALiteralIsAnError

on TestSetOpOnAVariableAsBefore
   local tLeft, tRight
   put "x" into tLeft[1]
   put "y" into tRight[2]
   union tLeft with tRight
   TestAssert "union of variables", \
         the number of elements of tLeft is 2 and tLeft[2] is "y"

   local tOut
   put empty into tLeft
   put "x" into tLeft[1]
   union tLeft with tRight into tOut
   TestAssert "union into", \
         the number of elements of tOut is 2 and the number of elements of tLeft is 1
end TestSetOpOnAVariableAsBefore
