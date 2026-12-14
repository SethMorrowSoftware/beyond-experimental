script "MyApp"
-- Your application: the half that stays on the server. Nobody is given
-- this file. A client (a web page, a stack) asks the server to run one
-- of these handlers by name and is given what it returns.
--
-- Which handlers a client may call, and what each one takes, is said in
-- site/remote.lc. A handler that is not named there cannot be reached.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

-- Anyone may call this one. Whatever it returns is the answer: text, a
-- number, true or false, or an array.
function hello pName
   if pName is empty then put "world" into pName
   return "Hello," && pName & "."
end hello

-- A rule of yours, kept here where nobody can read it. remoteFail ends
-- the call with a code and a sentence for the user.
function priceFor pQuantity
   local tEach
   if pQuantity > 500 then
      remoteFail "too_many", "We do not sell more than 500 at once."
   end if
   put 4.5 into tEach
   if pQuantity >= 100 then put 3.9 into tEach
   return pQuantity * tEach
end priceFor

-- Accounts. The server library keeps the users and their passwords
-- (hashed); these three handlers are all an application needs.
function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   get remoteUserSignIn(pName, pPassword)
   return true
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return true
end signIn

command signOut
   remoteSignOut
   return true
end signOut

-- For whoever is signed in (site/remote.lc says so). remoteMine names a
-- store that is this user's alone: what one user keeps, no other user's
-- call can reach.
function whoAmI
   return remoteUser()
end whoAmI

function countUp
   local tCount
   remoteStoreLock remoteMine("counter")
   put remoteStoreGet(remoteMine("counter"), "count") into tCount
   if tCount is not a number then put 0 into tCount
   add 1 to tCount
   remoteStorePut remoteMine("counter"), "count", tCount
   remoteStoreUnlock remoteMine("counter")
   return tCount
end countUp
