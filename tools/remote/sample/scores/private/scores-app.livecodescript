script "ScoresApp"
-- Beyond Remote's high scores and cloud saves: the half of a game that
-- stays on the server. A game that keeps its own high-score table can
-- be given any score by anyone who edits its file or its request; here
-- a score is taken only for a game the server saw start, from the player
-- who started it, once, and no higher than that time could have made.
-- Each player's saved game is theirs alone (remoteMine).
--
-- The game in site/index.html is a web page; a stack calls the same
-- handlers with remoteCall. The next line marks this script as one that
-- stays on the server.

-- beyond-remote: server-only

-- a game lasts this long at most, and nobody scores faster than this
constant kGameSeconds = 20
constant kMostPerSecond = 8
-- a game not ended in this time is over, and scores nothing
constant kGameLifetime = 600
constant kTopCount = 10
constant kMostSave = 65536

----------------------------------------------------------------------
-- Players

function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   get remoteUserSignIn(pName, pPassword)
   return remoteUser()
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

command signOut
   remoteSignOut
   return true
end signOut

function whoAmI
   return remoteUser()
end whoAmI

----------------------------------------------------------------------
-- Games and scores

-- A game begins: the server keeps when, and gives the game an id.
function startGame
   local tGame
   put the milliseconds into tGame["started"]
   return remoteStoreAdd(remoteMine("games"), tGame)
end startGame

-- A game ends with a score. It is taken only for a game of this player
-- that has not ended, and only as high as the time since it started
-- allows. The answer: the score, the player's best, and the place of
-- the best on the table (0 when it is not on it).
function endGame pGame, pScore
   local tGame, tSeconds, tKey, tBest, tAnswer
   remoteStoreLock remoteMine("games")
   put remoteStoreGet(remoteMine("games"), pGame) into tGame
   if tGame is not an array or tGame["ended"] is not empty then
      remoteStoreUnlock remoteMine("games")
      remoteFail "no_game", "That game was never started, or has ended."
   end if
   put the milliseconds into tGame["ended"]
   put pScore into tGame["score"]
   remoteStorePut remoteMine("games"), pGame, tGame
   remoteStoreUnlock remoteMine("games")
   put (tGame["ended"] - tGame["started"]) / 1000 into tSeconds
   if tSeconds > kGameLifetime then remoteFail "too_late", "That game is over: start another."
   if pScore > kMostPerSecond * min(tSeconds, kGameSeconds) then
      remoteFail "not_taken", "That score is more than the time allowed for."
   end if
   scForgetOldGames

   -- the player's best, by their id (a name taken again is another player)
   put remoteUserId(remoteUser()) into tKey
   remoteStoreLock "scores"
   put remoteStoreGet("scores", tKey) into tBest
   if tBest is not an array or pScore > tBest["score"] then
      put remoteUser() into tBest["name"]
      put pScore into tBest["score"]
      put the seconds into tBest["when"]
      remoteStorePut "scores", tKey, tBest
   end if
   remoteStoreUnlock "scores"
   put pScore into tAnswer["score"]
   put tBest["score"] into tAnswer["best"]
   put scPlace(tKey) into tAnswer["place"]
   return tAnswer
end endGame

-- The best scores, highest first (of two the same, the earlier first):
-- a list of name, score and when (in seconds).
function topScores
   local tAll, tKey, tLines, tLine, tTop, tCount
   put remoteStoreAll("scores") into tAll
   repeat for each key tKey in tAll
      put tAll[tKey]["score"] & tab & tAll[tKey]["when"] & tab & tKey & return after tLines
   end repeat
   -- (a sort keeps the order of lines it finds the same: by when, then
   -- by score)
   set the itemDelimiter to tab
   sort lines of tLines numeric ascending by item 2 of each
   sort lines of tLines numeric descending by item 1 of each
   repeat for each line tLine in tLines
      if tLine is empty then next repeat
      add 1 to tCount
      if tCount > kTopCount then exit repeat
      put tAll[item 3 of tLine]["name"] into tTop[tCount]["name"]
      put tAll[item 3 of tLine]["score"] into tTop[tCount]["score"]
      put tAll[item 3 of tLine]["when"] into tTop[tCount]["when"]
   end repeat
   return tTop
end topScores

-- The place of a player's best on the table, or 0.
private function scPlace pKey
   local tTop, tIndex, tMine
   put remoteStoreGet("scores", pKey) into tMine
   put topScores() into tTop
   repeat with tIndex = 1 to the number of elements of tTop
      if tTop[tIndex]["name"] is tMine["name"] and tTop[tIndex]["score"] is tMine["score"] then return tIndex
   end repeat
   return 0
end scPlace

-- A player's games that ended, or that were never ended in their
-- time, are forgotten after a while.
private command scForgetOldGames
   local tKey, tGame
   repeat for each line tKey in remoteStoreKeys(remoteMine("games"))
      put remoteStoreGet(remoteMine("games"), tKey) into tGame
      if the milliseconds - tGame["started"] > 2 * kGameLifetime * 1000 then
         remoteStoreDelete remoteMine("games"), tKey
      end if
   end repeat
end scForgetOldGames

----------------------------------------------------------------------
-- Saved games: one for each player, theirs alone

command saveGame pData
   if the number of bytes of arrayEncode(scAsArray(pData)) > kMostSave then
      remoteFail "too_big", "A saved game is 64 KB at most."
   end if
   remoteStorePut remoteMine("saves"), "game", pData
   return true
end saveGame

function loadGame
   return remoteStoreGet(remoteMine("saves"), "game")
end loadGame

private function scAsArray pData
   local tArray
   if pData is an array then return pData
   put pData into tArray[1]
   return tArray
end scAsArray
