script "NotesApp"
-- Beyond Remote's third sample: notes for many users, the half that
-- stays on the server.
--
-- It is short because the server library does the work: remoteUserAdd
-- and remoteUserSignIn keep the users (with hashed passwords),
-- remoteMine and the store keep each user's notes where no other user's
-- call can reach them, the page's remoteParams refuses a note that is
-- too long before addNote ever runs, and the page's "role:admin" keeps
-- people and setDisabled for admins.
--
-- What stays private here is every rule: how many notes a user may
-- keep, who becomes an admin, what an admin may do to whom. A client
-- knows the names of the calls and what comes back.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kMostUsers = 500
constant kMostNotes = 50
-- accounts one address may make, and in how many seconds
constant kMostNew = 5
constant kNewSeconds = 3600

-- signUp: anyone may. The first user there is becomes the admin.
function signUp pName, pPassword
   local tWhy, tFull, tName, tInfo, tNames, tIn
   -- (the account is made first, as one that is still joining: the password's hash
   -- takes a second or two, and with a lock of this application's held
   -- through it, a dozen people who signed up at once waited for each
   -- other until it gave up, and most were told the server had failed.
   -- What must be decided by one request at a time is decided after,
   -- under the lock and in a moment: below.)
   if the number of lines of remoteUserNames() >= kMostUsers then
      remoteFail "full", "This server has all the users it takes."
   end if
   remoteUserAdd pName, pPassword, "joining"
   put the result into tWhy
   if tWhy is not empty then remoteFail tWhy, remoteUserProblem(tWhy)
   -- (the page's remoteLimit counts the tries that fail; a sign-up that
   -- works signs its caller in, which no limit of tries counts, so the
   -- accounts an address makes are counted here)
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
   -- leave the server with none. A deployment from before this was
   -- written has its admin and no such word: it is looked for once.
   remoteStoreLock "notes.signup", 60
   put remoteUserNames() into tNames
   put false into tFull
   if the number of lines of tNames > kMostUsers then
      put 0 into tIn
      repeat for each line tName in tNames
         put remoteUserInfo(tName) into tInfo
         if "joining" is not among the items of tInfo["roles"] then add 1 to tIn
      end repeat
      put tIn >= kMostUsers into tFull
   end if
   if not tFull and remoteStoreGet("notes.signup", "admin") is empty then
      repeat for each line tName in tNames
         put remoteUserInfo(tName) into tInfo
         -- (one who is disabled is still the admin there is)
         if tName is not pName and "admin" is among the items of tInfo["roles"] then
            remoteStorePut "notes.signup", "admin", "there is one"
            exit repeat
         end if
      end repeat
      if remoteStoreGet("notes.signup", "admin") is empty then
         remoteUserSetRoles pName, "admin"
         remoteStorePut "notes.signup", "admin", "there is one"
      end if
   end if
   -- in, and no longer joining (the admin's role was set just above)
   if not tFull and "admin" is not among the items of remoteUserRoles(pName) then remoteUserSetRoles pName, empty
   remoteStoreUnlock "notes.signup"
   if tFull then
      remoteUserRemove pName
      remoteFail "full", "This server has all the users it takes."
   end if
   get remoteUserSignIn(pName, pPassword)
   return true
end signUp

-- signIn: the library counts the wrong passwords tried at one name,
-- from wherever they come, and after twenty in fifteen minutes checks
-- none until the time is over (the page can set another count:
-- signInTries). The user is told so, whether there is such a user or
-- not.
function signIn pName, pPassword
   local tWait
   if not remoteUserSignIn(pName, pPassword) then
      put remoteUserTriesWait(pName) into tWait
      if tWait > 0 then
         remoteFail "too_many_tries", "Too many wrong passwords for that name. Try again in" && (tWait div 60 + 1) && "minutes."
      end if
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return true
end signIn

command signOut
   remoteSignOut
   return true
end signOut

-- whoAmI: who the server says the caller is.
function whoAmI
   local tMe
   put remoteUser() into tMe["user"]
   put remoteUserRoles(remoteUser()) into tMe["roles"]
   put remoteHasRole("admin") into tMe["admin"]
   put the number of lines of remoteStoreKeys(remoteMine("notes")) into tMe["notes"]
   put kMostNotes into tMe["most"]
   put remoteUserEmail(remoteUser()) into tMe["email"]
   put remoteUserEmailConfirmed(remoteUser()) into tMe["emailConfirmed"]
   -- (whether this server sends mail at all: the page hides what
   -- needs a letter when it does not)
   put remoteMailReady() into tMe["mail"]
   return tMe
end whoAmI

-- setEmail: an address for the caller, with their password, since it
-- is where a forgotten password is sent. The server mails it a code,
-- and the address counts once confirmEmail was given that code.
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
      remoteUserSendConfirm tUser, "Notes"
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

-- forgot: mails a code to the confirmed address of pName. It answers
-- the same whether there is such a user or not, and whether they have
-- an address or not: the answer must not say who has an account here.
function forgot pName
   if not remoteMailReady() then
      remoteFail "no_mail", "This server sends no mail. Ask its admin for a new password."
   end if
   if remoteTooMany("codes asked from" && remoteAddress(), kMostNew, kNewSeconds) > 0 then
      remoteFail "too_many_codes", "That is enough codes from one place for now."
   end if
   if remoteUserEmailConfirmed(pName) then remoteUserSendReset pName, "Notes"
   return true
end forgot

-- resetPassword: a new password, for the code that forgot mailed. The
-- code works once, for an hour, and five wrong ones end it.
function resetPassword pName, pCode, pNew
   remoteUserResetPassword pName, pCode, pNew
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end resetPassword

-- notes: the caller's own, newest first. Each has an id, a text and
-- when (the seconds). Empty when there are none.
function notes
   return naNotesOf(remoteUser())
end notes

function addNote pText
   local tNote
   if the number of lines of remoteStoreKeys(remoteMine("notes")) >= kMostNotes then
      remoteFail "too_many_notes", "You have" && kMostNotes && "notes, which is the most. Delete one first."
   end if
   put pText into tNote["text"]
   put the seconds into tNote["when"]
   get remoteStoreAdd(remoteMine("notes"), tNote)
   return notes()
end addNote

function deleteNote pId
   remoteStoreDelete remoteMine("notes"), pId
   return notes()
end deleteNote

-- changePassword: with the old one. Every other session and token of
-- the user ends; the caller stays signed in.
function changePassword pOld, pNew
   local tUser
   put remoteUser() into tUser
   if not remoteUserCheck(tUser, pOld) then
      remoteFail "sign_in_failed", "That is not your password."
   end if
   remoteUserSetPassword tUser, pNew
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   remoteSignIn tUser
   return true
end changePassword

-- closeAccount: the user is removed, and their notes with them: what
-- remoteMine named for a user goes when remoteUserRemove removes the
-- user, and whoever takes the name next starts with none.
function closeAccount pPassword
   local tUser
   put remoteUser() into tUser
   if not remoteUserCheck(tUser, pPassword) then
      remoteFail "sign_in_failed", "That is not your password."
   end if
   if remoteHasRole("admin") then
      remoteFail "admin_stays", "An admin's account cannot be closed here."
   end if
   remoteUserRemove tUser
   return true
end closeAccount

-- people: for admins (the page exposes it so). Every user, with how
-- many notes they keep and never a note.
function people
   local tName, tList, tIndex, tInfo
   put 0 into tIndex
   repeat for each line tName in remoteUserNames()
      put remoteUserInfo(tName) into tInfo
      add 1 to tIndex
      put tName into tList[tIndex]["name"]
      put tInfo["roles"] into tList[tIndex]["roles"]
      put tInfo["disabled"] is true into tList[tIndex]["disabled"]
      put tInfo["created"] into tList[tIndex]["since"]
      put the number of lines of remoteStoreKeys(remoteStoreFor("notes", tName)) into tList[tIndex]["notes"]
   end repeat
   return tList
end people

-- setDisabled: for admins. A disabled user is signed out everywhere
-- and cannot sign in; their notes are kept.
function setDisabled pName, pDisabled
   if pName is remoteUser() then
      remoteFail "not_yourself", "You cannot disable yourself."
   end if
   if pDisabled then
      remoteUserDisable pName
   else
      remoteUserEnable pName
   end if
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return people()
end setDisabled

-- backup: for admins. Everything this application keeps (the users
-- with their password hashes, and every note) as one file, which
-- restore takes back; the kit's tool reads and writes the same file
-- from a shell ("remote_kit.py backup"). Whoever may call these two may
-- read and replace everything, so they are for a role, never for all.
function backup
   return remoteFileAnswer(remoteBackupData(), "notes-backup.brbackup")
end backup

-- restore: for admins. Puts back what a backup holds, and says how many
-- records that was. Notes and accounts made since stay; with true as
-- remoteRestoreData's second parameter they would be removed. A file
-- that is not a whole backup changes nothing.
function restore pBackup
   local tCount
   try
      put remoteRestoreData(pBackup) into tCount
   catch tError
      remoteFail "not_a_backup", "That file is not a whole backup, and nothing was changed."
   end try
   return tCount
end restore

private function naNotesOf pUser
   local tStore, tKeys, tKey, tNote, tList, tIndex
   put remoteStoreFor("notes", pUser) into tStore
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
end naNotesOf
