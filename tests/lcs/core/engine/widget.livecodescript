script "CoreEngineWidgets"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2016 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

//////////

on TestSetup
   TestSkipIfNot "lcb"
   
   TestLoadAuxiliaryExtension "_widget"
   TestLoadAuxiliaryExtension "_widget_support"
   TestLoadAuxiliaryExtension "_widgetthrow"
end TestSetup

//////////

on TestWidgetBindErrorsDontEscape
   create stack "WidgetBindErrorTest"
   set the defaultStack to "WidgetBindErrorTest"

   local tArray
   put "foo" into tArray["$kind"]
   put empty into tArray["$state"]
   import widget from array tArray

   local tErrorIsPending
   try
      put TestWidget_MCErrorIsPending() into tErrorIsPending
   catch tError
      put true into tErrorIsPending
   end try

   TestAssert "no error lingers after widget bind failure", not tErrorIsPending

   delete stack "WidgetBindErrorTest"
end TestWidgetBindErrorsDontEscape

//////////

private command _DoTestWidgetScriptObjectAccess pMode
   set the testMode of widget "Test" to pMode

   export widget "Test" to array tVar

   TestAssertErrorDialog "no script access allowed for" && pMode, \ 
       "EE_EXTENSION_ERROR_DOMAIN"
end _DoTestWidgetScriptObjectAccess

on TestWidgetScriptObjectAccess
   create stack "WidgetScriptAccessTest"
   set the defaultStack to "WidgetScriptAccessTest"

   create widget "Test" as "com.livecode.lcs_tests.core.widget"
   set the behavior of it to the long id of me

   repeat for each item tMode in "resolve,get,set,send,post,execute"
      _DoTestWidgetScriptObjectAccess tMode
   end repeat

   delete stack "WidgetScriptAccessTest"
end TestWidgetScriptObjectAccess

-- "url" is the start of a chunk (url tAddress), and after "the" it is the name of
-- a property: of the widget, as the browser widget has one, or a custom one
on TestWidgetUrl
   create stack "WidgetUrlTest"
   set the defaultStack to "WidgetUrlTest"

   create widget "Declared" as "com.livecode.lcs_tests.core.widget"
   set the url of widget "Declared" to "http://example.com/declared"
   TestAssertIs "the widget's own url", the url of widget "Declared", "http://example.com/declared"
   TestAssertIs "is no custom property", the customKeys of widget "Declared", empty

   create widget "Custom" as "com.livecode.lcs_tests.core.notloaded"
   set the url of widget "Custom" to "http://example.com/custom"
   TestAssertIs "a custom property", the url of widget "Custom", "http://example.com/custom"
   TestAssertIs "has the name url", the customKeys of widget "Custom", "url"

   delete stack "WidgetUrlTest"
end TestWidgetUrl

-- A property of other objects that has two words, one of them from "rev" and the
-- newer one from "oxt". Of a widget it is a custom one, and keeps its first name
on TestWidgetPropertyOfTwoWords
   create stack "WidgetTwoWordsTest"
   set the defaultStack to "WidgetTwoWordsTest"

   create widget "Custom" as "com.livecode.lcs_tests.core.notloaded"
   set the revBehaviorUses of widget "Custom" to "old"
   TestAssertIs "set with the old word", the customKeys of widget "Custom", "revbehavioruses"
   TestAssertIs "read with the old word", the revBehaviorUses of widget "Custom", "old"
   TestAssertIs "read with the new word", the oxtBehaviorUses of widget "Custom", "old"
   set the oxtBehaviorUses of widget "Custom" to "new"
   TestAssertIs "set with the new word", the revBehaviorUses of widget "Custom", "new"
   TestAssertIs "is the same property", the customKeys of widget "Custom", "revbehavioruses"

   delete stack "WidgetTwoWordsTest"
end TestWidgetPropertyOfTwoWords

on TestWidgetThrowInOnCreate
   create stack "WidgetThrowOnSaveTest"
   set the defaultStack to "WidgetThrowOnSaveTest"
   
   create widget "Test" as "com.livecode.lcs_tests.core.widgetthrow"

   TestAssertErrorDialog "error dialog when widget throws in OnCreate", \
      "EE_EXTENSION_ERROR_DOMAIN"

   delete stack "WidgetThrowOnSaveTest"
end TestWidgetThrowInOnCreate

on TestWidgetRetainRep
   create stack "WidgetRetainRepTest"
   set the defaultStack to "WidgetRetainRepTest"

   local tWidget
   put "com.livecode.lcs_tests.core.widget_save" into tWidget["$kind"]
   put uuid() into tWidget["$state"]["info"]
   import widget from array tWidget

   local tOut
   export widget 1 to array tOut
   TestAssert "Rep retained in export on failed bind", tOut["$state"]["info"] is tWidget["$state"]["info"]
   
   local tPath
   put the tempName into tPath
   save stack "WidgetRetainRepTest" as tPath
   delete stack "WidgetRetainRepTest"
   
   TestLoadAuxiliaryExtension "_widget_save"
   
   go stack tPath
   
   local tInfo
   put the savedInfo of widget 1 of stack "WidgetRetainRepTest" into tInfo
   TestAssert "Rep retained in save on failed bind", tInfo is tWidget["$state"]["info"]
   
   delete stack "WidgetRetainRepTest"
   delete file tPath
end TestWidgetRetainRep

on TestWidgetDeleteUndo
   -- ensure the extension is not already loaded
   if "com.livecode.lcs_tests.core.widget_save" is \
            among the lines of the loadedExtensions then
      unload extension "com.livecode.lcs_tests.core.widget_save"
   end if

   create stack "WidgetDeleteUndo"
   set the defaultStack to "WidgetDeleteUndo"

   local tWidget
   put "com.livecode.lcs_tests.core.widget_save" into tWidget["$kind"]
   put uuid() into tWidget["$state"]["info"]
   import widget from array tWidget

   select widget 1
   delete
   undo

   local tOut
   export widget 1 to array tOut
   TestAssert "Undo on deleted unbound extension retains rep", tOut["$state"]["info"] is tWidget["$state"]["info"]
   
   select widget 1
   delete

   TestLoadAuxiliaryExtension "_widget_save"
   undo
   TestAssert "Undo on deleted unbound extension rebinds and retains rep", the savedInfo of widget 1 is tWidget["$state"]["info"]
   
   select widget 1
   delete
   undo -- replace
   TestAssert "Undo on deleted bound extension rebinds and retains rep", the savedInfo of widget 1 is tWidget["$state"]["info"]
   
   undo -- delete
   undo -- replace
   TestAssert "Undo delete/replace on deleted bound extension rebinds and retains rep", the savedInfo of widget 1 is tWidget["$state"]["info"]
   
   delete stack "WidgetDeleteUndo"
end TestWidgetDeleteUndo

on TestExportWidgetOfKindNotLoaded
   create stack "WidgetNotLoadedExportTest"
   set the defaultStack to "WidgetNotLoadedExportTest"

   -- A widget whose kind is not loaded has no implementation, and one
   -- made by script has no saved state either: exporting it crashed.
   create widget "Test" as "com.livecode.lcs_tests.core.notloaded"

   local tArray
   export widget "Test" to array tArray
   TestAssert "export of a widget whose kind is not loaded keeps its kind", \
         tArray["$kind"] is "com.livecode.lcs_tests.core.notloaded"
   TestAssert "export of a widget whose kind is not loaded has no state", \
         tArray["$state"] is empty

   delete stack "WidgetNotLoadedExportTest"
end TestExportWidgetOfKindNotLoaded
