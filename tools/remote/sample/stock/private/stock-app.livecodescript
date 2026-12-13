script "StockApp"
-- Beyond Remote's fourth sample: a stock list kept in a database, the
-- half that stays on the server.
--
-- The data is in SQLite, through the database library the server engine
-- comes with (revOpenDatabase and the rest). The file is in the
-- library's data folder (remoteDataFolder), which the web server does
-- not serve.
--
-- The same script keeps its list in MySQL (or MariaDB) or PostgreSQL
-- instead, when a file "stock-database.txt" beside it says so. A line
-- for each thing, the name, a colon and the value:
--
--    kind: mysql            (or postgresql)
--    host: localhost        (host:port for a port that is not the usual)
--    database: stock
--    user: stock
--    password: the password
--
-- The file is in the private folder, which is never served, and holds
-- the one password the application needs; nothing of it is in the
-- script. Give the database's user the rights to this one database and
-- no other. The table is made the first time it is wanted.
--
-- Three things here are worth copying:
--
--   Every value a client sent reaches the database as a parameter
--   (:1, :2 ...), never as part of the SQL text, so nothing a client
--   types can be read as SQL.
--
--   A change that depends on what is there is one statement: "take 3"
--   is an UPDATE that only matches while 3 are left. Each request is a
--   process of its own, and two that take the last one at the same
--   moment cannot both have it.
--
--   Text goes in and comes out as UTF-8 (textEncode, textDecode), so a
--   name in any writing comes back as it was typed.
--
-- What stays private here is the database itself and every rule about
-- it. A client knows the names of the calls and what comes back.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kMostItems = 200
constant kMostQuantity = 1000000
constant kPageSize = 10

local sDb, sKind

-- items: a page of the list, by name. pSearch, when there is one, is
-- part of a name. Returns the items of the page, how many match, the
-- page and how many pages, and what all that match are worth.
function items pSearch, pPage
   local tArgs, tWhere, tRows, tList, tAnswer, tIndex, tPages
   put word 1 to -1 of pSearch into pSearch
   if pPage is not an integer or pPage < 1 then put 1 into pPage
   if pSearch is not empty then
      -- (% and _ mean "anything" to LIKE: a search for them is for them)
      put textEncode("%" & saLiteral(pSearch) & "%", "UTF-8") into tArgs[1]
      put " WHERE name" && saLike() into tWhere
   end if
   put saRows("SELECT COUNT(*), COALESCE(SUM(quantity), 0), COALESCE(SUM(quantity * cents), 0) FROM items" & tWhere, tArgs) into tRows
   put tRows[1][1] into tAnswer["total"]
   put tRows[1][2] into tAnswer["pieces"]
   put tRows[1][3] into tAnswer["worth"]
   put max(1, (tAnswer["total"] + kPageSize - 1) div kPageSize) into tPages
   put min(pPage, tPages) into pPage
   put pPage into tAnswer["page"]
   put tPages into tAnswer["pages"]
   put kMostItems into tAnswer["most"]
   -- (the page is a whole number, checked above: it may be written in)
   put saRows("SELECT id, name, quantity, cents FROM items" & tWhere & " ORDER BY" && saByName() & ", id LIMIT" && kPageSize \
         && "OFFSET" && (pPage - 1) * kPageSize, tArgs) into tRows
   repeat with tIndex = 1 to the number of elements of tRows
      put saItemOf(tRows[tIndex]) into tList[tIndex]
   end repeat
   put tList into tAnswer["items"]
   return tAnswer
end items

-- addItem: a new item, with how many there are and what one costs in
-- cents. A name is there once, whatever its capitals.
function addItem pName, pQuantity, pCents
   local tArgs, tDone, tRows
   put word 1 to -1 of pName into pName
   if pName is empty or matchText(pName, "[\x00-\x1f]") or pName is a number then
      remoteFail "bad_name", "A name is a line of text that is not a number."
   end if
   put textEncode(pName, "UTF-8") into tArgs[1]
   put pQuantity into tArgs[2]
   put pCents into tArgs[3]
   put the seconds into tArgs[4]
   put kMostItems into tArgs[5]
   -- (one statement: the list cannot grow past its most between a count
   -- and an insert of two requests at once)
   revExecuteSQL saDb(), "INSERT INTO items (name, quantity, cents, changed) SELECT :1," && saInt(2) & "," && saInt(3) & "," \
         && saInt(4) && saFromNothing() && "WHERE (SELECT COUNT(*) FROM items) <" && saInt(5), "tArgs"
   put the result into tDone
   if tDone is not an integer then
      -- (each database has its own words for "that name is there")
      if tDone contains "UNIQUE" or tDone contains "Duplicate entry" or tDone contains "duplicate key" then
         remoteFail "exists", "There is an item of that name already."
      end if
      throw "stock: addItem:" && tDone
   end if
   if tDone is 0 then
      remoteFail "full", "The list has" && kMostItems && "items, which is the most. Remove one first."
   end if
   put saRows("SELECT id, name, quantity, cents FROM items WHERE" && saSameName(), tArgs) into tRows
   return saItemOf(tRows[1])
end addItem

