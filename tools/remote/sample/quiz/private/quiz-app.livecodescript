script "QuizApp"
-- Beyond Remote's classroom quiz: a quiz whose answers stay on the
-- server. A quiz stack handed to students holds its answers, and anyone
-- can read them out of it; here the students are given the screen
-- player (a stack, or a web page) and nothing else, the questions are
-- sent without their answers, and the marks are worked out here.
--
-- The first person to join is the teacher, and needs no class code. The
-- teacher sets one, writes the quizzes and reads the marks; everyone who
-- joins after them gives the code and is a student. Each student hands
-- each quiz in once.
--
-- Every handler here answers with a screen, made with the library's
-- remoteScreen helpers. The next line marks this script as one that
-- stays on the server.

-- beyond-remote: server-only

constant kMostQuestions = 50
constant kMostChoices = 8
constant kMostQuizzes = 200

----------------------------------------------------------------------
-- Signing in, and joining the class

-- The first screen: a quiz list for whoever is signed in, or a screen to
-- sign in or join on.
function quizHome
   if remoteUser() is empty then return qzSignInScreen(empty)
   if remoteHasRole("teacher") then return qzTeacherScreen(empty)
   return qzStudentScreen(empty)
end quizHome

function quizSignIn pValues
   if not remoteUserSignIn(qzLine(pValues["name"]), qzText(pValues["password"])) then
      return remoteScreenSay("That name and password do not match.")
   end if
   return quizHome()
end quizSignIn

-- Joining makes an account. The first to join is the teacher; after
-- that the class code is needed, which only the teacher can tell.
function quizJoin pValues
   local tName, tPassword, tCode, tKept, tWhy
   put qzLine(pValues["name"]) into tName
   put qzText(pValues["password"]) into tPassword
   put qzLine(pValues["code"]) into tCode
   remoteStoreLock "class"
   if remoteStoreGet("class", "teacher") is empty then
      remoteUserAdd tName, tPassword, "teacher"
      put the result into tWhy
      if tWhy is empty then
         remoteStorePut "class", "teacher", tName
      end if
   else
      put remoteStoreGet("class", "code") into tKept
      if tKept is empty then
         put "no_code" into tWhy
      else if tCode is not tKept then
         put "bad_code" into tWhy
      else
         remoteUserAdd tName, tPassword
         put the result into tWhy
      end if
   end if
   remoteStoreUnlock "class"
   switch tWhy
      case empty
         break
      case "no_code"
         return remoteScreenSay("The teacher has not set a class code yet.")
      case "bad_code"
         return qzErrors("code", "That is not the class code. Ask your teacher for it.")
      default
         return remoteScreenSay(remoteUserProblem(tWhy))
   end switch
   get remoteUserSignIn(tName, tPassword)
   return quizHome()
end quizJoin

function quizSignOut
   remoteSignOut
   return qzSignInScreen("Signed out.")
end quizSignOut

private function qzSignInScreen pMessage
   local tScreen
   put remoteScreen("Class quiz") into tScreen
   remoteScreenAdd tScreen, "field", "name", empty, "Your name"
   remoteScreenAdd tScreen, "password", "password", empty, "Password"
   remoteScreenAdd tScreen, "field", "code", empty, "Class code"
   if remoteStoreGet("class", "teacher") is empty then
      remoteScreenSet tScreen, "code", "hint", "Nobody has joined yet: the first to join is the teacher, and needs no code."
   else
      remoteScreenSet tScreen, "code", "hint", "To join the class: your teacher gives you the code."
   end if
   remoteScreenButton tScreen, "signIn", "Sign in", "quizSignIn", "name,password"
   remoteScreenButton tScreen, "join", "Join the class", "quizJoin", "name,password,code"
   if pMessage is not empty then put pMessage into tScreen["message"]
   return remoteScreenAnswer(tScreen)
end qzSignInScreen

----------------------------------------------------------------------
-- Students

