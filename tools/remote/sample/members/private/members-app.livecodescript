script "MembersApp"
-- Beyond Remote's showcase: a members' club, the half that stays on
-- the server. One small application that uses the parts a real one
-- needs, each in a few lines, so that it can be shown from start to
-- finish in ten minutes (sample/members/README.md is the walkthrough):
--
--   accounts      signUp, signIn, signOut: passwords kept as hashes,
--                 wrong ones counted, the first member the admin
--   two-step      a code from a phone's authenticator app as well as
--                 the password, with recovery codes
--   mail          an address confirmed by a mailed code, and a
--                 forgotten password set again by one
--   private data  each member's notes, which no other member's call
--                 can reach (remoteMine)
--   rules         a free member keeps three notes and a Pro member a
--                 hundred: the rule is here, where nobody can change it
--   roles         Pro and admin are roles; the page names the calls a
--                 role may make, and the server refuses the rest
--   payments      Pro is bought at Stripe's Checkout. A signed webhook
--                 from the provider, never the browser, says it was
--                 paid, and gives the member the role
--   sign-ins      where a member is signed in, and ending one
--   admin         who the members are, what was sold, and shutting a
--                 member out
--
-- What it needs, none of it in this script:
--
--   to take payments, two secrets ("remote_kit.py secret"):
--      payments-key    the provider's key (sk_test_...)
--      payments-hook   the webhook's signing secret (whsec_...)
--   and a file "members-settings.txt" beside this script, a line for
--   each thing, the name, a colon and the value:
--      site: https://club.example     where a browser finds the club's
--                                     page; the provider sends the
--                                     member back there
--      provider: https://api.stripe.com   left out: Stripe
--      currency: eur                  left out: eur
--      price: 500                     Pro, in the currency's smallest
--                                     unit; left out: 500
--   and the curl extension in the deployment ("remote_kit.py deploy
--   --with" the folder org.openxtalk.library.curl). Without them the
--   club works and says that Pro cannot be bought yet.
--
-- The payment half is the shop sample's (sample/shop), cut down to one
-- thing for sale and tied to a member: read shop-app.livecodescript for
-- why each step is as it is. Like the shop, it was written from
-- Stripe's documentation of December 2026 and run against the kit's
-- stand-in for the provider ("remote_kit.py provider"), not against
-- Stripe: try it in Stripe's test mode before you trust it with money.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kClubName = "Members' Club"
-- the club's name where only letters, digits and spaces go: the sender
-- of its letters, and its line in an authenticator app
constant kAppName = "Members Club"
constant kMostMembers = 500
constant kFreeNotes = 3
constant kProNotes = 100
-- accounts and mailed codes one address may ask for, and in how long
constant kMostNew = 5
constant kNewSeconds = 3600
constant kUpgrades = "club.upgrades"
constant kSales = "club.sales"
constant kCheckoutSeconds = 3600
constant kAskSeconds = 3

----------------------------------------------------------------------
-- Anyone

-- club: what the page needs before anyone signs in. Whether Pro can be
-- bought and whether letters are sent are the server's to say, so the
-- page hides what would not work.
function club
   local tSet, tAnswer
   put mcSettings() into tSet
   put kClubName into tAnswer["name"]
   put tSet["price"] into tAnswer["price"]
   put tSet["currency"] into tAnswer["currency"]
   put mcPaymentsReady(tSet) into tAnswer["payments"]
   put remoteMailReady() into tAnswer["mail"]
   put kFreeNotes into tAnswer["freeNotes"]
   put kProNotes into tAnswer["proNotes"]
   return tAnswer
end club

-- signUp: anyone may. The first member there is becomes the admin.
function signUp pName, pPassword
   local tWhy, tFull, tName, tInfo, tNames, tIn
   -- (the account is made first, as one that is still joining: the password's hash
   -- takes a second or two, and with a lock of this application's held
   -- through it, a dozen people who signed up at once waited for each
   -- other until it gave up, and most were told the server had failed.
   -- What must be decided by one request at a time is decided after,
   -- under the lock and in a moment: below.)
   if the number of lines of remoteUserNames() >= kMostMembers then
      remoteFail "full", "The club has all the members it takes."
   end if
   remoteUserAdd pName, pPassword, "joining"
   put the result into tWhy
   if tWhy is not empty then remoteFail tWhy, remoteUserProblem(tWhy)
   if remoteTooMany("accounts made from" && remoteAddress(), kMostNew, kNewSeconds) > 0 then
      remoteUserRemove pName
      remoteFail "too_many_accounts", "That is enough new accounts from one place for now."
   end if
   -- One at a time from here. Is there room: the accounts that are in
   -- count, and the ones still joining beside this one do not (each has
   -- its own turn here). Counted with them, six who came in the same
   -- moment to the last two places were all told it was full, each
   -- seeing the other five. The roles are read only when there are more
   -- accounts than places, which is seldom.
   -- And is there an admin: the first account to get here with none
   -- there is the admin, and the store remembers that there is one, so
   -- that a sign-up that failed beside it (the same name twice) cannot
   -- leave the club with none. A deployment from before this was
   -- written has its admin and no such word: it is looked for once.
   remoteStoreLock "club.signup", 60
   put remoteUserNames() into tNames
   put false into tFull
   if the number of lines of tNames > kMostMembers then
      put 0 into tIn
      repeat for each line tName in tNames
         put remoteUserInfo(tName) into tInfo
         if "joining" is not among the items of tInfo["roles"] then add 1 to tIn
      end repeat
      put tIn >= kMostMembers into tFull
   end if
   if not tFull and remoteStoreGet("club.signup", "admin") is empty then
      repeat for each line tName in tNames
         put remoteUserInfo(tName) into tInfo
         -- (one who is disabled is still the admin there is)
         if tName is not pName and "admin" is among the items of tInfo["roles"] then
            remoteStorePut "club.signup", "admin", "there is one"
            exit repeat
         end if
      end repeat
      if remoteStoreGet("club.signup", "admin") is empty then
         remoteUserSetRoles pName, "admin"
         remoteStorePut "club.signup", "admin", "there is one"
      end if
   end if
   -- in, and no longer joining (the admin's role was set just above)
   if not tFull and "admin" is not among the items of remoteUserRoles(pName) then remoteUserSetRoles pName, empty
   remoteStoreUnlock "club.signup"
   if tFull then
      remoteUserRemove pName
      remoteFail "full", "The club has all the members it takes."
   end if
   get remoteUserSignIn(pName, pPassword)
   return whoAmI()
end signUp

-- signIn: the password, and for a member who has two-step sign-in on,
-- the code their app shows (or a recovery code). When the password was
-- right and the code is missing, the page is told "code_wanted" and
-- asks for it; a wrong password is answered the same either way.
function signIn pName, pPassword, pCode
   local tWait
   if remoteUserSignIn(pName, pPassword, pCode) then return whoAmI()
   if remoteUserCodeWanted() then
      if pCode is empty then remoteFail "code_wanted", "Enter the code your authenticator app shows."
      remoteFail "bad_code", "That code is not right. Try the newest one, or a recovery code."
   end if
   put remoteUserTriesWait(pName) into tWait
   if tWait > 0 then
      remoteFail "too_many_tries", "Too many wrong tries for that name. Try again in" && (tWait div 60 + 1) && "minutes."
   end if
   remoteFail "sign_in_failed", "That name and password do not match."
end signIn

-- forgot: mails a code to the confirmed address of pName. The same
-- answer for everyone, so that it never says who is a member.
function forgot pName
   if not remoteMailReady() then
      remoteFail "no_mail", "This club sends no mail. Ask its admin for a new password."
   end if
   if remoteTooMany("codes asked from" && remoteAddress(), kMostNew, kNewSeconds) > 0 then
      remoteFail "too_many_codes", "That is enough codes from one place for now."
   end if
   if remoteUserEmailConfirmed(pName) then remoteUserSendReset pName, kAppName
   return true
end forgot

-- resetPassword: a new password for the code forgot mailed. It signs
-- the member out everywhere; they then sign in with it.
function resetPassword pName, pCode, pNew
   remoteUserResetPassword pName, pCode, pNew
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end resetPassword

----------------------------------------------------------------------
-- Whoever is signed in

command signOut
   remoteSignOut
   return true
end signOut

-- whoAmI: who the server says the caller is, and what they may do.
function whoAmI
   local tUser, tMe
   put remoteUser() into tUser
   put tUser into tMe["user"]
   put remoteHasRole("admin") into tMe["admin"]
   put remoteHasRole("pro") into tMe["pro"]
   put the number of lines of remoteStoreKeys(remoteMine("notes")) into tMe["notes"]
   put mcMostNotes() into tMe["most"]
   put remoteUserHasTwoStep(tUser) into tMe["twoStep"]
   if tMe["twoStep"] then put remoteUserRecoveryLeft(tUser) into tMe["recoveryLeft"]
   put remoteUserEmail(tUser) into tMe["email"]
   put remoteUserEmailConfirmed(tUser) into tMe["emailConfirmed"]
   return tMe
end whoAmI

-- notes: the caller's own, newest first. Nobody else's call can name
-- this store: remoteMine is the caller's, and a client sends no name.
function notes
   local tStore, tKeys, tKey, tNote, tList, tIndex
   put remoteMine("notes") into tStore
   put remoteStoreKeys(tStore) into tKeys
   sort lines of tKeys descending
   put 0 into tIndex
   repeat for each line tKey in tKeys
      put remoteStoreGet(tStore, tKey) into tNote
      if tNote is not an array then next repeat
      add 1 to tIndex
      put tKey into tList[tIndex]["id"]
      put tNote["text"] into tList[tIndex]["text"]
      put tNote["when"] into tList[tIndex]["when"]
   end repeat
   return tList
end notes

-- addNote: the rule of how many a member keeps is here, and Pro is a
-- role the server gave, so no page can lift it.
function addNote pText
   local tNote, tStore
   put remoteMine("notes") into tStore
   -- (held across the count and the add: two sign-ins of one member
   -- adding at the same moment must not both see room for one more)
   remoteStoreLock tStore
   if the number of lines of remoteStoreKeys(tStore) >= mcMostNotes() then
      remoteStoreUnlock tStore
      if remoteHasRole("pro") then
         remoteFail "too_many_notes", "You have" && kProNotes && "notes, which is the most. Delete one first."
      end if
      remoteFail "upgrade_for_more", "A free member keeps" && kFreeNotes && "notes. Go Pro for" && kProNotes & ", or delete one first."
   end if
   put pText into tNote["text"]
   put the seconds into tNote["when"]
   get remoteStoreAdd(tStore, tNote)
   remoteStoreUnlock tStore
   return notes()
end addNote

function deleteNote pId
   remoteStoreDelete remoteMine("notes"), pId
   return notes()
end deleteNote

-- setEmail: an address, with the password, since a forgotten password
-- is sent there. It counts once confirmEmail was given the mailed code.
function setEmail pEmail, pPassword
   local tUser, tWhy
   put remoteUser() into tUser
   if not remoteUserCheck(tUser, pPassword) then
      remoteFail "sign_in_failed", "That is not your password."
   end if
   remoteUserSetEmail tUser, pEmail
   put the result into tWhy
   if tWhy is not empty then remoteFail tWhy, remoteUserProblem(tWhy)
   if pEmail is not empty and not remoteUserEmailConfirmed(tUser) then
      remoteUserSendConfirm tUser, kAppName
      put the result into tWhy
      if tWhy is not empty then remoteFail tWhy, remoteUserProblem(tWhy)
   end if
   return whoAmI()
end setEmail

function confirmEmail pCode
   remoteUserConfirmEmail remoteUser(), pCode
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return whoAmI()
end confirmEmail

-- twoStepBegin: a new key for the member's authenticator app: "shown"
-- to type in, "uri" for a phone to open. Nothing changes until
-- twoStepConfirm is given a code the app makes from it. Not while
-- two-step is on: a new key would replace the old one with no code of
-- the old, so whoever sits at a computer left signed in could take the
-- account's second step for their own phone. Turning it off (with a
-- code) comes first.
function twoStepBegin
   local tKey
   if remoteUserHasTwoStep(remoteUser()) then
      remoteFail "two_step_on", "Two-step sign-in is on already. To use another phone, turn it off with a code from this one first."
   end if
   put remoteUserTwoStepBegin(remoteUser(), kAppName) into tKey
   if tKey is not an array then remoteFail "no_user", "Sign in again."
   return tKey
end twoStepBegin

-- twoStepConfirm: two-step is on from here. The answer is ten recovery
-- codes, shown this once; only their hashes are kept.
function twoStepConfirm pCode
   local tCodes
   put remoteUserTwoStepConfirm(remoteUser(), pCode) into tCodes
   if tCodes is empty then remoteFail "bad_code", "That code is not right. Try the newest one."
   return tCodes
end twoStepConfirm

-- twoStepOff: only with a code of the member's app again, so that
-- someone at a computer left signed in cannot turn it off.
function twoStepOff pCode
   if not remoteUserTwoStepCheck(remoteUser(), pCode) then
      remoteFail "bad_code", "That code is not right. Try the newest one, or a recovery code."
   end if
   remoteUserTwoStepOff remoteUser()
   return whoAmI()
end twoStepOff

-- mySignIns: where the caller is signed in, the one used last first.
-- No session id or token is in it, only when, where and with what.
function mySignIns
   return remoteSignIns(remoteUser())
end mySignIns

function endSignIn pId
   remoteSignInEnd remoteUser(), pId
   if the result is not empty then remoteFail the result, "There is no such sign-in."
   return mySignIns()
end endSignIn

----------------------------------------------------------------------
-- Going Pro: a payment at the provider, tied to the member

-- upgrade: starts a payment for Pro. The price is the server's. The
-- answer is the upgrade's id ("order") and the provider's page to pay
-- on ("pay"). A remoteOnce call: the same press of the button sent
-- twice is one upgrade and one checkout.
function upgrade
   local tSet, tUser, tHex, tOrder, tAnswer, tResult
   put mcSettings() into tSet
   if not mcPaymentsReady(tSet) then
      remoteLog "club: upgrade: not set up. members-settings.txt needs a line " & quote & "site: https://..." & quote \
            & ", and the secret payments-key the provider's key (remote_kit.py secret)"
      remoteFail "not_set_up", "Pro cannot be bought here yet."
   end if
   put remoteUser() into tUser
   if remoteHasRole("pro") then remoteFail "already_pro", "You are Pro already."
   get binaryDecode("H*", randomBytes(16), tHex)
   put tHex into tOrder["id"]
   put tUser into tOrder["user"]
   -- (the id, not only the name: a name given up and taken again is
   -- another member, who has paid for nothing)
   put remoteUserId(tUser) into tOrder["userId"]
   put the seconds into tOrder["created"]
   put tSet["price"] into tOrder["total"]
   put tSet["currency"] into tOrder["currency"]
   put "new" into tOrder["status"]
   remoteStorePut kUpgrades, tOrder["id"], tOrder

   put mcAskForCheckout(tSet, tOrder) into tAnswer
   if tAnswer["ok"] is not true or tAnswer["json"]["id"] is empty or tAnswer["json"]["id"] is an array \
         or tAnswer["json"]["url"] is an array or not (tAnswer["json"]["url"] begins with "http") then
      remoteLog "club: upgrade: the provider made no checkout for" && tOrder["id"] & ":" && mcProviderSaid(tAnswer)
      mcChange tOrder["id"], "failed", empty, empty
      remoteFail "payments_down", "The payment could not be started, and nothing was charged. Please try again in a moment."
   end if
   mcChange tOrder["id"], "waiting", tAnswer["json"]["id"], empty
   put tOrder["id"] into tResult["order"]
   put tAnswer["json"]["url"] into tResult["pay"]
   return tResult
end upgrade

-- upgradeStatus: how the caller's upgrade pOrder stands (new, waiting,
-- processing, paid, failed or expired), and whether they are Pro now.
-- Another member's upgrade is no upgrade of theirs. While a payment is
-- awaited the provider is asked too, at most every three seconds, so a
-- member who is back before the webhook is not kept waiting for it.
function upgradeStatus pOrder
   local tOrder, tSet, tOptions, tAnswer, tResult
   put remoteStoreGet(kUpgrades, pOrder) into tOrder
   if tOrder is not an array or tOrder["userId"] is not remoteUserId(remoteUser()) then
      remoteFail "no_such_order", "There is no such upgrade of yours."
   end if
   if tOrder["status"] is among the items of "waiting,processing" and tOrder["session"] is not empty \
         and the seconds - tOrder["asked"] >= kAskSeconds and remoteHasSecret("payments-key") then
      put mcSettings() into tSet
      mcChange pOrder, empty, empty, "asked"
      put "Bearer" && remoteSecret("payments-key") into tOptions["headers"]["Authorization"]
      put 8 into tOptions["timeout"]
      put remoteFetch(tSet["provider"] & "/v1/checkout/sessions/" & urlEncode(tOrder["session"]), tOptions) into tAnswer
      if tAnswer["ok"] is true and tAnswer["json"] is an array then
         mcSettle tAnswer["json"], empty
      end if
      put remoteStoreGet(kUpgrades, pOrder) into tOrder
   else if tOrder["status"] is "paid" and tOrder["fulfilled"] is not true then
      mcFinish pOrder
      put remoteStoreGet(kUpgrades, pOrder) into tOrder
   end if
   put tOrder["id"] into tResult["order"]
   put tOrder["status"] into tResult["status"]
   put tOrder["total"] into tResult["total"]
   put tOrder["currency"] into tResult["currency"]
   put remoteHasRole("pro") into tResult["pro"]
   return tResult
