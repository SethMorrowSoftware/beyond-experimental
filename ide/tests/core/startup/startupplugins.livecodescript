script "IDEStartupPlugins"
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

-- OXT-Beyond: the plugins that open as the IDE starts, and the Tools
-- palette. The palette is made hidden while the splash shows, and shown at
-- the end of the start (home.livecodescript, revInternal__ShowToolsAtStart):
-- without that step no palette is there once the IDE has started. A plugin
-- that hides or closes it (Fourth World's Devolution) did so before it was
-- made, and it came back at the end of the start (bwmilby, openxtalk.org
-- p=27992); and the plugins' windows were there before the IDE's menu bar
-- (p=28031). tools/ci/ide_start_plugins_check.py starts the IDE with such
-- plugins and watches the screen.

constant kPlugin = "IDEStartupPluginsTest"
local sTools, sMenuBar, sVisible, sMode, sBlend, sBarBlend, sTool

on TestSetup
   put revIDEPaletteToStackName("tools") into sTools
   put revIDEPaletteToStackName("menubar") into sMenuBar
   put the visible of stack sTools into sVisible
   put the mode of stack sTools into sMode
   put the blendLevel of stack sTools into sBlend
   put the blendLevel of stack sMenuBar into sBarBlend
   put the tool into sTool
end TestSetup

on TestTeardown
   set the cREVLaunching of stack "Home" to false
   if there is a stack kPlugin then delete stack kPlugin
   if there is a file __File() then delete file __File()
   revIDEUpdatePlugins
   if sMode is 0 then
      close stack sTools
   else if sMode is not the mode of stack sTools then
      palette stack sTools
   end if
   set the visible of stack sTools to sVisible
   set the blendLevel of stack sTools to sBlend
   set the blendLevel of stack sMenuBar to sBarBlend
   choose sTool
end TestTeardown

private function __File
   return revEnvironmentUserPluginsPath() & slash & kPlugin & ".oxtstack"
end __File

-- A plugin whose openStack does pScript, set to open as the IDE starts
private command __MakePlugin pScript
   if there is no folder revEnvironmentUserPluginsPath() then
      create folder revEnvironmentUserPluginsPath()
   end if
   lock messages
   create invisible stack kPlugin
   set the cREVLoadInfo["load"] of stack kPlugin to "startup"
   set the cREVLoadInfo["mode"] of stack kPlugin to "palette"
   set the visible of stack kPlugin to true
   set the script of stack kPlugin to "global gIDEStartupPluginsTest" & return & \
         "on openStack" & return & pScript & return & "end openStack"
   save stack kPlugin as __File()
   delete stack kPlugin
   unlock messages
   revIDEUpdatePlugins
end __MakePlugin

-- The start of the IDE from the Tools palette's making, without the splash
private command __Start
   global gIDEStartupPluginsTest
   put empty into gIDEStartupPluginsTest
   set the cREVLaunching of stack "Home" to true
   close stack sTools
   set the visible of stack sTools to true
   set the blendLevel of stack sMenuBar to 99
   dispatch "revInternal__InitialiseTools" to stack "Home"
   dispatch "revInternal__OpenStartupPlugIns" to stack "Home"
end __Start

private command __EndStart
   set the cREVLaunching of stack "Home" to false
   dispatch "revInternal__ShowToolsAtStart" to stack "Home"
end __EndStart

private function __Tools
   return the mode of stack sTools & comma & the visible of stack sTools & comma & the blendLevel of stack sTools
end __Tools

private command __Expect pWhat, pExpected, pActual
   TestAssert pWhat, pActual is pExpected
   if pActual is not pExpected then TestDiagnostic "expected" && pExpected & ", got" && pActual
end __Expect

-- With no plugin: hidden until the end of the start, then shown and solid
on TestToolsShownAtTheEndOfTheStart
   local tMode
   __Start
   __Expect "the Tools palette is hidden while the IDE starts", "false,99", item 2 to 3 of __Tools()
   __Expect "the menu bar waits for the end of the start", 99, the blendLevel of stack sMenuBar
   __EndStart
   __Expect "the Tools palette is shown, and solid", "true,0", item 2 to 3 of __Tools()
   put item 1 of __Tools() into tMode
   TestAssert "and open", tMode is 3 or tMode is 4
end TestToolsShownAtTheEndOfTheStart

-- With a plugin that has nothing to do with it: the same, and what was
-- there as the plugin opened: the menu bar on the screen, the palette made
on TestAPluginOpensAfterTheMenuBar
   global gIDEStartupPluginsTest
   __MakePlugin "put the blendLevel of stack" && quote & sMenuBar & quote && "& comma & (the mode of stack" && \
         quote & sTools & quote && "> 0) into gIDEStartupPluginsTest"
   __Start
   TestAssert "the plugin opened", the mode of stack kPlugin is 4
   __Expect "the menu bar was solid and the Tools palette made before it", "0,true", gIDEStartupPluginsTest
   __EndStart
   __Expect "the Tools palette is shown, and solid", "true,0", item 2 to 3 of __Tools()
end TestAPluginOpensAfterTheMenuBar

on TestAPluginThatHidesTools
   __MakePlugin "hide stack" && quote & sTools & quote
   __Start
   __EndStart
   __Expect "the Tools palette stays hidden, and would be solid", "false,0", item 2 to 3 of __Tools()
   revIDEOpenPalette "tools"
   __Expect "Tools > Tools Palette shows it, solid", "true,0", item 2 to 3 of __Tools()
end TestAPluginThatHidesTools

on TestAPluginThatClosesTools
   __MakePlugin "close stack" && quote & sTools & quote
   __Start
   __EndStart
   __Expect "the Tools palette stays closed", 0, item 1 of __Tools()
   revIDEOpenPalette "tools"
   __Expect "Tools > Tools Palette shows it, solid", "true,0", item 2 to 3 of __Tools()
end TestAPluginThatClosesTools

-- One that hides it a little after it opened, while the splash still shows
on TestAPluginThatHidesToolsLater
   __MakePlugin empty
   __Start
   hide stack sTools
   __EndStart
   __Expect "the Tools palette stays hidden", "false,0", item 2 to 3 of __Tools()
end TestAPluginThatHidesToolsLater

-- The next start is one of its own
on TestTheNextStartShowsTools
   __MakePlugin "hide stack" && quote & sTools & quote
   __Start
   __EndStart
   delete stack kPlugin
   delete file __File()
   revIDEUpdatePlugins
   __Start
   __EndStart
   __Expect "without the plugin the Tools palette is shown again", "true,0", item 2 to 3 of __Tools()
end TestTheNextStartShowsTools

-- A front script inserted by a plugin as it opens stays behind the IDE's
-- own, as when the plugins opened before those were inserted
on TestAPluginsFrontScriptStaysBehindTheIDEs
   local tFront, tPlugin, tIDE
   __MakePlugin "insert the script of me into front"
   __Start
   __EndStart
   put the frontScripts into tFront
   put lineOffset(kPlugin, tFront) into tPlugin
   put max(lineOffset("revFrontScriptLibrary", tFront), lineOffset("revShortCutsLibrary", tFront)) into tIDE
   TestAssert "the plugin's front script is there", tPlugin > 0
   TestAssert "behind the IDE's", tIDE > 0 and tIDE < tPlugin
   if tIDE is 0 or tIDE >= tPlugin then TestDiagnostic replaceText(tFront, return, " | ")
   remove the script of stack kPlugin from front
end TestAPluginsFrontScriptStaysBehindTheIDEs

-- A plugin that cannot be opened keeps no other step from being taken
on TestAPluginThatFails
   __MakePlugin "throw" && quote & "no" & quote
   __Start
   __EndStart
   __Expect "the Tools palette is shown, and solid", "true,0", item 2 to 3 of __Tools()
end TestAPluginThatFails