-- takeItem: pCount fewer of an item, if that many are there.
function takeItem pId, pCount
   local tArgs, tDone, tItem
   put pCount into tArgs[1]
   put pId into tArgs[2]
   put the seconds into tArgs[3]
   revExecuteSQL saDb(), "UPDATE items SET quantity = quantity -" && saInt(1) & ", changed =" && saInt(3) \
         && "WHERE id =" && saInt(2) && "AND quantity >=" && saInt(1), "tArgs"
   put the result into tDone
   if tDone is not an integer then throw "stock: takeItem:" && tDone
   put saItem(pId) into tItem
   if tDone is 0 then
      if tItem is not an array then
         remoteFail "no_item", "That item is no longer there."
      end if
      remoteFail "not_enough", "There are only" && tItem["quantity"] && "of" && tItem["name"] & "."
   end if
   return tItem
end takeItem

-- putBack: pCount more of an item.
function putBack pId, pCount
   local tArgs, tDone, tItem
   put pCount into tArgs[1]
   put pId into tArgs[2]
   put the seconds into tArgs[3]
   put kMostQuantity into tArgs[4]
   revExecuteSQL saDb(), "UPDATE items SET quantity = quantity +" && saInt(1) & ", changed =" && saInt(3) \
         && "WHERE id =" && saInt(2) && "AND quantity +" && saInt(1) && "<=" && saInt(4), "tArgs"
   put the result into tDone
   if tDone is not an integer then throw "stock: putBack:" && tDone
   put saItem(pId) into tItem
   if tDone is 0 then
      if tItem is not an array then
         remoteFail "no_item", "That item is no longer there."
      end if
      remoteFail "too_many", "No more than" && kMostQuantity && "of one item are kept."
   end if
   return tItem
end putBack

-- removeItem: the item is gone. True whether or not it was there.
function removeItem pId
   local tArgs, tDone
   put pId into tArgs[1]
   revExecuteSQL saDb(), "DELETE FROM items WHERE id =" && saInt(1), "tArgs"
   put the result into tDone
   if tDone is not an integer then throw "stock: removeItem:" && tDone
   return true
end removeItem

----------------------------------------------------------------------

