script "TestMenubarStrict"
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

-- The IDE's menu bar
-- (ide/Toolset/palettes/menubar/revmenubar.livecodescript) compiles with
-- strict compilation on (the explicitVariables): every variable declared
-- and every literal quoted. It did not (forum, bwmilby, December 2026):
-- about a dozen variables had never been declared, and a dozen messages
-- and values were named without quotes (the Dictionary's message, the
-- style "modeless", the ink "srcCopy"...), each a variable that is not
-- there. Two of those hid lines that never
-- did anything, because an undeclared variable that was never set is its
-- own name ("tLeft" < "120" is false). LiveCode's own menu bar compiles
-- this way, and the IDE's own test of its stacks
-- (ide/tests/core/scriptstatus.livecodescript) asks it of every one.
--
-- The whole script is compiled as the script of a button, with the
-- explicitVariables on and then off; a compile error is in the result of
-- setting the script, as "<error>,<line>,<column>[,<name>]" lines.

local sButton, sText

on TestSetup
   put textDecode(url ("binfile:" & TestGetIDERepositoryPath() & \
         "/Toolset/palettes/menubar/revmenubar.livecodescript"), "UTF-8") into sText
   -- (a checkout on Windows ends its lines with CR LF)
   replace numToChar(13) & numToChar(10) with return in sText
   if codepointToNum(char 1 of sText) is 65279 then delete char 1 of sText
   -- The first line is the script-only stack's "script" line; it is left
   -- empty so that the line numbers of an error are the file's
   if line 1 of sText begins with "script " then put empty into line 1 of sText
   create stack "TestMenubarStrictStack"
   set the defaultStack to "TestMenubarStrictStack"
   create button "menubar"
   put the long id of button "menubar" into sButton
end TestSetup

on TestTeardown
   set the explicitVariables to false
   if there is a stack "TestMenubarStrictStack" then delete stack "TestMenubarStrictStack"
end TestTeardown

private function __Compile pStrict
   local tResult
   set the explicitVariables to pStrict
   set the script of sButton to sText
   put the result into tResult
   set the explicitVariables to false
   if tResult is not empty then
      TestDiagnostic "compile errors (error, line, column, name):" & return & tResult
   end if
   return tResult is empty and the scriptStatus of sButton is "compiled"
end __Compile

on TestCompilesStrict
   TestAssert "the menu bar compiles with the explicitVariables on", __Compile(true)
end TestCompilesStrict

on TestCompilesAsBefore
   TestAssert "the menu bar compiles with the explicitVariables off", __Compile(false)
end TestCompilesAsBefore
