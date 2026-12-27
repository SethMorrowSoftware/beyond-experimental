script "CoreEngineWidgetWords"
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
What scripts tell a widget: "go back", "go forward", "launch url" and "do ...
in widget", which the browser widget answers, and "popup widget".
*/

constant kKind = "com.livecode.lcs_tests.core.engine_lcb.widget_words"

on TestSetup
   TestSkipIfNot "lcb"
   TestLoadAuxiliaryExtension "_widget_words"
end TestSetup

on TestTearDown
   if there is a stack "WidgetWords" then
      delete stack "WidgetWords"
   end if
end TestTearDown

private command __MakeStack
   create stack "WidgetWords"
   set the defaultStack to "WidgetWords"
end __MakeStack

on TestWordsForAWidget
   __MakeStack
   create widget "W" as kKind
   TestAssertIs "nothing at first", the heard of widget "W", empty
   go back in widget "W"
   go forward in widget "W"
   launch url "http://example.invalid/a" in widget "W"
   do "window.close()" in widget "W"
   -- (a widget hears them once the script waits)
   wait 0 milliseconds with messages
   TestAssertIs "what it heard, in order", the heard of widget "W", \
         "back;forward;launch http://example.invalid/a;do window.close();"
end TestWordsForAWidget

on TestWordsForAWidgetThatIsNotLoaded
   -- (these ended the engine)
   local tError
   __MakeStack
   create widget "N" as "com.livecode.lcs_tests.no_such_widget"
   try
      go back in widget "N"
      go forward in widget "N"
      launch url "http://example.invalid/a" in widget "N"
      do "window.close()" in widget "N"
      wait 0 milliseconds with messages
   catch tError
   end try
   TestAssertIs "nothing happens", tError, empty
end TestWordsForAWidgetThatIsNotLoaded

on TestPopupWidget
   TestSkipIfNot "desktop"
   local tResult, tProperties
   __MakeStack
   popup widget kKind at 10,10
   put the result into tResult
   TestAssertIs "its answer", it & "/" & tResult, "popped up: nothing given/"

   put "this one" into tProperties["answer"]
   popup widget kKind at 10,10 with properties tProperties
   put the result into tResult
   TestAssertIs "with a property", it & "/" & tResult, "popped up: this one/"

   put empty into tProperties["answer"]
   popup widget kKind at 10,10 with properties tProperties
   put the result into tResult
   TestAssertIs "closed without an answer", it & "/" & tResult, "/Cancel"
end TestPopupWidget
