script "IDEExtensionManagerUninstallStacks"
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

-- OXT-Beyond: uninstalling a script library takes its stack out of
-- memory, so installing it again, or a newer version (which uninstalls
-- the older one first), loads the new file. The stack stayed in memory
-- after its files were deleted: installing it again met a stack of the
-- same name, the IDE asked whether to save or purge it, and the library
-- in use was the old one until the IDE was started again (bwmilby, forum,
-- 2026-12-05, on Tools > Components... in OXT-Beyond Experimental, which
-- installs through revIDEExtensionInstall).

constant kName = "oxtTestUninstallStacks"

on TestTeardown
   if revIDEExtensionProperty(kName, "status") is not empty then
      revIDEExtensionUninstall kName
   end if
   if there is a stack kName then
      delete stack kName
   end if
end TestTeardown

-- A package of the script library, version pVersion, made as the
-- Extension Builder makes one; its function oxtTestUninstallStacksPing
-- returns its version
private function __Package pVersion
   local tFolder, tPackage, tManifest, tScript
   put specialFolderPath("temporary") & "/oxt_test_uninstallstacks" into tFolder
   if there is not a folder tFolder then create folder tFolder
   put tFolder & "/" & kName & "-" & pVersion & ".lce" into tPackage
   if there is a file tPackage then delete file tPackage
   put "<package version=" & quote & "0.0" & quote & ">" & return & \
         "  <name>" & kName & "</name>" & return & \
         "  <title>" & kName & "</title>" & return & \
         "  <author>OXT-Beyond tests</author>" & return & \
         "  <version>" & pVersion & "</version>" & return & \
         "  <type>library</type>" & return & \
         "  <license>community</license>" & return & \
         "</package>" & return into tManifest
   -- (in the back scripts while it is loaded, as the xTalk Suite's
   -- packages put a script library)
   put "script " & quote & kName & quote & return & \
         "on extensionInitialize" & return & \
         "   if the target is not me then pass extensionInitialize" & return & \
         "   insert the script of me into back" & return & \
         "end extensionInitialize" & return & \
         "on extensionFinalize" & return & \
         "   if the target is not me then pass extensionFinalize" & return & \
         "   remove the script of me from back" & return & \
         "end extensionFinalize" & return & \
         "function " & kName & "Ping" & return & \
         "   return " & quote & pVersion & quote & return & \
         "end " & kName & "Ping" & return into tScript
   revZipOpenArchive tPackage, "write"
   revZipAddItemWithData tPackage, "manifest.xml", "tManifest"
   revZipAddItemWithData tPackage, kName & ".livecodescript", "tScript"
   revZipCloseArchive tPackage
   return tPackage
end __Package

private function __Ping
   local tValue
   try
      put value(kName & "Ping()") into tValue
   catch tValue
      return "(no library)"
   end try
   return tValue
end __Ping

on TestUninstallThenUpgrade
   local tOld, tNew, tPath
   put __Package("1.0.0") into tOld
   put __Package("1.0.1") into tNew
   TestAssert "the test packages were made", there is a file tOld and there is a file tNew

   revIDEExtensionInstall tOld
   TestAssert "version 1.0.0 installs", revIDEExtensionProperty(kName, "status") is "installed"
   TestAssert "its stack is in memory", there is a stack kName
   TestAssert "its library is in use", __Ping() is "1.0.0"

   revIDEExtensionUninstall kName
   TestAssert "an uninstalled library's stack is out of memory", there is not a stack kName
   if there is a stack kName then
      -- (the old behaviour: installing again would stop at the IDE's
      -- question about the stack in memory, so it is not tried)
      TestSkip "installing again and upgrading", "the stack stayed in memory"
      exit TestUninstallThenUpgrade
   end if

   revIDEExtensionInstall tOld
   TestAssert "version 1.0.0 installs again", revIDEExtensionProperty(kName, "status") is "installed"
   TestAssert "and is in use", __Ping() is "1.0.0"

   revIDEExtensionInstall tNew
   put revIDEExtensionProperty(kName, "install_path") into tPath
   TestDiagnostic "after the upgrade:" && revIDEExtensionProperty(kName, "status") && tPath && \
         the effective filename of stack kName
   TestAssert "version 1.0.1 installs over it", revIDEExtensionProperty(kName, "status") is "installed"
   TestAssert "the library in use is 1.0.1's", __Ping() is "1.0.1"
   TestAssert "its stack in memory is 1.0.1's file", \
         tPath is not empty and the effective filename of stack kName begins with tPath & slash
end TestUninstallThenUpgrade