end upgradeStatus

----------------------------------------------------------------------
-- Pro members alone (the page: "role:pro")

-- proStats: what Pro buys in this club, a look over one's own notes.
-- The server refuses the call for anyone without the role before this
-- line runs, whatever a page sends.
function proStats
   local tStore, tKey, tNote, tWord, tCount, tWords, tLongest, tTop, tLine, tStats, tIndex
   put remoteMine("notes") into tStore
   put 0 into tWords
   put 0 into tLongest
   repeat for each line tKey in remoteStoreKeys(tStore)
      put remoteStoreGet(tStore, tKey) into tNote
      if tNote is not an array then next repeat
      add 1 to tStats["notes"]
      put max(tLongest, the number of words of tNote["text"]) into tLongest
      repeat for each word tWord in tNote["text"]
         add 1 to tWords
         put the toLower of mcBare(tWord) into tWord
         if the number of chars of tWord > 3 then add 1 to tCount[tWord]
      end repeat
   end repeat
   put tStats["notes"] + 0 into tStats["notes"]
   put tWords into tStats["words"]
   put tLongest into tStats["longest"]
   repeat for each key tWord in tCount
      put tCount[tWord] & tab & tWord & return after tTop
   end repeat
   set the itemDelimiter to tab
   sort lines of tTop descending numeric by item 1 of each
   put 0 into tIndex
   repeat for each line tLine in tTop
      add 1 to tIndex
      if tIndex > 5 then exit repeat
      put item 2 of tLine into tStats["top"][tIndex]["word"]
      put item 1 of tLine into tStats["top"][tIndex]["count"]
   end repeat
   return tStats