private function qzStudentScreen pMessage
   local tScreen, tTitles, tTitle, tRows, tCount, tMark
   put remoteScreen("Quizzes") into tScreen
   remoteScreenAdd tScreen, "label", "who", "Signed in as" && remoteUser() & "."
   put qzTitles() into tTitles
   repeat for each line tTitle in tTitles
      add 1 to tCount
      put remoteStoreGet("quizzes", tTitle) into tMark
      put tTitle into tRows[tCount][1]
      put the number of elements of tMark["questions"] into tRows[tCount][2]
      put remoteStoreGet("marks", qzMarkKey(tTitle, remoteUser())) into tMark
      if tMark is an array then
         put tMark["right"] && "of" && tMark["of"] into tRows[tCount][3]
      else
         put "-" into tRows[tCount][3]
      end if
   end repeat
   remoteScreenTable tScreen, "quizzes", "Quizzes", "Quiz,Questions,Your mark", tRows
   remoteScreenButton tScreen, "open", "Take the quiz chosen", "quizOpen", "quizzes"
   remoteScreenButton tScreen, "signOut", "Sign out", "quizSignOut", "quizzes"
   if pMessage is not empty then
      put pMessage into tScreen["message"]
   else if tTitles is empty then
      put "There are no quizzes yet." into tScreen["message"]
   end if
   return remoteScreenAnswer(tScreen)
end qzStudentScreen

-- A quiz's questions, each with its choices: never which one is right.
function quizOpen pValues
   local tTitle, tQuiz, tScreen, tIndex, tMark
   put qzChosen(pValues["quizzes"]) into tTitle
   if tTitle is empty then return remoteScreenSay("Choose a quiz in the table first.")
   put remoteStoreGet("quizzes", tTitle) into tQuiz
   put remoteStoreGet("marks", qzMarkKey(tTitle, remoteUser())) into tMark
   if tMark is an array then
      return remoteScreenSay("You handed" && tTitle && "in already:" && tMark["right"] && "of" && tMark["of"] & ".")
   end if
   put remoteScreen(tTitle) into tScreen
   -- (the quiz this screen is of, sent with the answers: a choice of one)
   remoteScreenAdd tScreen, "radio", "quiz", empty, "Quiz", tTitle
   remoteScreenChoices tScreen, "quiz", tTitle
   repeat with tIndex = 1 to the number of elements of tQuiz["questions"]
      remoteScreenAdd tScreen, "radio", "q" & tIndex, empty, tIndex & "." && tQuiz["questions"][tIndex]["text"]
      remoteScreenChoices tScreen, "q" & tIndex, tQuiz["questions"][tIndex]["choices"]
   end repeat
   remoteScreenButton tScreen, "handIn", "Hand it in", "quizHandIn"
   remoteScreenButton tScreen, "back", "Back", "quizHome", "quiz"
   return remoteScreenAnswer(tScreen)
end quizOpen

-- The answers, marked here. A quiz is handed in once.
function quizHandIn pValues
   local tTitle, tQuiz, tErrors, tIndex, tKey, tMark, tScreen, tRight
   put qzLine(pValues["quiz"]) into tTitle
   put remoteStoreGet("quizzes", tTitle) into tQuiz
   if tTitle is empty or tQuiz is not an array then return remoteScreenSay("That quiz is no longer there.")
   repeat with tIndex = 1 to the number of elements of tQuiz["questions"]
      if qzLine(pValues["q" & tIndex]) is empty then put "Choose an answer." into tErrors["q" & tIndex]
   end repeat
   if tErrors is an array then
      put 1 into tScreen["screens"]
      put tErrors into tScreen["errors"]
      put "Answer every question first." into tScreen["message"]
      return remoteScreenAnswer(tScreen)
   end if
   put qzMarkKey(tTitle, remoteUser()) into tKey
   remoteStoreLock "marks"
   put remoteStoreGet("marks", tKey) into tMark
   if tMark is an array then
      remoteStoreUnlock "marks"
      return remoteScreenSay("You handed" && tTitle && "in already:" && tMark["right"] && "of" && tMark["of"] & ".")
   end if
   put 0 into tRight
   repeat with tIndex = 1 to the number of elements of tQuiz["questions"]
      if qzLine(pValues["q" & tIndex]) is tQuiz["questions"][tIndex]["right"] then
         add 1 to tRight
         put true into tMark["each"][tIndex]
      else
         put false into tMark["each"][tIndex]
      end if
   end repeat
   put remoteUser() into tMark["name"]
   put tTitle into tMark["title"]
   put tRight into tMark["right"]
   put the number of elements of tQuiz["questions"] into tMark["of"]
   put the seconds into tMark["when"]
   remoteStorePut "marks", tKey, tMark
   remoteStoreUnlock "marks"

   put remoteScreen("Handed in:" && tTitle) into tScreen
   remoteScreenAdd tScreen, "label", "mark", "You got" && tRight && "of" && tMark["of"] & "."
   repeat with tIndex = 1 to tMark["of"]
      if tMark["each"][tIndex] then
         remoteScreenAdd tScreen, "label", "a" & tIndex, tIndex & ". Right."
      else
         remoteScreenAdd tScreen, "label", "a" & tIndex, tIndex & ". Not right."
      end if
   end repeat
   remoteScreenButton tScreen, "back", "Back to the quizzes", "quizHome"
   return remoteScreenAnswer(tScreen)
