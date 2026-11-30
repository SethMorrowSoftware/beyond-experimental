script "TestDocsUpdate"
-- OXT-Beyond: tests of how the docs parser
-- (ide-support/revdocsparser.livecodescript) writes a library's entries
-- into a docs database (revDocsUpdateDatabase), as the IDE writes an
-- extension's docs into its docs cache and the docs builder writes the
-- distributed api.sqlite. Each entry's UPDATE read the whole table, which
-- has no index, so writing the docs of the extensions it ships into a new
-- cache took 4.4 seconds of the web IDE's first launch. A library with no
-- entry under its API yet now has its entries inserted without those
-- UPDATEs, and the database it writes must be the one it wrote before, row
-- for row and byte for byte: __OldUpdateDatabase is the handler as it was,
-- and each test writes the same libraries with both and compares.

local sFolder

on TestSetup
   TestSkipIfNot "docs"
   TestSkipIfNot "database", "sqlite"
   TestLoadExternal "revdb"

   start using stack (TestGetEngineRepositoryPath() & "/ide-support/revdocsparser.livecodescript")

   put specialFolderPath("temporary") & "/oxt-docs-update-" & the milliseconds into sFolder
   create folder sFolder
   create folder (sFolder & "/new")
   create folder (sFolder & "/old")
end TestSetup

on TestTeardown
   try
      repeat for each item tConnection in revOpenDatabases()
         revCloseDatabase tConnection
      end repeat
   catch tError
   end try
   if sFolder is not empty and there is a folder sFolder then
      repeat for each item tSub in "new,old"
         repeat for each line tFile in files(sFolder & slash & tSub)
            delete file (sFolder & slash & tSub & slash & tFile)
         end repeat
         delete folder (sFolder & slash & tSub)
      end repeat
      delete folder sFolder
   end if
end TestTeardown

--------------------------------------------------------------------------------
-- Helpers

-- A library named pName, as the parser makes one: pEntries holds
-- "name,type,summary" lines, one entry each, in that order
private function __Library pName, pEntries
   local tLibraryA, tCount
   put pName into tLibraryA["display name"]
   repeat for each line tLine in pEntries
      add 1 to tCount
      put item 1 of tLine into tLibraryA["doc"][tCount]["display name"]
      put item 1 of tLine into tLibraryA["doc"][tCount]["name"]
      put item 2 of tLine into tLibraryA["doc"][tCount]["type"]
      put item 3 of tLine into tLibraryA["doc"][tCount]["summary"]
      put pName into tLibraryA["doc"][tCount]["library"]
   end repeat
   return tLibraryA
end __Library

-- Writes the library pLibraryA under API pAPI into the api.sqlite of
-- this test's folder pWhich ("new" with the parser, "old" with the
-- handler as it was), in a transaction of its own, as the IDE does
private command __Write pWhich, pAPI, pLibraryA
   local tConnection, tResult
   revDocsOpenAPIDatabase sFolder & slash & pWhich
   put the result into tConnection
   if tConnection is not a number then
      throw "unable to open" && pWhich & return & tConnection
   end if
   revExecuteSQL tConnection, "BEGIN TRANSACTION"
   if pWhich is "new" then
      revDocsUpdateDatabase tConnection, pAPI, pLibraryA
   else
      __OldUpdateDatabase tConnection, pAPI, pLibraryA
   end if
   put the result into tResult
   revExecuteSQL tConnection, "COMMIT"
   revCloseDatabase tConnection
   if tResult is not empty then
      throw "unable to write" && pLibraryA["display name"] & return & tResult
   end if
end __Write

-- Writes pLibraryA with both, so that the two databases can be compared
private command __WriteBoth pAPI, pLibraryA
   __Write "new", pAPI, pLibraryA
   __Write "old", pAPI, pLibraryA
end __WriteBoth

-- Every row of the api.sqlite in pWhich, in the table's order, with its
-- rowid and its data in hex
private function __Rows pWhich
   local tConnection, tRows
   put revOpenDatabase("sqlite", sFolder & slash & pWhich & "/api.sqlite",,,,,,) into tConnection
   put revDataFromQuery(tab, return, tConnection, \
         "SELECT rowid, api_id, library_name, entry_name, entry_type, hex(entry_data)" && \
         "FROM dictionary_data ORDER BY rowid") into tRows
   revCloseDatabase tConnection
   return tRows