end proStats

----------------------------------------------------------------------
-- Admins alone (the page: "role:admin")

-- members: every member, with their roles, whether two-step is on and
-- how many notes they keep. Never a note, a hash or a key.
function members
   local tName, tList, tIndex, tInfo
   put 0 into tIndex
   repeat for each line tName in remoteUserNames()
      put remoteUserInfo(tName) into tInfo
      add 1 to tIndex
      put tName into tList[tIndex]["name"]
      put tInfo["roles"] into tList[tIndex]["roles"]
      put tInfo["disabled"] is true into tList[tIndex]["disabled"]
      put tInfo["twoStep"] is true into tList[tIndex]["twoStep"]
      put tInfo["created"] into tList[tIndex]["since"]
      put the number of lines of remoteStoreKeys(remoteStoreFor("notes", tName)) into tList[tIndex]["notes"]
   end repeat
   return tList
end members

-- sales: the paid upgrades, newest first.
function sales
   local tAll, tId, tSale, tLines, tLine, tList, tIndex
   put remoteStoreAll(kSales) into tAll
   repeat for each key tId in tAll
      put tAll[tId]["paid"] & tab & tId & return after tLines
   end repeat
   set the itemDelimiter to tab
   sort lines of tLines descending numeric by item 1 of each
   put 0 into tIndex
   repeat for each line tLine in tLines
      put tAll[item 2 of tLine] into tSale
      add 1 to tIndex
      put item 2 of tLine into tList[tIndex]["order"]
      put tSale["user"] into tList[tIndex]["user"]
      put tSale["total"] into tList[tIndex]["total"]
      put tSale["currency"] into tList[tIndex]["currency"]
      put tSale["paid"] into tList[tIndex]["paid"]
   end repeat
   return tList