-- The database, opened once in a request and made when it is not there.
-- Another request may be writing: this one waits for it, five seconds
-- at most (SQLite; the other two queue their writers themselves).
private function saDb
   local tDb, tSet, tMade
   if sDb is not empty then return sDb
   put saSettings() into tSet
   put tSet["kind"] into sKind
   switch sKind
      case "sqlite"
         put revOpenDatabase("sqlite", remoteDataFolder() & "/stock.sqlite", , , ) into tDb
         if tDb is not an integer then throw "stock: the database could not be opened:" && tDb
         revExecuteSQL tDb, "PRAGMA busy_timeout = 5000"
         revExecuteSQL tDb, "CREATE TABLE IF NOT EXISTS items (id INTEGER PRIMARY KEY AUTOINCREMENT," \
               && "name TEXT NOT NULL UNIQUE COLLATE NOCASE, quantity INTEGER NOT NULL CHECK (quantity >= 0)," \
               && "cents INTEGER NOT NULL CHECK (cents >= 0), changed INTEGER NOT NULL)"
         put the result into tMade
         break
      case "mysql"
         put revOpenDatabase("mysql", tSet["host"], tSet["database"], tSet["user"], tSet["password"]) into tDb
         if tDb is not an integer then throw "stock: the database could not be opened:" && tDb
         -- (text goes both ways as UTF-8, whatever the server's own choice)
         revExecuteSQL tDb, "SET NAMES utf8mb4"
         -- (a name is there once whatever its capitals: the collation's doing)
         revExecuteSQL tDb, "CREATE TABLE IF NOT EXISTS items (id INT AUTO_INCREMENT PRIMARY KEY," \
               && "name VARCHAR(190) NOT NULL, quantity INT NOT NULL, cents BIGINT NOT NULL, changed BIGINT NOT NULL," \
               && "UNIQUE KEY items_name (name), CHECK (quantity >= 0), CHECK (cents >= 0))" \
               && "ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci"
         put the result into tMade
         break
      case "postgresql"
         put revOpenDatabase("postgresql", tSet["host"], tSet["database"], tSet["user"], tSet["password"]) into tDb
         if tDb is not an integer then throw "stock: the database could not be opened:" && tDb
         revExecuteSQL tDb, "SET client_encoding TO 'UTF8'"
         revExecuteSQL tDb, "CREATE TABLE IF NOT EXISTS items (id SERIAL PRIMARY KEY, name TEXT NOT NULL," \
               && "quantity INTEGER NOT NULL CHECK (quantity >= 0), cents BIGINT NOT NULL CHECK (cents >= 0), changed BIGINT NOT NULL)"
         put the result into tMade
         if tMade is an integer then
            -- (a name is there once whatever its capitals)
            revExecuteSQL tDb, "CREATE UNIQUE INDEX IF NOT EXISTS items_name ON items (LOWER(name))"
            put the result into tMade
         end if
         break
   end switch
   if tMade is not an integer then
      revCloseDatabase tDb
      throw "stock: the table could not be made:" && tMade
   end if
   put tDb into sDb
   return sDb
end saDb

-- Which database, and how to reach it: "stock-database.txt" beside this
-- script, or SQLite when there is no such file. What the file says is
-- the deployer's; nothing of a request is read here.
private function saSettings
   local tFile, tSet, tLine, tName
   put "sqlite" into tSet["kind"]
   put the filename of me into tFile
   set the itemDelimiter to "/"
   put "stock-database.txt" into the last item of tFile
   if there is no file tFile then return tSet
   set the itemDelimiter to ":"
   repeat for each line tLine in textDecode(url ("binfile:" & tFile), "UTF-8")
      put word 1 to -1 of tLine into tLine
      if tLine is empty or char 1 of tLine is "#" then next repeat
      put the toLower of word 1 to -1 of item 1 of tLine into tName
      if tName is not among the items of "kind:host:database:user:password" then
         throw "stock: stock-database.txt has a line that is none of kind, host, database, user, password"
      end if
      put word 1 to -1 of item 2 to -1 of tLine into tSet[tName]
   end repeat
   put the toLower of tSet["kind"] into tSet["kind"]
   if tSet["kind"] is "mariadb" then put "mysql" into tSet["kind"]
   if tSet["kind"] is "postgres" then put "postgresql" into tSet["kind"]
   if tSet["kind"] is not among the items of "sqlite:mysql:postgresql" then
      throw "stock: stock-database.txt: the kind is sqlite, mysql or postgresql"
   end if
   if tSet["kind"] is not "sqlite" and (tSet["host"] is empty or tSet["database"] is empty or tSet["user"] is empty) then
      throw "stock: stock-database.txt: a host, a database and a user are needed"
   end if
   return tSet
end saSettings

-- The few places where the three databases want different words. The
-- values still go as parameters in every one of them.

-- Which of the three it is. (It opens the database to know: these are
-- asked before the first query of a request, too.)
private function saKind
   get saDb()
   return sKind
end saKind

-- Parameter pIndex as a whole number (a parameter arrives as text).
private function saInt pIndex
   if saKind() is "mysql" then return "CAST(:" & pIndex && "AS SIGNED)"
   if saKind() is "postgresql" then return "CAST(:" & pIndex && "AS BIGINT)"
   return "CAST(:" & pIndex && "AS INTEGER)"
end saInt

-- "contains parameter 1", whatever the capitals, with \ making % and _
-- plain (saLiteral).
private function saLike
   -- (MySQL reads \ in a quoted text itself, and uses it for LIKE unasked)
   if saKind() is "mysql" then return "LIKE :1"
   if saKind() is "postgresql" then return "ILIKE :1 ESCAPE '\'"
   return "LIKE :1 ESCAPE '\'"
end saLike

-- The order of a list by name, capitals aside.
private function saByName
   if saKind() is "mysql" then return "name"
   if saKind() is "postgresql" then return "LOWER(name)"
   return "name COLLATE NOCASE"
end saByName

-- "the name is parameter 1", capitals aside.
private function saSameName
   if saKind() is "postgresql" then return "LOWER(name) = LOWER(:1)"
   return "name = :1"
end saSameName

-- What a SELECT of values alone is taken from, before its WHERE.
private function saFromNothing
   if saKind() is "mysql" then return "FROM DUAL"
   return empty
end saFromNothing

-- The rows of a query, each an array of its columns by number. pArgs
-- holds the parameters of the SQL, when it has any.
private function saRows pSql, pArgs
   local tCursor, tRows, tCount, tColumn
   if pArgs is an array then
      put revQueryDatabase(saDb(), pSql, "pArgs") into tCursor
   else
      put revQueryDatabase(saDb(), pSql) into tCursor
   end if
   if tCursor is not an integer then throw "stock: a query failed:" && tCursor
   put 0 into tCount
   repeat until revQueryIsAtEnd(tCursor)
      add 1 to tCount
      repeat with tColumn = 1 to revDatabaseColumnCount(tCursor)
         put revDatabaseColumnNumbered(tCursor, tColumn) into tRows[tCount][tColumn]
      end repeat
      revMoveToNextRecord tCursor
   end repeat
   revCloseCursor tCursor
   return tRows
end saRows

-- An item as a client is given it, from a row of id, name, quantity,
-- cents.
private function saItemOf pRow
   local tItem
   put pRow[1] into tItem["id"]
   put textDecode(pRow[2], "UTF-8") into tItem["name"]
   put pRow[3] into tItem["quantity"]
   put pRow[4] into tItem["cents"]
   return tItem
end saItemOf

-- The item of an id; empty when there is none.
private function saItem pId
   local tArgs, tRows
   put pId into tArgs[1]
   put saRows("SELECT id, name, quantity, cents FROM items WHERE id =" && saInt(1), tArgs) into tRows
   if tRows is not an array then return empty
   return saItemOf(tRows[1])
end saItem

-- pText with what LIKE reads as "anything" made plain.
private function saLiteral pText
   replace "\" with "\\" in pText
   replace "%" with "\%" in pText
   replace "_" with "\_" in pText
   return pText
end saLiteral
