script "TestRevXMLEntityAmplification"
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

-- Every revXML parse lets a document's entities expand to 1000 times the
-- size of the document read so far (once they pass libxml2's first
-- 1,000,000 bytes), so that documents 0.2.4 read, which used a large
-- entity in many places, still parse (revxml/src/xmldoc.cpp,
-- CXMLDocument::Parse). That lets a document of about a megabyte take
-- gigabytes. revXMLSetMaxEntityAmplification asks for a stricter factor,
-- for a page that parses XML from strangers; until a script uses it,
-- every document parses as before.

on TestSetup
   TestSkipIfNot "external", "revxml"
   TestLoadExternal "revxml"
end TestSetup

on TestTearDown
   -- the factor holds for the rest of the process
   revXMLSetMaxEntityAmplification 1000
   revXMLDeleteAllTrees
end TestTearDown

-- A document whose one entity of pEntitySize bytes is used pUses times
-- back to back in an attribute, where libxml2 expands it on every use
private function _Document pEntitySize, pUses
   local tEntity, tRefs
   repeat pEntitySize times
      put "x" after tEntity
   end repeat
   repeat pUses times
      put "&e;" after tRefs
   end repeat
   return "<?xml version=" & quote & "1.0" & quote & "?>" & return & \
         "<!DOCTYPE r [<!ENTITY e " & quote & tEntity & quote & ">]>" & return & \
         "<r a=" & quote & tRefs & quote & "/>"
end _Document

private function _Parses pXML
   local tTree
   put revXMLCreateTree(pXML, true, true, false) into tTree
   if tTree is an integer then
      revXMLDeleteTree tTree
      return true
   end if
   TestDiagnostic line 1 to 2 of tTree
   return false
end _Parses

on TestDefaultIsAsBefore
   TestAssert "the factor is 1000 until a script sets it", \
         revXMLMaxEntityAmplification() is 1000
   -- 5000 bytes used 300 times: 1.5 MB from about 6 KB, some 250 times
   TestAssert "a large entity used many times parses by default", \
         _Parses(_Document(5000, 300))
end TestDefaultIsAsBefore

on TestStricterFactorRefusesIt
   local tXML
   put _Document(5000, 300) into tXML
   revXMLSetMaxEntityAmplification 100
   TestAssert "setting a factor leaves the result empty", the result is empty
   TestAssert "the factor reads back", revXMLMaxEntityAmplification() is 100

   local tTree
   put revXMLCreateTree(tXML, true, true, false) into tTree
   TestAssert "a document past it is refused", tTree begins with "xmlerr"
   TestAssert "and libxml2 says why", tTree contains "amplification"

   revXMLSetMaxEntityAmplification 1000
   TestAssert "the default parses it again", _Parses(tXML)
end TestStricterFactorRefusesIt

on TestSmallExpansionsAlwaysParse
   -- libxml2 checks the factor only past the first 1,000,000 bytes of
   -- expansion, so ordinary documents parse even at a factor of 1
   revXMLSetMaxEntityAmplification 1
   TestAssert "an entity used a few times parses at a factor of 1", \
         _Parses(_Document(2000, 100))
   TestAssert "a document with no entities parses at a factor of 1", \
         _Parses("<r><a>1</a><b>2</b></r>")
end TestSmallExpansionsAlwaysParse

on TestNestedEntitiesAreRefused
   -- the "billion laughs" shape: each entity uses the one before ten times
   local tXML, tEntity, i
   put "<?xml version=" & quote & "1.0" & quote & "?>" & return & \
         "<!DOCTYPE r [<!ENTITY a0 " & quote & "lol" & quote & ">" into tXML
   repeat with i = 1 to 9
      put "<!ENTITY a" & i && quote into tEntity
      repeat 10 times
         put "&a" & (i - 1) & ";" after tEntity
      end repeat
      put tEntity & quote & ">" after tXML
   end repeat
   put "]>" & return & "<r a=" & quote & "&a9;" & quote & "/>" after tXML
   TestAssert "refused at the default", not _Parses(tXML)
end TestNestedEntitiesAreRefused

on TestBadFactors
   revXMLSetMaxEntityAmplification 50
   local tBad
   repeat for each item tBad in "0,1001,-5,5.5,abc,,1e3,99999999"
      revXMLSetMaxEntityAmplification tBad
      TestAssert "factor" && quote & tBad & quote && "is refused", \
            the result begins with "xmlerr"
   end repeat
   TestAssert "and the factor is as it was", revXMLMaxEntityAmplification() is 50
   revXMLSetMaxEntityAmplification " 7 "
   TestAssert "spaces around a number are allowed", \
         the result is empty and revXMLMaxEntityAmplification() is 7
end TestBadFactors