end sales

-- setDisabled: a disabled member is signed out everywhere and cannot
-- sign in; what they keep is kept.
function setDisabled pName, pDisabled
   if pName is remoteUser() then remoteFail "not_yourself", "You cannot disable yourself."
   if pDisabled then
      remoteUserDisable pName
   else
      remoteUserEnable pName
   end if
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return members()
end setDisabled

----------------------------------------------------------------------
-- What the provider calls: the webhook (payment-hook.lc)
--
-- The library has checked the signature and the time before this runs,
-- and runs it once for an event however often it is sent.
on paymentEvent pEvent
   local tEvent
   put pEvent["json"] into tEvent
   if tEvent is not an array or tEvent["type"] is an array then exit paymentEvent
   switch tEvent["type"]
      case "checkout.session.completed"
      case "checkout.session.async_payment_succeeded"
      case "checkout.session.async_payment_failed"
      case "checkout.session.expired"
         if tEvent["data"]["object"] is an array then
            mcSettle tEvent["data"]["object"], tEvent["type"]
         end if
         break
      default
         -- (an event the club has no use for: taken, and nothing done)
   end switch
end paymentEvent

----------------------------------------------------------------------
-- The club's own

private function mcMostNotes
   if remoteHasRole("pro") then return kProNotes
   return kFreeNotes
