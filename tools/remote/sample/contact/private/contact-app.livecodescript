script "ContactApp"
-- Beyond Remote's contact form and survey: a form on a web page (drawn
-- by the screen player, from screens this script describes) whose
-- messages are kept on the server and mailed to whoever runs the site,
-- with one question of a survey beside them. The site's owner signs in
-- with the same player to read them, mark them answered, see how the
-- survey stands, and copy everything into a spreadsheet.
--
-- A form on a web page is found by programs that fill in every form
-- they find. Four things keep most of them out, and none of them asks
-- a person to prove anything:
--
--   A message is taken only from an address the form was shown to, at
--   least kSoonest seconds before and no more than a day before. A
--   program that sends without asking for the form, or sends as soon
--   as it has it, is told to wait, and sends nothing.
--   An address may send kMostAnHour messages an hour (the page's
--   limit), and a message may hold kMostLinks web addresses.
--   The message's sender is never mailed: what is mailed goes to the
--   owner alone, so the form cannot be used to send mail to anyone.
--   Every text is held to a length.
--
-- Who is the owner: a user with the role "owner", made as any user is
-- (the IDE's Users... button). Where the mail goes: the file
-- "contact-settings.txt" beside this script, a line for each thing,
-- the name, a colon and the value:
--
--      to: you@example.org          who is mailed each message
--      from: no-reply@example.org   the address the mail is sent from
--
-- Without them the messages are kept and nobody is mailed. (The page
-- reads "from" for its mailFrom option; see remote.lc.)
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kTopics = "A question,An order,Something else"
constant kSurveyQuestion = "How did you hear of us?"
constant kSurveyChoices = "From a friend,A search,A forum,Somewhere else"
constant kSoonest = 3
constant kLatest = 86400
constant kMostLinks = 2
constant kMostMessage = 5000
constant kMostMessages = 5000
-- (the screen players show a table of 500 rows at most and a text of
-- 20,000 letters: the inbox shows the messages a page at a time, and
-- the spreadsheet comes in parts)
constant kPage = 100
constant kPart = 18000

----------------------------------------------------------------------
-- The form, for anyone

-- The form. The server keeps when it was shown to this address.
function contactForm
   local tScreen
   ctShown
   put remoteScreen("Write to us") into tScreen
   remoteScreenAdd tScreen, "field", "name", empty, "Your name"
   remoteScreenAdd tScreen, "field", "email", empty, "Your email address"
   remoteScreenSet tScreen, "email", "hint", "We answer you there, and nobody else sees it."
   remoteScreenAdd tScreen, "list", "topic", empty, "What it is about", item 1 of kTopics
   remoteScreenChoices tScreen, "topic", ctLines(kTopics)
   remoteScreenAdd tScreen, "area", "message", empty, "Your message"
   remoteScreenAdd tScreen, "radio", "survey", empty, kSurveyQuestion & " (you may leave this)"
   remoteScreenChoices tScreen, "survey", ctLines(kSurveyChoices)
   remoteScreenButton tScreen, "send", "Send", "contactSend"
   return remoteScreenAnswer(tScreen)
end contactForm

-- A message sent with the form.
function contactSend pValues
   local tName, tEmail, tTopic, tMessage, tSurvey, tShown, tErrors, tMessageKept, tScreen
   put ctLine(pValues["name"]) into tName
   put ctLine(pValues["email"]) into tEmail
   put ctLine(pValues["topic"]) into tTopic
   put ctLine(pValues["survey"]) into tSurvey
   put ctText(pValues["message"]) into tMessage
   replace numToCodepoint(13) & return with return in tMessage
   replace numToCodepoint(13) with return in tMessage
   put word 1 to -1 of tMessage into tMessage

   if tName is empty or the number of chars of tName > 100 then
      put "Write your name (100 letters at most)." into tErrors["name"]
   end if
   if the number of chars of tEmail > 200 or not remoteIsAddress(tEmail) then
      put "Write an address we can answer, as ann@example.org." into tErrors["email"]
   end if
   if tTopic is not among the lines of ctLines(kTopics) then
      put "Choose what it is about." into tErrors["topic"]
   end if
   if the number of chars of tMessage < 10 then
      put "Write a little more." into tErrors["message"]
   else if the number of chars of tMessage > kMostMessage then
      put "A message is" && kMostMessage && "letters at most." into tErrors["message"]
   else if ctLinks(tMessage) > kMostLinks then
      put "A message may hold" && kMostLinks && "web addresses at most." into tErrors["message"]
   end if
   if tSurvey is not empty and tSurvey is not among the lines of ctLines(kSurveyChoices) then
      put "Choose one of these, or none." into tErrors["survey"]
   end if
   if tErrors is an array then
      put 1 into tScreen["screens"]
      put tErrors into tScreen["errors"]
      put "Please look at what is marked." into tScreen["message"]
      return remoteScreenAnswer(tScreen)
   end if

   -- the form must have been shown to this address, a moment ago at
   -- the least and a day ago at the most
   put ctShownAt() into tShown
   if tShown is empty or the seconds - tShown > kLatest then
      return remoteScreenSay("The form has been open too long. Load the page again, then send it.")
   end if
   if the seconds - tShown < kSoonest then
      return remoteScreenSay("That was quick! Wait a moment, then press Send again.")
   end if

   if the number of lines of remoteStoreKeys("messages") >= kMostMessages then
      remoteLog "contact: the store is full (" & kMostMessages & " messages): a message was not kept"
      return remoteScreenSay("We cannot take messages just now. Please try again later.")
   end if
   put the seconds into tMessageKept["when"]
   put tName into tMessageKept["name"]
   put tEmail into tMessageKept["email"]
   put tTopic into tMessageKept["topic"]
   put tSurvey into tMessageKept["survey"]
   put tMessage into tMessageKept["message"]
   put false into tMessageKept["answered"]
   put remoteStoreAdd("messages", tMessageKept) into tMessageKept["id"]
   ctMailOwner tMessageKept
   -- (one message for one showing of the form)
   remoteStoreDelete "shown", ctAddressKey()

   put remoteScreen("Thank you") into tScreen
   remoteScreenAdd tScreen, "label", "thanks", "Thank you," && tName & ". Your message has arrived, and we answer you at" && tEmail & "."
   remoteScreenButton tScreen, "again", "Write another", "contactForm"
   return remoteScreenAnswer(tScreen)
end contactSend

----------------------------------------------------------------------
-- The owner's screens

function contactSignIn pValues
   local tNone
   if not remoteUserSignIn(ctLine(pValues["name"]), ctText(pValues["password"])) then
      return remoteScreenSay("That name and password do not match.")
   end if
   if not remoteHasRole("owner") then
      remoteSignOut
      return remoteScreenSay("That name and password do not match.")
   end if
   return contactInbox(tNone)
end contactSignIn

-- Where the owner starts: the sign-in screen, or the messages.
function contactOwner
   local tScreen, tNone
   if remoteHasRole("owner") then return contactInbox(tNone)
   put remoteScreen("Sign in to read the messages") into tScreen
   remoteScreenAdd tScreen, "field", "name", empty, "Name"
   remoteScreenAdd tScreen, "password", "password", empty, "Password"
   remoteScreenButton tScreen, "signIn", "Sign in", "contactSignIn"
   return remoteScreenAnswer(tScreen)
end contactOwner

-- Every message, the newest first, the ones not answered marked: a page
-- of kPage at a time (pValues["page"]), or the page with the message
-- pValues["id"] on it (the one just looked at).
function contactInbox pValues
   local tScreen, tKeys, tKey, tKept, tRows, tCount, tWhen, tOpen, tAll, tPages, tPage, tIndex, tFirst, tChoices
   put remoteScreen("Messages") into tScreen
   put ctNewestFirst() into tKeys
   put the number of lines of tKeys into tAll
   put max(1, (tAll + kPage - 1) div kPage) into tPages
   put ctPage(pValues, tKeys) into tPage
   put (tPage - 1) * kPage + 1 into tFirst
   repeat for each line tKey in line tFirst to tFirst + kPage - 1 of tKeys
      put remoteStoreGet("messages", tKey) into tKept
      add 1 to tCount
      put tKept["when"] into tWhen
      convert tWhen to short date and short time
      put tWhen into tRows[tCount][1]
      put ctLine(tKept["name"]) into tRows[tCount][2]
      put ctLine(tKept["topic"]) into tRows[tCount][3]
      if tKept["answered"] is true then
         put "answered" into tRows[tCount][4]
      else
         put "waiting" into tRows[tCount][4]
      end if
      put ctLine(char 1 to 60 of tKept["message"]) into tRows[tCount][5]
   end repeat
   -- (the ones waiting, of every page)
   repeat for each line tKey in tKeys
      put remoteStoreGet("messages", tKey) into tKept
      if tKept["answered"] is not true then add 1 to tOpen
   end repeat
   if tPages is 1 then
      remoteScreenTable tScreen, "messages", "Every message, the newest first", "When,From,About,State,Begins", tRows
      remoteScreenButton tScreen, "open", "Open the chosen one", "contactOpen", "messages"
   else
      remoteScreenTable tScreen, "messages", "Messages" && tFirst && "to" && tFirst + tCount - 1 && "of" && tAll & ", the newest first", \
            "When,From,About,State,Begins", tRows
      remoteScreenButton tScreen, "open", "Open the chosen one", "contactOpen", "messages,page"
      remoteScreenAdd tScreen, "list", "page", empty, "Page", tPage
      repeat with tIndex = 1 to tPages
         put tIndex & return after tChoices
      end repeat
      remoteScreenChoices tScreen, "page", line 1 to -1 of tChoices
      remoteScreenButton tScreen, "show", "Show that page", "contactInbox", "page"
   end if
   remoteScreenButton tScreen, "survey", "The survey", "contactSurvey"
   remoteScreenButton tScreen, "export", "Copy all into a spreadsheet", "contactExport"
   remoteScreenButton tScreen, "signOut", "Sign out", "contactSignOut"
   if tCount is empty then
      put "No messages yet." into tScreen["message"]
   else if tOpen is empty then
      put "Every message is answered." into tScreen["message"]
   else
      put tOpen && "waiting for an answer." into tScreen["message"]
   end if
   return remoteScreenAnswer(tScreen)
end contactInbox

-- One message, whole.
function contactOpen pValues
   local tKey, tKept, tScreen, tWhen
   put ctChosen(pValues) into tKey
   if tKey is empty then return remoteScreenSay("Choose a message first.")
   put remoteStoreGet("messages", tKey) into tKept
   put tKept["when"] into tWhen
   convert tWhen to internet date
   put remoteScreen("A message from" && ctLine(tKept["name"])) into tScreen
   remoteScreenAdd tScreen, "label", "from", "From" && ctLine(tKept["name"]) && "(" & ctLine(tKept["email"]) & "), " & tWhen
   remoteScreenAdd tScreen, "label", "about", "About:" && ctLine(tKept["topic"])
   if tKept["survey"] is not empty then
      remoteScreenAdd tScreen, "label", "heard", kSurveyQuestion && ctLine(tKept["survey"])
   end if
   remoteScreenAdd tScreen, "area", "message", empty, "The message", ctText(tKept["message"])
   remoteScreenAdd tScreen, "field", "id", empty, "Its number", tKey
   if tKept["answered"] is true then
      remoteScreenButton tScreen, "mark", "Mark it waiting", "contactMark", "id"
   else
      remoteScreenButton tScreen, "mark", "Mark it answered", "contactMark", "id"
   end if
   remoteScreenAdd tScreen, "checkbox", "sure", "Yes, remove it for good"
   remoteScreenButton tScreen, "remove", "Remove", "contactRemove", "id,sure"
   remoteScreenButton tScreen, "back", "Back to the messages", "contactInbox", "id"
   return remoteScreenAnswer(tScreen)
end contactOpen

-- Answered, or waiting again.
function contactMark pValues
   local tKey, tKept
   put ctLine(pValues["id"]) into tKey
   remoteStoreLock "messages"
   put remoteStoreGet("messages", tKey) into tKept
   if tKept is an array then
      put not (tKept["answered"] is true) into tKept["answered"]
      remoteStorePut "messages", tKey, tKept
   end if
   remoteStoreUnlock "messages"
   if tKept is not an array then return remoteScreenSay("That message is not there any more.")
   return contactInbox(pValues)
end contactMark

function contactRemove pValues
   local tKey, tNone
   put ctLine(pValues["id"]) into tKey
   if pValues["sure"] is not true then return remoteScreenSay("Tick the box first: a message removed is gone.")
   if not remoteStoreHas("messages", tKey) then return remoteScreenSay("That message is not there any more.")
   remoteStoreDelete "messages", tKey
   return contactInbox(tNone)
end contactRemove

-- How the survey stands: each answer, how many gave it, and of how many.
function contactSurvey
   local tScreen, tKey, tKept, tCount, tChoice, tRows, tIndex, tAll
   put remoteScreen(kSurveyQuestion) into tScreen
   repeat for each line tKey in remoteStoreKeys("messages")
      put remoteStoreGet("messages", tKey) into tKept
      add 1 to tAll
      if tKept["survey"] is empty then
         add 1 to tCount["(none)"]
      else
         add 1 to tCount[tKept["survey"]]
      end if
   end repeat
   repeat for each line tChoice in ctLines(kSurveyChoices) & return & "(none)"
      add 1 to tIndex
      put tChoice into tRows[tIndex][1]
      put tCount[tChoice] + 0 into tRows[tIndex][2]
   end repeat
   remoteScreenTable tScreen, "answers", "The answers, of" && tAll + 0 && "messages", "Answer,How many", tRows
   remoteScreenButton tScreen, "back", "Back to the messages", "contactInbox"
   return remoteScreenAnswer(tScreen)
end contactSurvey

-- Every message as comma-separated values, which a spreadsheet opens:
-- in parts of kPart letters at most when they are more (the players
-- show no longer text), each part whole rows, the first with the
-- headings, the next to go below it.
function contactExport pValues
   local tScreen, tRow, tKey, tKept, tWhen, tParts, tCount, tPart, tIndex, tChoices
   put 1 into tCount
   put "When,Name,Email,About,Survey,Answered,Message" into tParts[1]
   repeat for each line tKey in ctNewestFirst()
      put remoteStoreGet("messages", tKey) into tKept
      put tKept["when"] into tWhen
      convert tWhen to internet date
      put ctCsv(tWhen) & "," & ctCsv(tKept["name"]) & "," & ctCsv(tKept["email"]) & "," & ctCsv(tKept["topic"]) & "," & \
            ctCsv(tKept["survey"]) & "," & ctCsv(tKept["answered"] is true) & "," & ctCsv(ctText(tKept["message"])) into tRow
      if the number of chars of tParts[tCount] + 1 + the number of chars of tRow > kPart then
         add 1 to tCount
         put tRow into tParts[tCount]
      else
         put return & tRow after tParts[tCount]
      end if
   end repeat
   put remoteScreen("Every message") into tScreen
   if tCount is 1 then
      remoteScreenAdd tScreen, "area", "csv", empty, "Copy this into a spreadsheet, or into a file whose name ends in .csv", tParts[1]
   else
      put pValues["part"] into tPart
      if tPart is not an integer or tPart < 1 or tPart > tCount then put 1 into tPart
      remoteScreenAdd tScreen, "area", "csv", empty, "Part" && tPart && "of" && tCount & \
            ": copy each part, in order, into a spreadsheet or a file whose name ends in .csv, the next below the one before", tParts[tPart]
      remoteScreenAdd tScreen, "list", "part", empty, "Part", tPart
      repeat with tIndex = 1 to tCount
         put tIndex & return after tChoices
      end repeat
      remoteScreenChoices tScreen, "part", line 1 to -1 of tChoices
      remoteScreenButton tScreen, "show", "Show that part", "contactExport", "part"
   end if
   remoteScreenButton tScreen, "back", "Back to the messages", "contactInbox", "csv"
   return remoteScreenAnswer(tScreen)
end contactExport

command contactSignOut
   remoteSignOut
   return contactOwner()
end contactSignOut

-- The address mail is sent from, for the page's mailFrom option, or
-- empty. (Not exposed: a client cannot call it. Settings that are
-- wrong name none here, and the handler that reads them next throws.)
function contactMailFrom
   local tSet, tError
   try
      put ctSettings() into tSet
   catch tError
      return empty
   end try
   return tSet["from"]
end contactMailFrom

----------------------------------------------------------------------
-- What the handlers share

-- Mails a message to the owner, when the settings say who that is.
-- What could not be mailed is in the log; the message is kept anyway.
private command ctMailOwner pKept
   local tSet, tBody
   put ctSettings() into tSet
   if tSet["to"] is empty or not remoteMailReady() then exit ctMailOwner
   put "From:" && pKept["name"] && "<" & pKept["email"] & ">" & return & \
         "About:" && pKept["topic"] & return into tBody
   if pKept["survey"] is not empty then put kSurveyQuestion && pKept["survey"] & return after tBody
   put return & pKept["message"] & return & return & "(message" && pKept["id"] & ")" & return after tBody
   remoteMail tSet["to"], "Contact:" && pKept["topic"] && "from" && char 1 to 60 of pKept["name"], tBody
   if the result is not empty then
      remoteLog "contact: message" && pKept["id"] && "was kept but not mailed:" && the result
   end if
end ctMailOwner

-- Where the time the form was shown to an address is kept: a digest of
-- the address, so that the store holds no address.
private function ctAddressKey
   local tHex
   get binaryDecode("H*", messageDigest(textEncode("contact" & return & remoteAddress(), "UTF-8"), "sha-256"), tHex)
   return tHex
end ctAddressKey

private command ctShown
   local tKey, tWhen
   remoteStorePut "shown", ctAddressKey(), the seconds
   -- the showings past their day are forgotten, now and then
   if random(20) is 1 then
      repeat for each line tKey in remoteStoreKeys("shown")
         put remoteStoreGet("shown", tKey) into tWhen
         if tWhen is not a number or the seconds - tWhen > kLatest then remoteStoreDelete "shown", tKey
      end repeat
   end if
end ctShown

private function ctShownAt
   local tWhen
   put remoteStoreGet("shown", ctAddressKey()) into tWhen
   if tWhen is not a number then return empty
   return tWhen
end ctShownAt

-- The keys of the messages, the newest first.
private function ctNewestFirst
   local tKeys, tKey, tLines, tKept
   repeat for each line tKey in remoteStoreKeys("messages")
      put remoteStoreGet("messages", tKey) into tKept
      put tKept["when"] & tab & tKey & return after tLines
   end repeat
   set the itemDelimiter to tab
   sort lines of tLines numeric descending by item 1 of each
   repeat for each line tKey in tLines
      if tKey is not empty then put item 2 of tKey & return after tKeys
   end repeat
   return line 1 to -1 of tKeys
end ctNewestFirst

-- The key of the row chosen in the table of contactInbox, on the page
-- it showed.
private function ctChosen pValues
   local tRow, tKeys, tPage
   put ctLine(pValues["messages"]) into tRow
   if tRow is not an integer or tRow < 1 or tRow > kPage then return empty
   put ctNewestFirst() into tKeys
   put ctPage(pValues, tKeys) into tPage
   return line (tPage - 1) * kPage + tRow of tKeys
end ctChosen

-- Which page of the inbox: the one pValues names, or the one the
-- message pValues["id"] is on, or the first.
private function ctPage pValues, pKeys
   local tPage, tPages, tAt
   if pValues is not an array then return 1
   put max(1, (the number of lines of pKeys + kPage - 1) div kPage) into tPages
   put ctLine(pValues["page"]) into tPage
   if tPage is an integer and tPage >= 1 and tPage <= tPages then return tPage
   if ctLine(pValues["id"]) is not empty then
      put lineOffset(ctLine(pValues["id"]), pKeys) into tAt
      if tAt > 0 and line tAt of pKeys is ctLine(pValues["id"]) then return (tAt - 1) div kPage + 1
   end if
   return 1
end ctPage

-- How many web addresses a text holds.
private function ctLinks pText
   local tCount, tWord
   put 0 into tCount
   replace return with space in pText
   repeat for each word tWord in pText
      if matchText(tWord, "(?i)(https?://|www\.)") then add 1 to tCount
   end repeat
   return tCount
end ctLinks

-- A cell of comma-separated values. A cell that begins as a formula
-- would is given an apostrophe first, so that a spreadsheet shows it
-- and does not run it: the text is a stranger's.
private function ctCsv pText
   if char 1 of pText is among the items of "=,+,-,@" or char 1 of pText is tab or char 1 of pText is numToCodepoint(13) then
      put "'" before pText
   end if
   if pText contains comma or pText contains quote or pText contains return or pText contains numToCodepoint(13) then
      replace quote with quote & quote in pText
      return quote & pText & quote
   end if
   return pText
end ctCsv

private function ctLines pItems
   replace comma with return in pItems
   return pItems
end ctLines

-- A text of a request or of the store: nothing a player refuses to show
-- (a NUL character) is kept or shown.
private function ctText pValue
   if pValue is an array then return empty
   replace numToCodepoint(0) with empty in pValue
   return pValue
end ctText

-- The same, on one line, without spaces at its ends: no line break and
-- no tab, which a table's cell cannot hold.
private function ctLine pValue
   put ctText(pValue) into pValue
   replace return with space in pValue
   replace numToCodepoint(13) with space in pValue
   replace tab with space in pValue
   return word 1 to -1 of pValue
end ctLine

-- "contact-settings.txt" beside this script. What it says is the
-- deployer's; nothing of a request is read here.
private function ctSettings
   local tFile, tSet, tLine, tName
   put the filename of me into tFile
   set the itemDelimiter to "/"
   put "contact-settings.txt" into the last item of tFile
   if there is no file tFile then return tSet
   set the itemDelimiter to ":"
   repeat for each line tLine in textDecode(url ("binfile:" & tFile), "UTF-8")
      put word 1 to -1 of tLine into tLine
      if tLine is empty or char 1 of tLine is "#" then next repeat
      put the toLower of word 1 to -1 of item 1 of tLine into tName
      if tName is not among the items of "to:from" then
         throw "contact: contact-settings.txt has a line that is neither to nor from"
      end if
      put word 1 to -1 of item 2 to -1 of tLine into tSet[tName]
      if not remoteIsAddress(tSet[tName]) then
         throw "contact: contact-settings.txt: the" && tName && "is one address, as you@example.org"
      end if
   end repeat
   return tSet
end ctSettings