end __Rows

-- How many rows of the api.sqlite in pWhich are library pLibrary's
-- entry pName of type pType
private function __Count pWhich, pLibrary, pName, pType
   local tConnection, tCount
   put revOpenDatabase("sqlite", sFolder & slash & pWhich & "/api.sqlite",,,,,,) into tConnection
   put revDataFromQuery(tab, return, tConnection, \
         "SELECT count(*) FROM dictionary_data WHERE library_name = :1 AND entry_name = :2" && \
         "AND entry_type = :3", "pLibrary", "pName", "pType") into tCount
   revCloseDatabase tConnection
   return tCount
end __Count

private function __Digest pWhich
   local tHex
   get binaryDecode("H*", md5Digest(url ("binfile:" & sFolder & slash & pWhich & "/api.sqlite")), tHex)
   return tHex
end __Digest

-- The two databases are the same, row for row and byte for byte
private command __AssertSame pLabel
   local tNew
   put __Rows("new") into tNew
   TestDiagnostic tNew
   TestAssert pLabel & ": has rows", tNew is not empty and not (tNew begins with "revdberr")
   TestAssert pLabel & ": the same rows", tNew is __Rows("old")
   TestAssert pLabel & ": the same file", __Digest("new") is __Digest("old")
end __AssertSame

-- revDocsUpdateDatabase and revDocsUpdateLibrary as they were up to
-- OXT-Beyond 0.2.8-dp.3, as LiveCode Community had them: an UPDATE for
-- every entry, and an INSERT when it found nothing
private command __OldUpdateDatabase pConnection, pAPI, pLibraryA
   local tSQL, tResult, tName, tAPIID
   put "CREATE TABLE apis(api_id integer primary key, api_name text)" into tSQL
   revExecuteSQL pConnection, tSQL
   put "UPDATE apis SET api_name = :1 WHERE api_name = :1" into tSQL
   revExecuteSQL pConnection, tSQL, "pAPI"
   put the result into tResult
   if tResult is not a number or tResult is 0 then
      put "INSERT into apis VALUES(NULL, :1)" into tSQL
      revExecuteSQL pConnection, tSQL, "pAPI"
      put the result into tResult
   end if
   if tResult is not a number then
      return "unable to open table 'apis'" & return & tResult
   end if
   put "CREATE TABLE dictionary_data(api_id integer, library_name text, entry_name text, entry_type text, entry_data blob)" into tSQL
   revExecuteSQL pConnection, tSQL
   put pLibraryA["display name"] into tName

   put "SELECT api_id FROM apis WHERE api_name = :1" into tSQL
   put revDataFromQuery(comma, return, pConnection, tSQL, "pAPI") into tAPIID
   if the result is not a number then
      return "error finding api id for" && pAPI & return & the result
   end if
   local tDocA, tDocName, tType, tEncodedData
   repeat for each element tDocA in pLibraryA["doc"]
      put tDocA["display name"] into tDocName
      put tDocA["type"] into tType
      put arrayEncode(tDocA) into tEncodedData
      put "UPDATE dictionary_data SET entry_data = :1 WHERE library_name = :2" && \
            "AND entry_name = :3 AND entry_type = :4 AND api_id = :5" into tSQL
      revExecuteSQL pConnection, tSQL, "*btEncodedData", "tName", "tDocName", "tType", "tAPIID"
      put the result into tResult
      if tResult is not a number or tResult is 0 then
         put "INSERT into dictionary_data VALUES(:1, :2, :3, :4, :5)" into tSQL
         revExecuteSQL pConnection, tSQL, "tAPIID", "tName", "tDocName", "tType", "*btEncodedData"
         put the result into tResult
      end if
      if tResult is not a number then
         return "unable to insert data for" && tName & ":" & tDocName & return & the result
      end if
   end repeat
   return empty
end __OldUpdateDatabase

-- The core dictionary, in both databases
private command __Core
   __WriteBoth "livecode_script", __Library("LiveCode Script", \
         "put,command,Puts a value" & return & "get,command,Gets a value" & return & \
         "menuPick,message,A menu item was chosen")
   __WriteBoth "livecode_builder", __Library("LiveCode Builder", "variable,statement,Declares a variable")