end mcMostNotes

-- A word without the marks around it.
private function mcBare pWord
   local tWord
   if matchText(pWord, "([A-Za-z0-9'-]+)", tWord) then return tWord
   return empty
end mcBare

private function mcPaymentsReady pSet
   return pSet["site"] is not empty and remoteHasSecret("payments-key")
end mcPaymentsReady

-- "members-settings.txt" beside this script: the deployer's, never a
-- request's.
private function mcSettings
   local tFile, tSet, tLine, tName
   put "https://api.stripe.com" into tSet["provider"]
   put "eur" into tSet["currency"]
   put 500 into tSet["price"]
   put the filename of me into tFile
   set the itemDelimiter to "/"
   put "members-settings.txt" into the last item of tFile
   if there is no file tFile then return tSet
   set the itemDelimiter to ":"
   repeat for each line tLine in textDecode(url ("binfile:" & tFile), "UTF-8")
      put word 1 to -1 of tLine into tLine
      if tLine is empty or char 1 of tLine is "#" then next repeat
      put the toLower of word 1 to -1 of item 1 of tLine into tName
      if tName is not among the items of "site:provider:currency:price" then
         throw "club: members-settings.txt has a line that is none of site, provider, currency, price"
      end if
      put word 1 to -1 of item 2 to -1 of tLine into tSet[tName]
   end repeat
   repeat for each item tName in "site:provider"
      repeat while tSet[tName] ends with "/"
         delete the last char of tSet[tName]
      end repeat
      if tSet[tName] is not empty and not matchText(tSet[tName], "^https?://[A-Za-z0-9.-]+(:[0-9]+)?(/[A-Za-z0-9._~/-]*)?\z") then
         throw "club: members-settings.txt: the" && tName && "is an address, as https://club.example"
      end if
   end repeat
   put the toLower of tSet["currency"] into tSet["currency"]
   if not matchText(tSet["currency"], "^[a-z]{3}\z") then
      throw "club: members-settings.txt: the currency is three letters, as eur"
   end if
   if not matchText(tSet["price"], "^[1-9][0-9]{0,6}\z") then
      throw "club: members-settings.txt: the price is a whole number of the currency's smallest unit, as 500"
   end if
   return tSet
