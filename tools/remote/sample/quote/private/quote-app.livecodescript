script "QuoteApp"
-- Beyond Remote's sample application: the half that stays on the server.
--
-- Nothing in this file is ever sent to a client. The clients (the web
-- page in ../site, a stack that uses the Remote library) know the names
-- remote.lc exposes and what comes back, and no more: not kMargin, not
-- the volume breaks, not how a loyalty price is worked out.
--
-- It is a sample: its one user is written here, where a real
-- application would look users up in its database. What is kept of the
-- password is remotePasswordHash's text, never the password.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that would
-- hold it (as a stack file or among the Copy Files).

-- beyond-remote: server-only

constant kMargin = 1.37
constant kSetup = 42.5
constant kLadder = "1,50,100,250,500,1000,5000"
-- (named, so that the line that uses it is not one a client might hold
-- too: remote_kit.py check looks for a private script's lines in clients)
constant kQaSlash = "/"
constant kMaxSaved = 20
-- how many lists of saved quotes are kept before the oldest go
constant kMaxSavers = 400
constant kAdaPassword = "pbkdf2-sha256$600000$84c3b3e9e04e697fcea250baf3ead8c4$2ec868a367c764367c9a826d07993915cf67ab73bf072fe0ea8f0ae5191c5f72"

-- quoteFor: a public call. pQuantity pieces of pFinish.
function quoteFor pQuantity, pFinish
   local tUnit, tQuote
   if pQuantity is not an integer or pQuantity < 1 or pQuantity > 100000 then
      remoteFail "bad_quantity", "The quantity must be a whole number from 1 to 100000."
   end if
   put qaUnitCost(pFinish) into tUnit
   put pQuantity into tQuote["quantity"]
   put pFinish into tQuote["finish"]
   put qaRound(qaPrice(pQuantity, tUnit)) into tQuote["total"]
   put qaRound(tQuote["total"] / pQuantity) into tQuote["each"]
   return tQuote
end quoteFor

-- signIn: a public call that starts a signed-in session.
function signIn pName, pPassword
   local tMatches
   -- the password is checked whatever the name, so that the time the
   -- answer takes does not say which names there are
   put remotePasswordMatches(pPassword, kAdaPassword) into tMatches
   if pName is not "ada" or not tMatches then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   remoteSignIn "ada"
   return "ada"
end signIn

command signOut
   remoteSignOut
   return true
end signOut

-- loyaltyQuote: only for a signed-in user (remote.lc exposes it so).
function loyaltyQuote pQuantity, pFinish
   local tQuote
   put quoteFor(pQuantity, pFinish) into tQuote
   put qaRound(tQuote["total"] * 0.9) into tQuote["total"]
   put qaRound(tQuote["total"] / pQuantity) into tQuote["each"]
   put remoteUser() into tQuote["customer"]
   return tQuote
end loyaltyQuote

-- priceLadder: a public call. What a few quantities of pFinish cost, so
-- that a client can show where buying more costs less each. The client
-- gets the prices; where the breaks are and why stays here.
function priceLadder pFinish
   local tUnit, tLadder, tStep, tQuantity, tTotal
   put qaUnitCost(pFinish) into tUnit
   put 0 into tStep
   repeat for each item tQuantity in kLadder
      add 1 to tStep
      put qaRound(qaPrice(tQuantity, tUnit)) into tTotal
      put tQuantity into tLadder[tStep]["quantity"]
      put tTotal into tLadder[tStep]["total"]
      put qaRound(tTotal / tQuantity) into tLadder[tStep]["each"]
   end repeat
   return tLadder
end priceLadder

-- account: only for a signed-in user. What the server knows of them.
function account
   local tAccount
   put remoteUser() into tAccount["user"]
   put "Gold customer" into tAccount["tier"]
   put 10 into tAccount["discount"]
   put the number of lines of qaSavedText() into tAccount["saved"]
   return tAccount
end account

-- saveQuote: only for a signed-in user. The loyalty quote is worked out
-- again here (a client is never trusted with a price) and kept on the
-- server, newest first, kMaxSaved at most. Returns the list.
function saveQuote pQuantity, pFinish
   local tQuote, tText, tLine
   put loyaltyQuote(pQuantity, pFinish) into tQuote
   put qaSavedText() into tText
   put the milliseconds, tQuote["quantity"], tQuote["finish"], tQuote["total"], tQuote["each"], the seconds into tLine
   if tText is empty then
      put tLine into tText
   else
      put tLine & return before tText
   end if
   put line 1 to kMaxSaved of tText into tText
   qaKeepSaved tText
   return qaSavedList(tText)
end saveQuote

-- savedQuotes: only for a signed-in user. Each has an id, quantity,
-- finish, total, each and when (the seconds). Empty when there are none.
function savedQuotes
   return qaSavedList(qaSavedText())
end savedQuotes

-- forgetQuote: only for a signed-in user. Returns the list that is left.
function forgetQuote pId
   local tText, tLine, tLeft
   put qaSavedText() into tText
   repeat for each line tLine in tText
      if item 1 of tLine is pId then next repeat
      put tLine & return after tLeft
   end repeat
   delete the last char of tLeft
   qaKeepSaved tLeft
   return qaSavedList(tLeft)
end forgetQuote

-- A handler the page does NOT expose: no client can call it.
function qaSecretFormula
   return "margin" && kMargin & ", setup" && kSetup
end qaSecretFormula

-- A handler with a mistake in it, to show that a script error tells the
-- client nothing about the script.
function brokenCall
   local tNothing
   return 1 / tNothing["none"]
end brokenCall

private function qaUnitCost pFinish
   switch pFinish
      case "plain"
         return 1.1
      case "silver"
         return 2.85
      case "gold"
         return 7.4
   end switch
   remoteFail "bad_finish", "The finish is plain, silver or gold."
end qaUnitCost

private function qaPrice pQuantity, pUnit
   local tBreak
   put 1 into tBreak
   if pQuantity >= 100 then put 0.92 into tBreak
   if pQuantity >= 1000 then put 0.81 into tBreak
   return kSetup + pQuantity * pUnit * kMargin * tBreak
end qaPrice

private function qaRound pAmount
   return format("%.2f", pAmount) + 0
end qaRound

----------------------------------------------------------------------
-- The saved quotes: data that never leaves the server but as answers.
--
-- A real application keeps them in its database, by user. This sample
-- has one user, and is put on public servers where every visitor signs
-- in as ada, so it keeps a list for each address a visitor calls from:
-- nobody finds a stranger's quotes in their own. Each list is a small
-- text file (a line a quote, its parts between commas) in "saved" beside this script, a folder no web server hands
-- out, and only kMaxSavers of them are kept.

private function qaSavedFolder
   local tFolder
   put the filename of me into tFolder
   set the itemDelimiter to kQaSlash
   put "saved" into the last item of tFolder
   if there is no folder tFolder then
      qaPrivately true
      create folder tFolder
      qaPrivately false
   end if
   if there is no folder tFolder then
      remoteFail "no_storage", "Quotes cannot be saved on this server."
   end if
   return tFolder
end qaSavedFolder

-- The file of the user's list. Its name is a digest, so that neither
-- the user's name nor an address is ever part of a path.
private function qaSavedFile
   local tDigest, tHex
   put sha1Digest(remoteUser() & return & $_SERVER["REMOTE_ADDR"]) into tDigest
   get binaryDecode("H*", tDigest, tHex)
   return qaSavedFolder() & "/" & tHex & ".txt"
end qaSavedFile

private function qaSavedText
   local tFile, tText, tLine, tGood
   put qaSavedFile() into tFile
   if there is no file tFile then return empty
   put url ("file:" & tFile) into tText
   -- a line that is not six items of the right kind is not a quote
   repeat for each line tLine in tText
      if the number of items of tLine is not 6 then next repeat
      if item 2 of tLine is not an integer or item 4 of tLine is not a number then next repeat
      put tLine & return after tGood
   end repeat
   delete the last char of tGood
   return tGood
end qaSavedText

private command qaKeepSaved pText
   local tFile
   put qaSavedFile() into tFile
   if pText is empty then
      if there is a file tFile then delete file tFile
      exit qaKeepSaved
   end if
   if there is no file tFile then qaThinSaved
   qaPrivately true
   put pText into url ("file:" & tFile)
   get the result
   qaPrivately false
   if it is not empty then
      remoteFail "no_storage", "Quotes cannot be saved on this server."
   end if
end qaKeepSaved

-- Before a new list is started: when kMaxSavers are kept already, the
-- ones that have been left alone longest go.
private command qaThinSaved
   local tFolder, tFiles, tLine, tByAge, tExtra
   put qaSavedFolder() into tFolder
   put files(tFolder, "detailed") into tFiles
   if the number of lines of tFiles < kMaxSavers then exit qaThinSaved
   repeat for each line tLine in tFiles
      if item 1 of tLine ends with ".txt" then
         put item 5 of tLine && urlDecode(item 1 of tLine) & return after tByAge
      end if
   end repeat
   delete the last char of tByAge
   sort lines of tByAge numeric by word 1 of each
   put the number of lines of tByAge - kMaxSavers + 20 into tExtra
   repeat for each line tLine in line 1 to tExtra of tByAge
      delete file (tFolder & "/" & word 2 of tLine)
   end repeat
end qaThinSaved

-- What is made between qaPrivately true and qaPrivately false can be
-- read by the server's own user and nobody else on the machine. (Windows
-- has no umask; its folders take their rights from the one above.)
local sMask
private command qaPrivately pOn
   if the platform is "win32" then exit qaPrivately
   if pOn then
      put the umask into sMask
      set the umask to 63
   else
      set the umask to sMask
   end if
end qaPrivately

private function qaSavedList pText
   local tList, tLine, tIndex
   put 0 into tIndex
   repeat for each line tLine in pText
      add 1 to tIndex
      put item 1 of tLine into tList[tIndex]["id"]
      put item 2 of tLine into tList[tIndex]["quantity"]
      put item 3 of tLine into tList[tIndex]["finish"]
      put item 4 of tLine into tList[tIndex]["total"]
      put item 5 of tLine into tList[tIndex]["each"]
      put item 6 of tLine into tList[tIndex]["when"]
   end repeat
   return tList
end qaSavedList