end quizHandIn

----------------------------------------------------------------------
-- The teacher

private function qzTeacherScreen pMessage
   local tScreen, tTitles, tTitle, tRows, tCount, tCode, tQuiz
   put remoteScreen("Your quizzes") into tScreen
   remoteScreenAdd tScreen, "label", "who", "Signed in as" && remoteUser() & ", the teacher."
   put remoteStoreGet("class", "code") into tCode
   if tCode is empty then
      remoteScreenAdd tScreen, "label", "code", "There is no class code yet: set one, and give it to your students to join with."
   else
      remoteScreenAdd tScreen, "label", "code", "The class code is" && tCode & "."
   end if
   remoteScreenAdd tScreen, "field", "newCode", empty, "A new class code"
   remoteScreenButton tScreen, "setCode", "Set the code", "quizSetCode", "newCode"
   put qzTitles() into tTitles
   repeat for each line tTitle in tTitles
      add 1 to tCount
      put remoteStoreGet("quizzes", tTitle) into tQuiz
      put tTitle into tRows[tCount][1]
      put the number of elements of tQuiz["questions"] into tRows[tCount][2]
      put qzHandedIn(tTitle) into tRows[tCount][3]
   end repeat
   remoteScreenTable tScreen, "quizzes", "Quizzes", "Quiz,Questions,Handed in", tRows
   remoteScreenButton tScreen, "edit", "Open the quiz chosen", "quizEdit", "quizzes"
   remoteScreenButton tScreen, "new", "New quiz", "quizNew", "newCode"
   remoteScreenButton tScreen, "marks", "Marks", "quizMarks", "newCode"
   remoteScreenButton tScreen, "signOut", "Sign out", "quizSignOut", "newCode"
   if pMessage is not empty then put pMessage into tScreen["message"]
   return remoteScreenAnswer(tScreen)
end qzTeacherScreen

function quizSetCode pValues
   local tCode
   put qzLine(pValues["newCode"]) into tCode
   if not matchText(tCode, "^[A-Za-z0-9-]{4,30}$") then
      return qzErrors("newCode", "A code is 4 to 30 letters, digits and dashes.")
   end if
   remoteStorePut "class", "code", tCode
   return qzTeacherScreen("Students join with" && tCode && "now.")
end quizSetCode

function quizNew
   return qzEditScreen(empty, empty, empty)
end quizNew

function quizEdit pValues
   local tTitle, tQuiz
   put qzChosen(pValues["quizzes"]) into tTitle
   if tTitle is empty then return remoteScreenSay("Choose a quiz in the table first.")
   put remoteStoreGet("quizzes", tTitle) into tQuiz
   return qzEditScreen(tTitle, tQuiz["text"], empty)
end quizEdit

private function qzEditScreen pTitle, pText, pMessage
   local tScreen
   if pTitle is empty then
      put remoteScreen("A new quiz") into tScreen
   else
      put remoteScreen(pTitle) into tScreen
   end if
   remoteScreenAdd tScreen, "field", "title", empty, "Title", pTitle
   remoteScreenSet tScreen, "title", "hint", "Saving under another title makes another quiz."
   remoteScreenAdd tScreen, "area", "questions", empty, "Questions", pText
   remoteScreenSet tScreen, "questions", "hint", "A question on a line, then its answers: * before the right one, - before the others. A blank line between questions."
   remoteScreenButton tScreen, "save", "Save", "quizSave", "title,questions"
   if pTitle is not empty then
      remoteScreenAdd tScreen, "checkbox", "sure", "Yes, remove this quiz and its marks", empty, false
      remoteScreenButton tScreen, "remove", "Remove", "quizRemove", "title,sure"
   end if
   remoteScreenButton tScreen, "back", "Back", "quizHome", "title"
   if pMessage is not empty then put pMessage into tScreen["message"]
   return remoteScreenAnswer(tScreen)