end mcSettings

-- The one host the handlers ask, for the page's fetchHosts option.
-- Settings that are wrong name none here; the handler that reads them
-- next throws, and that is answered and logged.
function clubProviderHost
   local tSet, tHost, tError
   try
      put mcSettings() into tSet
   catch tError
      return empty
   end try
   if matchText(tSet["provider"], "^(https?://[^/]+)", tHost) then return tHost
   return empty
end clubProviderHost

-- Stripe's "Create a Checkout Session" for the upgrade pOrder.
private function mcAskForCheckout pSet, pOrder
   local tForm, tOptions, tBack
   put "payment" into tForm["mode"]
   put pOrder["id"] into tForm["client_reference_id"]
   put pOrder["id"] into tForm["metadata[order]"]
   put pSet["site"] & "/?upgrade=" & pOrder["id"] into tBack
   put tBack into tForm["success_url"]
   put tBack & "&back=1" into tForm["cancel_url"]
   put the seconds + kCheckoutSeconds into tForm["expires_at"]
   put 1 into tForm["line_items[0][quantity]"]
   put pOrder["currency"] into tForm["line_items[0][price_data][currency]"]
   put pOrder["total"] into tForm["line_items[0][price_data][unit_amount]"]
   put kClubName && "Pro" into tForm["line_items[0][price_data][product_data][name]"]
   put tForm into tOptions["form"]
   put "Bearer" && remoteSecret("payments-key") into tOptions["headers"]["Authorization"]
   if remoteCallKey() is not empty then
      put remoteCallKey() into tOptions["headers"]["Idempotency-Key"]
   else
      put "upgrade-" & pOrder["id"] into tOptions["headers"]["Idempotency-Key"]
   end if
   put 20 into tOptions["timeout"]
   return remoteFetch(pSet["provider"] & "/v1/checkout/sessions", tOptions)
