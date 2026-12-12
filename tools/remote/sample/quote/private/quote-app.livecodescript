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