end qzEditScreen

function quizSave pValues
   local tTitle, tText, tQuestions, tWhy, tQuiz
   put qzLine(pValues["title"]) into tTitle
   put qzText(pValues["questions"]) into tText
   if tTitle is empty or the number of chars of tTitle > 60 then
      return qzErrors("title", "A title is 1 to 60 characters.")
   end if
   put qzParse(tText, tQuestions) into tWhy
   if tWhy is not empty then return qzErrors("questions", tWhy)
   if not remoteStoreHas("quizzes", tTitle) and the number of lines of qzTitles() >= kMostQuizzes then
      return remoteScreenSay("There are" && kMostQuizzes && "quizzes already: remove one first.")
   end if
   put remoteStoreGet("quizzes", tTitle) into tQuiz
   if tQuiz["created"] is empty then put the seconds into tQuiz["created"]
   put tTitle into tQuiz["title"]
   put tText into tQuiz["text"]
   put tQuestions into tQuiz["questions"]
   remoteStorePut "quizzes", tTitle, tQuiz
   return qzEditScreen(tTitle, tText, "Saved:" && the number of elements of tQuestions && "questions.")
end quizSave

function quizRemove pValues
   local tTitle, tKey
   put qzLine(pValues["title"]) into tTitle
   if not remoteStoreHas("quizzes", tTitle) then return remoteScreenSay("There is no quiz of that title.")
   if pValues["sure"] is not true then return qzErrors("sure", "Tick this to remove the quiz.")
   remoteStoreDelete "quizzes", tTitle
   remoteStoreLock "marks"
   repeat for each line tKey in remoteStoreKeys("marks")
      if item 1 of tKey is qzHex(tTitle) then remoteStoreDelete "marks", tKey
   end repeat
   remoteStoreUnlock "marks"
   return qzTeacherScreen(tTitle && "is removed.")
end quizRemove

-- Every mark, as a table and as lines to copy into a spreadsheet.
function quizMarks
   local tScreen, tKey, tMark, tRows, tCount, tCsv, tWhen
   put remoteScreen("Marks") into tScreen
   put "Student,Quiz,Right,Of,Handed in" into tCsv
   repeat for each line tKey in qzSorted(remoteStoreKeys("marks"))
      put remoteStoreGet("marks", tKey) into tMark
      if tMark is not an array then next repeat
      add 1 to tCount
      put tMark["when"] into tWhen
      convert tWhen to internet date
      put tMark["name"] into tRows[tCount][1]
      put tMark["title"] into tRows[tCount][2]
      put tMark["right"] && "of" && tMark["of"] into tRows[tCount][3]
      put tWhen into tRows[tCount][4]
      put return & qzCsv(tMark["name"]) & "," & qzCsv(tMark["title"]) & "," & tMark["right"] & "," & tMark["of"] & "," & qzCsv(tWhen) after tCsv
   end repeat
   remoteScreenTable tScreen, "marks", "Every mark", "Student,Quiz,Mark,Handed in", tRows
   remoteScreenAdd tScreen, "area", "csv", empty, "The same, to copy into a spreadsheet", tCsv
   remoteScreenButton tScreen, "back", "Back", "quizHome", "csv"
   if tCount is empty then put "Nobody has handed a quiz in yet." into tScreen["message"]
   return remoteScreenAnswer(tScreen)
end quizMarks

----------------------------------------------------------------------
-- What the handlers share

-- The titles of the quizzes, sorted.
private function qzTitles
   local tTitles
   put remoteStoreKeys("quizzes") into tTitles
   sort lines of tTitles
   return tTitles
end qzTitles

-- The title of the row chosen in a table of qzTitles().
private function qzChosen pRow
   put qzLine(pRow) into pRow
   if pRow is not an integer or pRow < 1 then return empty
   return line pRow of qzTitles()
end qzChosen

