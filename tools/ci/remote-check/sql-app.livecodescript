script "RemoteCheckSqlApp"
-- An application script of tools/ci/remote_check.py's own (check_sql):
-- a database kept with remoteDb and the remoteSql handlers, as an
-- application keeps one, and what a check needs to look at it from
-- outside. Not part of the kit.

constant kSteps = "CREATE TABLE items (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, count INTEGER NOT NULL CHECK (count >= 0))|ALTER TABLE items ADD COLUMN note TEXT"

-- the shop's tables, by steps
private command shopReady
   local tSteps
   set the itemDelimiter to "|"
   put item 1 of kSteps into tSteps[1]
   put item 2 of kSteps into tSteps[2]
   set the itemDelimiter to comma
   remoteSqlMigrate remoteDb("shop"), tSteps
end shopReady

function setUp
   local tSteps
   set the itemDelimiter to "|"
   put item 1 of kSteps into tSteps[1]
   put item 2 of kSteps into tSteps[2]
   set the itemDelimiter to comma
   remoteSqlMigrate remoteDb("shop"), tSteps
   return the result
end setUp

function addItem pName, pCount, pNote
   local tDb, tError
   shopReady
   put remoteDb("shop") into tDb
   try
      remoteSqlRun tDb, "INSERT INTO items (name, count, note) VALUES (:1, :2, :3)", pName, pCount, pNote
   catch tError
      if tError contains "UNIQUE constraint failed" then remoteFail "exists", "There is an item of that name."
      if tError contains "CHECK constraint failed" then remoteFail "bad_count", "A count is 0 or more."
      throw tError
   end try
   return remoteSqlLastId(tDb)
end addItem

-- the values as an array, by number
function addByArray pName, pCount
   local tValues, tDb
   shopReady
   put remoteDb("shop") into tDb
   put pName into tValues[1]
   put pCount into tValues[2]
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, :2)", tValues
   return remoteSqlLastId(tDb)
end addByArray

function items
   shopReady
   return remoteSqlRows(remoteDb("shop"), "SELECT id, name, count, note, length(name) AS chars FROM items ORDER BY id")
end items

function item pId
   shopReady
   return remoteSqlRow(remoteDb("shop"), "SELECT id, name, count, note FROM items WHERE id = :1", pId)
end item

function countItems
   shopReady
   return remoteSqlValue(remoteDb("shop"), "SELECT COUNT(*) FROM items")
end countItems

-- (LIKE takes a value's % and _ as its own: instr finds the text as
-- it is)
function findText pText
   shopReady
   return remoteSqlRows(remoteDb("shop"), "SELECT name FROM items WHERE instr(name, :1) > 0 ORDER BY name LIMIT :2", pText, 50)
end findText

-- one statement for a change that depends on what is there
function take pId, pCount
   shopReady
   remoteSqlRun remoteDb("shop"), "UPDATE items SET count = count - :2 WHERE id = :1 AND count >= :2", pId, pCount
   return the result
end take

-- a count read, then written: safe only in a transaction
function takeSlowly pId
   local tDb, tCount
   shopReady
   put remoteDb("shop") into tDb
   remoteSqlBegin tDb
   put remoteSqlValue(tDb, "SELECT count FROM items WHERE id = :1", pId) into tCount
   if tCount < 1 then
      remoteSqlRollback tDb
      return false
   end if
   wait 20 milliseconds
   remoteSqlRun tDb, "UPDATE items SET count = :2 WHERE id = :1", pId, tCount - 1
   remoteSqlCommit tDb
   return true
end takeSlowly

function addTwo pFirst, pSecond, pHow
   local tDb
   shopReady
   put remoteDb("shop") into tDb
   remoteSqlBegin tDb
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, 1)", pFirst
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, 1)", pSecond
   switch pHow
      case "commit"
         remoteSqlCommit tDb
         break
      case "rollback"
         remoteSqlRollback tDb
         break
      case "throw"
         throw "a check's error, on purpose"
      case "fail"
         remoteFail "on_purpose", "A failure on purpose."
   end switch
   return pHow
end addTwo

function badSql
   shopReady
   return remoteSqlRows(remoteDb("shop"), "SELECT * FROM no_such_table WHERE x = :1", "secret-looking-value")
end badSql

-- what the library throws for what it cannot take
function refusals
   local tOut, tError, tDb, tName, tNested
   shopReady
   put remoteDb("shop") into tDb
   repeat for each item tName in "Shop,../shop,,a b,x234567890123456789012345678901234"
      try
         get remoteDb(tName)
         put "none" & return after tOut
      catch tError
         put tError & return after tOut
      end try
   end repeat
   try
      get remoteSqlRows(tDb + 100, "SELECT 1")
      put "none" & return after tOut
   catch tError
      put tError & return after tOut
   end try
   try
      get remoteSqlRows(tDb, empty)
      put "none" & return after tOut
   catch tError
      put tError & return after tOut
   end try
   try
      put "x" into tNested[1]["inner"]
      get remoteSqlRows(tDb, "SELECT :1", tNested)
      put "none" & return after tOut
   catch tError
      put tError & return after tOut
   end try
   try
      remoteSqlMigrate tDb, "CREATE TABLE x (y)"
      put "none" & return after tOut
   catch tError
      put tError & return after tOut
   end try
   return tOut
end refusals

-- migrations of another database, as the check gives them
function migrate pDb, pSteps
   remoteSqlMigrate remoteDb(pDb), pSteps
   return the result
end migrate

function migrations pDb
   return remoteSqlRows(remoteDb(pDb), "SELECT step, sha, at FROM remote_migrations ORDER BY step")
end migrations

function tables pDb
   return remoteSqlRows(remoteDb(pDb), "SELECT name FROM sqlite_master WHERE type = 'table' ORDER BY name")
end tables

function rowsOf pDb, pTable
   return remoteSqlValue(remoteDb(pDb), "SELECT COUNT(*) FROM " & pTable)
end rowsOf

function backUp
   return base64Encode(remoteDbBackup("shop"))
end backUp

function putBack pData
   remoteDbRestore "shop", base64Decode(pData)
   return true
end putBack

-- a rollback ends the transaction: what is written after it is kept,
-- and another can begin
function rollThenWrite pFirst, pSecond, pThird
   local tDb
   shopReady
   put remoteDb("shop") into tDb
   remoteSqlBegin tDb
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, 1)", pFirst
   remoteSqlRollback tDb
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, 1)", pSecond
   remoteSqlBegin tDb
   remoteSqlRun tDb, "INSERT INTO items (name, count) VALUES (:1, 1)", pThird
   remoteSqlCommit tDb
   return true
end rollThenWrite

-- a migration refused, caught, and the request goes on to write
function migrateThenWrite pDb, pSteps, pTable
   local tError
   try
      remoteSqlMigrate remoteDb(pDb), pSteps
      put "migrated" into tError
   catch tError
   end try
   remoteSqlRun remoteDb(pDb), "INSERT INTO " & pTable & " VALUES ('after')"
   return tError
end migrateThenWrite

-- a row written and the database backed up, in one request
function addAndBackUp pName
   shopReady
   remoteSqlRun remoteDb("shop"), "INSERT INTO items (name, count) VALUES (:1, 1)", pName
   return base64Encode(remoteDbBackup("shop"))
end addAndBackUp

-- a backup put back in a request that had the database open: what it
-- reads after is the one put back
function putBackAndCount pData
   shopReady
   remoteDbRestore "shop", base64Decode(pData)
   return remoteSqlValue(remoteDb("shop"), "SELECT COUNT(*) FROM items")
end putBackAndCount
