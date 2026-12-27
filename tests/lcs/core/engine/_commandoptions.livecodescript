script "_commandOptions"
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
Run by commandargs.livecodescript in an engine of its own, with options that
the engine takes for itself among its arguments. It writes what the script
gets: $1 and on, less the options, then the commandArguments, which have all.
The first of the $ variables is the path of this stack, so its name is written.
*/

on startup
   local tOutput, tNumber

   set the itemDelimiter to slash
   put item -1 of $1 into tOutput
   repeat with tNumber = 2 to $# - 1
      put "/" & value("$" & tNumber) after tOutput
   end repeat
   put return after tOutput

   repeat for each element tArgument in the commandArguments
      put item -1 of tArgument & "/" after tOutput
   end repeat

   write tOutput & return to stdout
   quit 0
end startup