-- Where a student's mark of a quiz is kept: the quiz, and the user's id
-- (a name a removed user had, taken again, is another user).
private function qzMarkKey pTitle, pName
   return qzHex(pTitle) & "," & remoteUserId(pName)
end qzMarkKey

private function qzHex pText
   local tHex
   get binaryDecode("H*", sha1Digest(textEncode(pText, "UTF-8")), tHex)
   return tHex
end qzHex

private function qzHandedIn pTitle
   local tKey, tCount
   put 0 into tCount
   repeat for each line tKey in remoteStoreKeys("marks")
      if item 1 of tKey is qzHex(pTitle) then add 1 to tCount
   end repeat
   return tCount
end qzHandedIn

private function qzSorted pLines
   sort lines of pLines
   return pLines
end qzSorted

-- A value a screen sent, as text (an array is no text).
private function qzText pValue
   if pValue is an array then return empty
   return pValue
end qzText

-- The same, on one line, without spaces at its ends.
private function qzLine pValue
   put qzText(pValue) into pValue
   replace return with space in pValue
   replace numToCodepoint(13) with space in pValue
   return word 1 to -1 of pValue
end qzLine

private function qzCsv pText
   replace quote with quote & quote in pText
   if pText contains comma or pText contains quote then return quote & pText & quote
   return pText
end qzCsv

-- An answer that puts pText under the control named pName.
private function qzErrors pName, pText
   local tAnswer
   put 1 into tAnswer["screens"]
   put pText into tAnswer["errors"][pName]
   return remoteScreenAnswer(tAnswer)
end qzErrors

-- Reads a quiz as the teacher writes it into rQuestions (each with its
-- text, its choices and the right one); empty, or what is wrong.
private function qzParse pText, @rQuestions
   local tLine, tCount, tQuestion, tWhy, tAt, tChoice
   put empty into rQuestions
   replace numToCodepoint(13) with empty in pText
   put 0 into tCount
   repeat for each line tLine in pText & return
      add 1 to tAt
      put word 1 to -1 of tLine into tLine
      if tLine is empty then
         if tQuestion is an array then
            put qzQuestionProblem(tQuestion) into tWhy
            if tWhy is not empty then return "Question" && tCount + 1 & ":" && tWhy
            add 1 to tCount
            if tCount > kMostQuestions then return "A quiz has" && kMostQuestions && "questions at most."
            put tQuestion into rQuestions[tCount]
            put empty into tQuestion
         end if
         next repeat
      end if
      if char 1 of tLine is among the items of "*,-" then
         if tQuestion["text"] is empty then return "Line" && tAt & ": an answer before its question."
         add 1 to tQuestion["count"]
         put char 2 to -1 of tLine into tChoice
         put word 1 to -1 of tChoice into tQuestion["choices"][tQuestion["count"]]
         if char 1 of tLine is "*" then
            if tQuestion["right"] is not empty then return "Line" && tAt & ": a question has one right answer."
            put tQuestion["choices"][tQuestion["count"]] into tQuestion["right"]
         end if
      else
         if tQuestion["count"] > 0 then return "Line" && tAt & ": a question's text goes before its answers (a blank line between questions)."
         if tQuestion["text"] is not empty then put space after tQuestion["text"]
         put tLine after tQuestion["text"]
      end if
   end repeat
   if tCount is 0 then return "Write at least one question."
   return empty
end qzParse

private function qzQuestionProblem @rQuestion
   local tIndex, tSeen
   if the number of chars of rQuestion["text"] > 300 then return "a question is 300 characters at most."
   if rQuestion["count"] < 2 or rQuestion["count"] > kMostChoices then return "a question has 2 to" && kMostChoices && "answers."
   if rQuestion["right"] is empty then return "mark the right answer with *."
   repeat with tIndex = 1 to rQuestion["count"]
      if rQuestion["choices"][tIndex] is empty or the number of chars of rQuestion["choices"][tIndex] > 200 then
         return "an answer is 1 to 200 characters."
      end if
      if rQuestion["choices"][tIndex] is among the lines of tSeen then return "two answers are the same."
      put rQuestion["choices"][tIndex] & return after tSeen
   end repeat
   delete variable rQuestion["count"]
   return empty
end qzQuestionProblem