end __Core

--------------------------------------------------------------------------------
-- Tests

-- A new database, and a library new to one, are written as before
on TestNewLibraries
   __Core
   __AssertSame "the core libraries"
   __WriteBoth "livecode_script", __Library("Tree View", \
         "treeViewSelect,message,Sent on selection" & return & \
         "pathDelimiter,property,The delimiter" & return & \
         "pathDelimiter,message,Same name, another type" & return & \
         "put,command,A name the core has too")
   __AssertSame "a new library"
end TestNewLibraries

-- An entry twice in one library is one row, written twice, as before:
-- the UPDATE runs for the second and finds the row the first inserted
on TestAnEntryTwice
   __Core
   __WriteBoth "livecode_script", __Library("Tree View", \
         "treeViewSelect,message,The first" & return & \
         "pathDelimiter,property,The delimiter" & return & \
         "treeViewSelect,message,The second")
   __AssertSame "an entry twice"
   TestAssert "one row", __Count("new", "Tree View", "treeViewSelect", "message") is 1
   TestAssert "the other entry", __Count("new", "Tree View", "pathDelimiter", "property") is 1
end TestAnEntryTwice

-- SQLite tells entries apart by case, and so the parser still does: two
-- entries whose names only differ in case are two rows, as before
on TestNamesThatDifferInCase
   __Core
   __WriteBoth "livecode_script", __Library("Tree View", \
         "treeViewSelect,message,Lower" & return & \
         "TreeViewSelect,message,Upper" & return & \
         "treeviewselect,MESSAGE,Type in capitals")
   __AssertSame "names that differ in case"
   TestAssert "lower case", __Count("new", "Tree View", "treeViewSelect", "message") is 1
   TestAssert "upper case", __Count("new", "Tree View", "TreeViewSelect", "message") is 1
   TestAssert "the type in capitals", __Count("new", "Tree View", "treeviewselect", "MESSAGE") is 1
end TestNamesThatDifferInCase

-- A library that is in the database already is updated in place, its new
-- entries added and the ones it no longer has kept, as before
on TestALibraryAgain
   __Core
   __WriteBoth "livecode_script", __Library("Tree View", \
         "treeViewSelect,message,The first version" & return & \
         "pathDelimiter,property,The delimiter")
   __WriteBoth "livecode_script", __Library("Tree View", \
         "treeViewSelect,message,The second version" & return & \
         "treeViewCollapse,message,New in the second" & return & \
         "treeViewCollapse,message,New and twice")
   __AssertSame "a library again"
   TestAssert "updated in place", __Count("new", "Tree View", "treeViewSelect", "message") is 1
   TestAssert "the new entry once", __Count("new", "Tree View", "treeViewCollapse", "message") is 1
   TestAssert "the old entry kept", __Count("new", "Tree View", "pathDelimiter", "property") is 1
   -- and the core's own library, written again
   __WriteBoth "livecode_script", __Library("LiveCode Script", \
         "put,command,Puts a value, again" & return & "find,command,Finds a card")
   __AssertSame "the core again"
end TestALibraryAgain

-- A library of the same name under another API is a library of its own:
-- the one under the first API stays as it was
on TestTheSameNameUnderAnotherAPI
   __Core
   __WriteBoth "livecode_script", __Library("Tree View", "treeViewSelect,message,Script")
   __WriteBoth "livecode_builder", __Library("Tree View", \
         "treeViewSelect,message,Builder" & return & "treeViewSelect,message,Builder twice")
   __AssertSame "another API"
   TestAssert "a row under each API", __Count("new", "Tree View", "treeViewSelect", "message") is 2
end TestTheSameNameUnderAnotherAPI

-- A library with no entries, and entries with empty names or types
on TestEmptyEntries
   __Core
   __WriteBoth "livecode_script", __Library("Nothing", empty)
   __WriteBoth "livecode_script", __Library("Blanks", \
         ",message,No name" & return & "noType,,No type" & return & ",,Neither" & return & \
         ",message,No name again")
   __AssertSame "empty entries"
   TestAssert "an empty name once", __Count("new", "Blanks", empty, "message") is 1
end TestEmptyEntries