end mcAskForCheckout

-- The provider's status and own sentence, for the log; never the key.
private function mcProviderSaid pAnswer
   local tSaid
   put "status" && pAnswer["status"] into tSaid
   if pAnswer["error"] is not empty and pAnswer["error"] is not an array then put " (" & pAnswer["error"] & ")" after tSaid
   if pAnswer["json"]["error"]["message"] is not empty and pAnswer["json"]["error"]["message"] is not an array then
      put ": " & char 1 to 300 of pAnswer["json"]["error"]["message"] after tSaid
   end if
   return tSaid
end mcProviderSaid

-- What the provider says of a checkout (from an event, or asked for)
-- taken into the upgrade it was made for. Under the lock; a paid
-- upgrade stays paid, and is paid only for its own sum and currency.
private command mcSettle pSession, pType
   local tId, tOrder, tStatus
   put pSession["client_reference_id"] into tId
   if tId is an array or tId is empty then
      remoteLog "club: a checkout with no upgrade's id:" && mcText(pSession["id"])
      exit mcSettle
   end if
   remoteStoreLock kUpgrades
   put remoteStoreGet(kUpgrades, tId) into tOrder
   if tOrder is not an array then
      remoteStoreUnlock kUpgrades
      remoteLog "club: a checkout for an upgrade this club does not have:" && mcText(tId)
      exit mcSettle
   end if
   if tOrder["session"] is not empty and mcText(pSession["id"]) is not tOrder["session"] then
      remoteStoreUnlock kUpgrades
      remoteLog "club: upgrade" && tId && "was made with another checkout than" && mcText(pSession["id"])
      exit mcSettle
   end if
   put tOrder["status"] into tStatus
   if tStatus is not "paid" then
      if pType is "checkout.session.async_payment_failed" then
         put "failed" into tStatus
      else if pType is "checkout.session.expired" or pSession["status"] is "expired" then
         put "expired" into tStatus
      else if pSession["status"] is "complete" then
         if pSession["payment_status"] is "unpaid" then
            put "processing" into tStatus
         else if pSession["amount_total"] is not tOrder["total"] or the toLower of mcText(pSession["currency"]) is not tOrder["currency"] then
            remoteStoreUnlock kUpgrades
            remoteLog "club: upgrade" && tId && "is for" && tOrder["total"] && tOrder["currency"] \
                  && "and the provider says paid for" && mcText(pSession["amount_total"]) && mcText(pSession["currency"]) & ": not marked paid"
            exit mcSettle
         else
            put "paid" into tStatus
            put the seconds into tOrder["paid"]
            put mcText(pSession["payment_intent"]) into tOrder["payment"]
         end if
      end if
      if tStatus is not tOrder["status"] then
         put tStatus into tOrder["status"]
         if tOrder["session"] is empty then put mcText(pSession["id"]) into tOrder["session"]
         remoteStorePut kUpgrades, tId, tOrder
      end if
   end if
   remoteStoreUnlock kUpgrades
   if tStatus is "paid" and tOrder["fulfilled"] is not true then
      mcFinish tId
   end if
