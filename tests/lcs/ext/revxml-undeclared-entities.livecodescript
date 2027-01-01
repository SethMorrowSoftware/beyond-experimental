script "TestRevXMLUndeclaredEntities"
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

-- A reference to an entity that the document does not declare ("&nbsp;" in
-- "<a>x &nbsp; y</a>"), when bad data is parsed. Where the entity may be
-- declared in a part that is not read (the DOCTYPE names an external subset,
-- or refers to a parameter entity) it is a node of its own; elsewhere it is
-- left out and the text stays one (revxml/src/xmldoc.cpp, referenceCallback).
-- And elements with a namespace, which libxml2's own handlers put into the
-- tree.

on TestSetup
   TestSkipIfNot "external", "revxml"
   TestLoadExternal "revxml"
end TestSetup

on TestTearDown
   revXMLDeleteAllTrees
end TestTearDown

private function _TextOf pDocType, pDeclaration
   local tXML, tTree, tText
   if pDeclaration is empty then
      put "<?xml version='1.0'?>" into pDeclaration
   end if
   put pDeclaration & return & pDocType & "<a>x &nbsp; y</a>" into tXML
   put revXMLCreateTree(tXML, false, true, false) into tTree
   if tTree is not an integer then
      return "no tree:" && tTree
   end if
   put revXMLNodeContents(tTree, "/a") into tText
   revXMLDeleteTree tTree
   return tText
end _TextOf

on TestTheReferenceIsLeftOut
   TestAssertIs "no DOCTYPE", _TextOf(empty), "x  y"
   TestAssertIs "a DOCTYPE with nothing", _TextOf("<!DOCTYPE a>"), "x  y"
   TestAssertIs "one with an entity", _TextOf("<!DOCTYPE a [<!ENTITY b 'c'>]>"), "x  y"
   TestAssertIs "a parameter entity that nothing refers to", _TextOf("<!DOCTYPE a [<!ENTITY % p ''>]>"), "x  y"
   TestAssertIs "two of one name", _TextOf("<!DOCTYPE a [<!ENTITY % p ''><!ENTITY % p 'q'>]>"), "x  y"
   TestAssertIs "a document that says that it stands alone", \
         _TextOf("<!DOCTYPE a SYSTEM 'none.dtd'>", "<?xml version='1.0' standalone='yes'?>"), "x  y"
end TestTheReferenceIsLeftOut

on TestTheReferenceIsANode
   -- (the contents are those of the first node, up to the reference)
   TestAssertIs "an external subset", _TextOf("<!DOCTYPE a SYSTEM 'none.dtd'>"), "x "
   TestAssertIs "one with a public name", _TextOf("<!DOCTYPE a PUBLIC '-//A//B' 'none.dtd'>"), "x "
   TestAssertIs "a parameter entity that is referred to", _TextOf("<!DOCTYPE a [<!ENTITY % p ''> %p;]>"), "x "
   TestAssertIs "one that is not declared", _TextOf("<!DOCTYPE a [ %p; ]>"), "x "
end TestTheReferenceIsANode

on TestElementsWithANamespace
   local tXML, tTree, tCommand
   put "<r xmlns='urn:one' xmlns:t='urn:two'><t:a t:b='1' c='2'>x</t:a><d>y</d></r>" into tXML
   repeat for each item tCommand in "revXMLCreateTree,revXMLCreateTreeWithNamespaces"
      if tCommand is "revXMLCreateTree" then
         put revXMLCreateTree(tXML, true, true, false) into tTree
      else
         put revXMLCreateTreeWithNamespaces(tXML, true, true, false) into tTree
      end if
      TestAssert tCommand & ": there is a tree", tTree is an integer
      TestDiagnostic revXMLText(tTree, "/", false)
      TestAssertIs tCommand & ": its text", word 1 to -1 of revXMLText(tTree, "/", false), \
            "<r xmlns=" & quote & "urn:one" & quote & " xmlns:t=" & quote & "urn:two" & quote & \
            "><t:a t:b=" & quote & "1" & quote & " c=" & quote & "2" & quote & ">x</t:a><d>y</d></r>"
      TestAssertIs tCommand & ": the second child", revXMLNodeContents(tTree, "/r/d"), "y"
      revXMLDeleteTree tTree
   end repeat
end TestElementsWithANamespace
