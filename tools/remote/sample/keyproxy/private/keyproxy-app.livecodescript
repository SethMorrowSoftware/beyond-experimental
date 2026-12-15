script "KeyProxyApp"
-- Beyond Remote's key proxy: a paid service asked by the server, with
-- the server's key, for the users of an application. A stack or a page
-- that held the key itself would give it to everyone who has a copy;
-- here the key stays in the server's secrets file, a user must be
-- signed in to ask, and each user has a share of the service a day.
--
-- It is written for Anthropic's Messages API (a question to Claude) as
-- its documentation read in December 2026: POST /v1/messages with the
-- headers x-api-key and anthropic-version, and an answer whose content
-- is a list of blocks, the text in those of type "text". It has been
-- run against the stand-in in the kit's check, which answers as that
-- documentation says, and NOT against the service itself: ask it once
-- yourself with your own key before you hand it to users.
--
-- The same shape fits any service that is paid for by a key (a map's
-- tiles, a translation, a search): change kPath, the headers in
-- kpAsk and what is read from the answer in kpText and kpUsed.
--
-- What it needs, none of it in this script:
--
--   a secret, written with "remote_kit.py secret":
--      ai-key          the service's key (from console.anthropic.com)
--
--   the curl extension in the deployment ("remote_kit.py deploy --with"
--   the folder org.openxtalk.library.curl): the service is asked with
--   remoteFetch.
--
--   if anything is to be other than this, a file
--   "keyproxy-settings.txt" beside this script, a line for each thing,
--   the name, a colon and the value:
--      service: https://api.anthropic.com   where the service is
--      model: claude-opus-5-5               which model answers
--      effort: low                          low, medium, high, xhigh
--                                           or max: how hard it thinks
--      longest: 16000                       the most tokens one answer
--                                           may use, thinking included
--      daily: 100000                        tokens a user may use a day
--
-- Three things here are worth copying:
--
--   The key is put into the request here and nowhere else, and the
--   service's own error text goes to the log, not to the user: what a
--   service says about a key can name it.
--
--   A user's share is counted from what the service says it used (its
--   "usage"), after the answer, under a lock. A user whose share is
--   used up is told before anything is sent. (Two questions sent at
--   the same moment both go when the share has room for one: the page
--   also limits how many questions a user may send an hour.)
--
--   Nothing a client sends is put anywhere but the question's text:
--   the model, the instructions and the size of an answer are the
--   server's.
--
-- Not here, to keep it short: a conversation of more than one question
-- (send the earlier turns as "messages" too, and count them), answers
-- that come as they are written (streaming), and pictures.
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kPath = "/v1/messages"
constant kVersion = "2026-10-21"
-- the models that can hand a question they decline to another model
-- (the service's "fallbacks"); for any other, nothing of it is sent
constant kFallbackModels = "claude-fable-5-2,claude-fable-5-1,claude-opus-5-5,claude-opus-5,claude-sonnet-5-5"
constant kFallbackBeta = "server-side-fallback-2026-07-01"
constant kInstructions = "You answer the questions of the people who use a small application. Answer plainly and briefly."
constant kMostQuestion = 4000
constant kTimeout = 120
-- the days a user's use is kept for
constant kKeepDays = 3

----------------------------------------------------------------------
-- Users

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
-- Asking

-- A question, sent to the service with the server's key. The answer:
-- "text" (what the service wrote), "cut" (true when it ran out of room
-- before it ended), "used" (the tokens this question took) and "left"
-- (what is left of the user's share today).
function askQuestion pQuestion
   local tSet, tLeft, tAnswer, tSaid, tUsed, tResult, tShape
   put word 1 to -1 of pQuestion into pQuestion
   if pQuestion is empty then remoteFail "empty", "Write a question first."
   if the number of chars of pQuestion > kMostQuestion then
      remoteFail "too_long", "A question is" && kMostQuestion && "characters at most."
   end if
   put kpSettings() into tSet
   if not remoteHasSecret("ai-key") then
      remoteLog "keyproxy: askQuestion: not set up: there is no secret ai-key"
      remoteFail "not_set_up", "Questions cannot be asked here yet."
   end if
   put tSet["daily"] - kpUsedToday() into tLeft
   if tLeft <= 0 then
      remoteFail "used_up", "You have used today's share. It comes back tomorrow."
   end if

   put kpAsk(tSet, pQuestion) into tAnswer
   if not tAnswer["ok"] then kpFailed tAnswer

   -- what it took is counted before anything else is looked at: a
   -- declined question is paid for too
   put kpUsed(tAnswer["json"]) into tUsed
   kpCount tUsed
   if tAnswer["json"]["stop_reason"] is "refusal" then
      remoteFail "declined", "The service would not answer that."
   end if
   put kpText(tAnswer["json"]) into tSaid
   if tSaid is empty then
      remoteLog "keyproxy: askQuestion: an answer with no text, stop_reason" && kpOne(tAnswer["json"]["stop_reason"])
      remoteFail "no_answer", "The service gave no answer. Try asking another way."
   end if
   put tSaid into tResult["text"]
   put (tAnswer["json"]["stop_reason"] is "max_tokens") into tResult["cut"]
   put tUsed into tResult["used"]
   put max(0, tSet["daily"] - kpUsedToday()) into tResult["left"]
   -- (the text is text whatever it looks like: "2026" is no number)
   jsonSetKind tShape, "text", "string"
   jsonSetKind tShape, "cut", "boolean"
   jsonSetKind tShape, "used", "number"
   jsonSetKind tShape, "left", "number"
   remoteResultShape tShape
   return tResult
end askQuestion

-- What is left of the user's share today, and how big it is.
function myShare
   local tSet, tAnswer
   put kpSettings() into tSet
   put tSet["daily"] into tAnswer["daily"]
   put max(0, tSet["daily"] - kpUsedToday()) into tAnswer["left"]
   return tAnswer
end myShare

-- The one host the handlers ask, for the page's fetchHosts option: the
-- service of the settings. (Not exposed: a client cannot call it.)
-- Settings that are wrong name no host here and are not an error here:
-- the page calls this before remoteServe, where an error would leave
-- the caller with no answer at all. The handler that reads them next
-- throws, and that is answered (500, "internal") and logged.
function keyProxyHost
   local tSet, tHost, tError
   try
      put kpSettings() into tSet
   catch tError
      return empty
   end try
   if matchText(tSet["service"], "^(https?://[^/]+)", tHost) then return tHost
   return empty
end keyProxyHost

----------------------------------------------------------------------
-- The service

-- Asks the service. The body is made here, every part of it the
-- server's but the question's text. Returns remoteFetch's answer.
private function kpAsk pSet, pQuestion
   local tBody, tShape, tOptions
   put pSet["model"] into tBody["model"]
   put pSet["longest"] into tBody["max_tokens"]
   put kInstructions into tBody["system"]
   put "user" into tBody["messages"][1]["role"]
   put pQuestion into tBody["messages"][1]["content"]
   put pSet["effort"] into tBody["output_config"]["effort"]
   put jsonGuessShape(tBody) into tShape
   -- (a question of digits is still a question)
   jsonSetKind tShape, "model", "string"
   jsonSetKind tShape, "system", "string"
   jsonSetKind tShape, "messages", "sequence"
   jsonSetKind tShape, "messages" & return & 1 & return & "content", "string"
   jsonSetKind tShape, "max_tokens", "number"
   if pSet["model"] is among the items of kFallbackModels then
      -- a question this model declines goes to the model the service
      -- picks for it, inside the same request
      put "default" into tBody["fallbacks"]
      jsonSetKind tShape, "fallbacks", "string"
      put kFallbackBeta into tOptions["headers"]["anthropic-beta"]
   end if
   put textEncode(jsonEncode(tBody, tShape), "UTF-8") into tOptions["body"]
   put "application/json" into tOptions["headers"]["Content-Type"]
   put remoteSecret("ai-key") into tOptions["headers"]["x-api-key"]
   put kVersion into tOptions["headers"]["anthropic-version"]
   put kTimeout into tOptions["timeout"]
   return remoteFetch(pSet["service"] & kPath, tOptions)
end kpAsk

-- Ends the call for an answer that is not one. The user is told what
-- they can do about it; the log is told what the service said.
private command kpFailed pAnswer
   local tStatus
   put pAnswer["status"] into tStatus
   remoteLog "keyproxy: askQuestion: the service did not answer:" && kpServiceSaid(pAnswer)
   if tStatus is 0 then
      remoteFail "unavailable", "The service could not be reached. Try again later."
   end if
   if tStatus is among the items of "401,403" then
      remoteFail "not_set_up", "Questions cannot be asked here yet."
   end if
   if tStatus is among the items of "429,500,502,503,504,529" then
      remoteFail "busy", "The service is busy. Try again in a minute."
   end if
   remoteFail "not_answered", "The service could not answer that."
end kpFailed

-- What the service said when it did not answer, for the log: its
-- status, its kind of error and its own sentence. Never the key: a
-- sentence that held it would not be written at all (remoteLog).
private function kpServiceSaid pAnswer
   local tSaid
   put "status" && pAnswer["status"] into tSaid
   if pAnswer["error"] is not empty and pAnswer["error"] is not an array then put " (" & pAnswer["error"] & ")" after tSaid
   if kpOne(pAnswer["json"]["error"]["type"]) is not empty then
      put ", " & kpOne(pAnswer["json"]["error"]["type"]) after tSaid
   end if
   if kpOne(pAnswer["json"]["error"]["message"]) is not empty then
      put ": " & char 1 to 300 of kpOne(pAnswer["json"]["error"]["message"]) after tSaid
   end if
   return tSaid
end kpServiceSaid

-- The text of an answer: its blocks of type "text", one after another.
-- (Blocks of the model's thinking, and the mark of a question handed to
-- another model, are not for the user.)
private function kpText pMessage
   local tIndex, tText
   repeat with tIndex = 1 to the number of elements of pMessage["content"]
      if pMessage["content"][tIndex]["type"] is "text" and pMessage["content"][tIndex]["text"] is not an array then
         put pMessage["content"][tIndex]["text"] after tText
      end if
   end repeat
   return tText
end kpText

-- The tokens an answer took, as the service counts them: what it read
-- (from a cache or not) and what it wrote.
private function kpUsed pMessage
   local tUsed, tKey
   put 0 into tUsed
   repeat for each item tKey in "input_tokens,output_tokens,cache_creation_input_tokens,cache_read_input_tokens"
      if pMessage["usage"][tKey] is an integer and pMessage["usage"][tKey] > 0 then
         add pMessage["usage"][tKey] to tUsed
      end if
   end repeat
   return tUsed
end kpUsed

-- A value that should be one text: it, or empty.
private function kpOne pValue
   if pValue is an array then return empty
   return replaceText(pValue, "[\x00-\x1F\x7F]", " ")
end kpOne

----------------------------------------------------------------------
-- A user's share

-- Today is a day of the clock the whole world keeps (UTC).
private function kpToday
   return the seconds div 86400
end kpToday

private function kpUsedToday
   local tDay
   put remoteStoreGet(remoteMine("use"), kpToday()) into tDay
   if tDay is not an array or tDay["tokens"] is not an integer then return 0
   return tDay["tokens"]
end kpUsedToday

-- Adds what a question took to the user's day, and forgets the days
-- that are past keeping.
private command kpCount pTokens
   local tToday, tDay, tKey
   put kpToday() into tToday
   remoteStoreLock remoteMine("use")
   put remoteStoreGet(remoteMine("use"), tToday) into tDay
   if tDay is not an array then
      put 0 into tDay["tokens"]
      put 0 into tDay["questions"]
   end if
   add pTokens to tDay["tokens"]
   add 1 to tDay["questions"]
   remoteStorePut remoteMine("use"), tToday, tDay
   repeat for each line tKey in remoteStoreKeys(remoteMine("use"))
      if tKey is an integer and tKey < tToday - kKeepDays then remoteStoreDelete remoteMine("use"), tKey
   end repeat
   remoteStoreUnlock remoteMine("use")
end kpCount

----------------------------------------------------------------------
-- Settings

-- "keyproxy-settings.txt" beside this script. What it says is the
-- deployer's; nothing of a request is read here.
private function kpSettings
   local tFile, tSet, tLine, tName
   put "https://api.anthropic.com" into tSet["service"]
   put "claude-opus-5-5" into tSet["model"]
   put "low" into tSet["effort"]
   put 16000 into tSet["longest"]
   put 100000 into tSet["daily"]
   put the filename of me into tFile
   set the itemDelimiter to "/"
   put "keyproxy-settings.txt" into the last item of tFile
   if there is no file tFile then return tSet
   set the itemDelimiter to ":"
   repeat for each line tLine in textDecode(url ("binfile:" & tFile), "UTF-8")
      put word 1 to -1 of tLine into tLine
      if tLine is empty or char 1 of tLine is "#" then next repeat
      put the toLower of word 1 to -1 of item 1 of tLine into tName
      if tName is not among the items of "service:model:effort:longest:daily" then
         throw "keyproxy: keyproxy-settings.txt has a line that is none of service, model, effort, longest, daily"
      end if
      put word 1 to -1 of item 2 to -1 of tLine into tSet[tName]
   end repeat
   set the itemDelimiter to comma
   repeat while tSet["service"] ends with "/"
      delete the last char of tSet["service"]
   end repeat
   if not matchText(tSet["service"], "^https?://[A-Za-z0-9.-]+(:[0-9]+)?\z") then
      throw "keyproxy: keyproxy-settings.txt: the service is an address, as https://api.anthropic.com"
   end if
   if not matchText(tSet["model"], "^[A-Za-z0-9._-]{1,100}\z") then
      throw "keyproxy: keyproxy-settings.txt: the model is a model's name, as claude-opus-5-5"
   end if
   if tSet["effort"] is not among the items of "low,medium,high,xhigh,max" then
      throw "keyproxy: keyproxy-settings.txt: the effort is low, medium, high, xhigh or max"
   end if
   repeat for each item tName in "longest,daily"
      if not matchText(tSet[tName], "^[1-9][0-9]{0,8}\z") then
         throw "keyproxy: keyproxy-settings.txt: the" && tName && "is a whole number of tokens"
      end if
   end repeat
   return tSet
end kpSettings