end mcSettle

-- Gives what the paid upgrade pId is for, and writes down that it was.
private command mcFinish pId
   local tOrder
   remoteStoreLock kUpgrades
   put remoteStoreGet(kUpgrades, pId) into tOrder
   if tOrder is an array and tOrder["status"] is "paid" and tOrder["fulfilled"] is not true then
      mcFulfil tOrder
      put true into tOrder["fulfilled"]
      remoteStorePut kUpgrades, pId, tOrder
   end if
   remoteStoreUnlock kUpgrades
end mcFinish

-- The member who paid is given the role "pro", which holds from their
-- next call; and the sale is written down. Safe to run twice. A member
-- whose name now belongs to someone else (the account was closed and
-- the name taken again) is not given it: the sale is kept, for the
-- admin to see and refund.
private command mcFulfil pOrder
   local tSale, tInfo, tRoles
   put pOrder["user"] into tSale["user"]
   put pOrder["paid"] into tSale["paid"]
   put pOrder["total"] into tSale["total"]
   put pOrder["currency"] into tSale["currency"]
   if remoteUserId(pOrder["user"]) is pOrder["userId"] and pOrder["userId"] is not empty then
      put remoteUserInfo(pOrder["user"]) into tInfo
      put tInfo["roles"] into tRoles
      if "pro" is not among the items of tRoles then
         if tRoles is empty then
            put "pro" into tRoles
         else
            put ",pro" after tRoles
         end if
         remoteUserSetRoles pOrder["user"], tRoles
      end if
   else
      put true into tSale["noMember"]
      remoteLog "club: upgrade" && pOrder["id"] && "was paid, and its member is gone: no role given"
   end if
   remoteStorePut kSales, pOrder["id"], tSale
end mcFulfil

-- A new status, the provider's checkout or the time it was last asked,
-- written into the upgrade pId under the lock. A paid one's status is
-- left.
private command mcChange pId, pStatus, pSession, pStamp
   local tOrder
   remoteStoreLock kUpgrades
   put remoteStoreGet(kUpgrades, pId) into tOrder
   if tOrder is an array then
      if pStatus is not empty and tOrder["status"] is among the items of "new,waiting" then put pStatus into tOrder["status"]
      if pSession is not empty and tOrder["session"] is empty then put pSession into tOrder["session"]
      if pStamp is not empty then put the seconds into tOrder[pStamp]
      remoteStorePut kUpgrades, pId, tOrder
   end if
   remoteStoreUnlock kUpgrades
end mcChange

private function mcText pValue
   if pValue is an array then return "(a list)"
   return char 1 to 200 of line 1 of pValue
end mcText
