script "BeyondCheckupCard"
-- OXT-Beyond: the window of Beyond Checkup (tools/checkup/README.md). This is
-- the script of the stack's first card, and all of the window is in it: the
-- controls of both cards only send their messages here. What is checked, and
-- the report, are in the stack's script (checkup.livecodescript), which sends
-- ckShow when something has changed and ckFinished at the end.
--
-- tools/checkup/build-checkup.livecodescript has cwBuild make the controls
-- once, and they are saved in the stack. The colours are set each time it
-- opens, light or dark as the desktop is.

constant kWidth = 860
constant kHeight = 620
constant kPad = 24
constant kRowTop = 112
constant kRowHeight = 76
constant kRowGap = 8

local sShown

################################################################################
#
# Made once
#

command cwBuild
   local tPart, tTop
   set the defaultStack to the short name of this stack
   set the rect of this stack to 100, 80, 100 + kWidth, 80 + kHeight
   set the resizable of this stack to false
   set the name of card 1 to "Checkup"
   cwLabel "title", kPad, 22, 620, 56, "Beyond Checkup", 26, "bold", "ink"
   cwLabel "about", kPad, 60, 836, 96, "Checks how OXT-Beyond is doing on this computer. It takes about a minute, leaves your stacks and files alone, and sends nothing. At the end you read the report, and decide whether to share it.", 13, "plain", "quiet"
   put kRowTop into tTop
   repeat for each item tPart in "install,engine,text,response,speed"
      cwRow tPart, tTop
      add kRowHeight + kRowGap to tTop
   end repeat
   cwButton "start", 24, 556, 184, 590, "Start the checkup", "cwStart"
   cwButton "report", 196, 556, 356, 590, "See the report", "cwSeeReport"
   set the enabled of button "report" to false
   cwLabel "note", 376, 558, 836, 592, empty, 13, "plain", "quiet"

   create card "Report"
   go card "Report"
   cwLabel "title", kPad, 22, 560, 56, "Your report", 26, "bold", "ink"
   cwLabel "about", kPad, 60, 836, 96, "This is everything in the report. Take out what you do not want to share, then save it and attach it to a post on the OpenXTalk forum, or report a problem on GitHub.", 13, "plain", "quiet"
   create field "text"
   set the rect of it to kPad, 112, 560, 540
   set the lockText of field "text" to true
   set the traversalOn of field "text" to true
   set the vScrollbar of field "text" to true
   set the hScrollbar of field "text" to true
   set the dontWrap of field "text" to true
   set the threeD of field "text" to false
   set the borderWidth of field "text" to 1
   set the opaque of field "text" to true
   set the tabStops of field "text" to 170
   set the textSize of field "text" to 12
   set the margins of field "text" to 8
   set the cwLook of field "text" to "box"
   cwLabel "wantTitle", 580, 110, 836, 130, "What goes in", 13, "bold", "ink"
   put 132 into tTop
   repeat for each item tPart in "install,engine,text,response,speed"
      cwTick "want-" & tPart, 580, tTop, 836, cwName(tPart), true, "cwPreview"
      add 23 to tTop
   end repeat
   cwTick "stacks", 580, 254, 836, "Names of my stacks that keep it busy", false, "cwPreview"
   cwTick "fonts", 580, 277, 836, "The list of my fonts", false, "cwPreview"
   cwTick "picture", 580, 300, 836, "A picture of the text sample, beside it", false, "cwPreview"
   cwLabel "wordsTitle", 580, 336, 836, 354, "What went wrong, if anything did", 13, "bold", "ink"
   cwEntry "words", 580, 356, 836, 466
   cwLabel "nameTitle", 580, 476, 836, 496, "Your name on the forum, if you like", 13, "bold", "ink"
   cwEntry "name", 580, 498, 836, 524
   set the dontWrap of field "name" to true
   set the autoTab of field "name" to true
   cwButton "back", 24, 556, 104, 590, "Back", "cwBack"
   cwButton "forum", 116, 556, 246, 590, "Open the forum", "cwForum"
   cwButton "copy", 258, 556, 398, 590, "Copy a summary", "cwCopy"
   cwButton "github", 410, 556, 568, 590, "Report on GitHub...", "cwGitHub"
   set the enabled of button "github" to false
   cwButton "save", 580, 556, 836, 590, "Save the report...", "cwSave"
   cwLabel "note", 580, 530, 836, 550, empty, 12, "plain", "quiet"
   go card "Checkup"
   cwColour
end cwBuild

private function cwName pPart
   dispatch function "ckPartName" to this stack with pPart
   return the result
end cwName

private function cwAbout pPart
   switch pPart
      case "install"
         return "Is OXT-Beyond all there, and does every script of the IDE compile?"
      case "engine"
         return "Runs OXT-Beyond's own tests in engines without windows, beside this one."
      case "text"
         return "Can this computer show the writing systems of the world, at the width that is measured?"
      case "response"
         return "Do messages come on time, or does something keep the engine from resting?"
      case "speed"
         return "Times scripts, drawing, files, SQLite and the start of an engine."
   end switch
end cwAbout

private command cwRow pPart, pTop
   local tName
   put "row-" & pPart into tName
   create graphic tName
   set the style of graphic tName to "roundrect"
   set the roundRadius of graphic tName to 10
   set the opaque of graphic tName to true
   set the lineSize of graphic tName to 1
   set the rect of graphic tName to kPad, pTop, kWidth - kPad, pTop + kRowHeight
   set the cwLook of graphic tName to "panel"
   cwTick "do-" & pPart, 40, pTop + 13, 420, cwName(pPart), true, "cwTicked"
   set the textStyle of button ("do-" & pPart) to "bold"
   set the textSize of button ("do-" & pPart) to 14
   cwLabel "say-" & pPart, 60, pTop + 41, 820, pTop + kRowHeight - 10, cwAbout(pPart), 13, "plain", "quiet"
   create graphic ("dot-" & pPart)
   set the style of graphic ("dot-" & pPart) to "oval"
   set the opaque of graphic ("dot-" & pPart) to true
   set the lineSize of graphic ("dot-" & pPart) to 0
   set the rect of graphic ("dot-" & pPart) to 808, pTop + 17, 820, pTop + 29
   set the visible of graphic ("dot-" & pPart) to false
   cwLabel "state-" & pPart, 620, pTop + 18, 796, pTop + 36, empty, 13, "bold", "ink"
   set the textAlign of field ("state-" & pPart) to "right"
   create graphic ("bar-" & pPart)
   set the style of graphic ("bar-" & pPart) to "rectangle"
   set the opaque of graphic ("bar-" & pPart) to true
   set the lineSize of graphic ("bar-" & pPart) to 0
   set the rect of graphic ("bar-" & pPart) to 60, pTop + kRowHeight - 8, 62, pTop + kRowHeight - 5
   set the visible of graphic ("bar-" & pPart) to false
end cwRow

private command cwLabel pName, pLeft, pTop, pRight, pBottom, pText, pSize, pStyle, pLook
   create field pName
   set the rect of field pName to pLeft - 4, pTop - 4, pRight + 4, pBottom + 4
   set the lockText of field pName to true
   set the traversalOn of field pName to false
   set the threeD of field pName to false
   set the borderWidth of field pName to 0
   set the opaque of field pName to false
   -- (with none, the tops of the letters are cut off)
   set the margins of field pName to 4
   set the textSize of field pName to pSize
   set the textStyle of field pName to pStyle
   set the cwLook of field pName to pLook
   put pText into field pName
end cwLabel

private command cwEntry pName, pLeft, pTop, pRight, pBottom
   create field pName
   set the rect of field pName to pLeft, pTop, pRight, pBottom
   set the threeD of field pName to false
   set the borderWidth of field pName to 1
   set the opaque of field pName to true
   set the margins of field pName to 6
   set the textSize of field pName to 12
   set the cwLook of field pName to "box"
   set the script of field pName to cwSends("textChanged", "cwPreview") & return & cwSends("closeField", "cwPreview")
end cwEntry

private command cwTick pName, pLeft, pTop, pRight, pLabel, pOn, pMessage
   create button pName
   set the style of button pName to "checkbox"
   set the showBorder of button pName to false
   set the hiliteBorder of button pName to false
   set the hiliteFill of button pName to false
   set the borderWidth of button pName to 0
   set the opaque of button pName to false
   set the rect of button pName to pLeft, pTop, pRight, pTop + 22
   set the label of button pName to pLabel
   set the hilite of button pName to pOn
   set the textSize of button pName to 13
   set the cwLook of button pName to "ink"
   set the script of button pName to cwSends("mouseUp", pMessage)
end cwTick

private command cwButton pName, pLeft, pTop, pRight, pBottom, pLabel, pMessage
   create button pName
   set the rect of button pName to pLeft, pTop, pRight, pBottom
   set the label of button pName to pLabel
   set the textSize of button pName to 13
   set the script of button pName to cwSends("mouseUp", pMessage)
end cwButton

-- The script of a control: its message, sent on to this card
private function cwSends pMessage, pTo
   return "on" && pMessage & return & "   send" && quote & pTo & quote && "to card 1 of this stack" & return & "end" && pMessage & return
end cwSends

################################################################################
#
# Colours
#

private function cwDark
   local tDark, tError
   try
      put value("the systemAppearance") is "dark" into tDark
   catch tError
      put false into tDark
   end try
   return tDark
end cwDark

private function cwInk pLook
   local tDark
   put cwDark() into tDark
   switch pLook
      case "back"
         if tDark then return "30,32,38"
         return "244,245,248"
      case "panel"
         if tDark then return "42,45,53"
         return "255,255,255"
      case "line"
         if tDark then return "66,70,82"
         return "214,218,226"
      case "ink"
         if tDark then return "240,241,245"
         return "28,31,38"
      case "quiet"
         if tDark then return "176,181,194"
         return "88,94,108"
      case "running"
         if tDark then return "110,168,255"
         return "36,104,216"
      case "good"
         if tDark then return "92,200,130"
         return "24,132,72"
      case "look"
         if tDark then return "240,184,76"
         return "168,104,0"
      case "bad"
         if tDark then return "255,124,116"
         return "196,40,36"
   end switch
   return cwInk("quiet")
end cwInk

command cwColour
   local tCard, tNumber, tObject, tLook
   lock screen
   set the backgroundColor of the owner of me to cwInk("back")
   repeat for each line tCard in the long id of me & return & cwReportCard()
      repeat with tNumber = 1 to the number of controls of tCard
         put the long id of control tNumber of tCard into tObject
         put the cwLook of tObject into tLook
         switch tLook
            case "panel"
               set the backgroundColor of tObject to cwInk("panel")
               set the foregroundColor of tObject to cwInk("line")
               break
            case "box"
               set the backgroundColor of tObject to cwInk("panel")
               set the foregroundColor of tObject to cwInk("ink")
               set the borderColor of tObject to cwInk("line")
               break
            case "ink"
            case "quiet"
               set the foregroundColor of tObject to cwInk(tLook)
               break
         end switch
      end repeat
   end repeat
   put empty into sShown
   ckShow
   unlock screen
end cwColour

on preOpenCard
   if the number of this card is 1 then
      cwColour
   end if
   pass preOpenCard
end preOpenCard

on systemAppearanceChanged
   cwColour
   pass systemAppearanceChanged
end systemAppearanceChanged

################################################################################
#
# The checkup
#

-- (never "this stack": that is the stack in front, which can be another while
-- the checkup runs)
private function cwReportCard
   local tStack
   put the long id of the owner of me into tStack
   return the long id of card "Report" of tStack
end cwReportCard

private function cwAsk pFunction, pOne, pTwo
   local tStack
   put the long id of the owner of me into tStack
   dispatch function pFunction to tStack with pOne, pTwo
   return the result
end cwAsk

on cwTicked
   put empty into sShown
   ckShow
end cwTicked

on cwStart
   local tPart, tOptions
   if cwAsk("ckRunning") then
      dispatch "ckStop" to the owner of me
      exit cwStart
   end if
   repeat for each item tPart in cwAsk("ckParts")
      if the hilite of button ("do-" & tPart) of me then
         put tPart & comma after tOptions["parts"]
      end if
   end repeat
   if tOptions["parts"] is empty then
      set the text of field "note" of me to "Tick something to check first."
      exit cwStart
   end if
   delete the last char of tOptions["parts"]
   dispatch "ckStart" to the owner of me with tOptions
end cwStart

on ckShow
   local tPart, tState, tText, tCard, tRunning, tNow, tProgress, tDone
   put the long id of me into tCard
   put cwAsk("ckRunning") into tRunning
   lock screen
   repeat for each item tPart in cwAsk("ckParts")
      put cwAsk("ckFound", tPart, "state") into tState
      put cwAsk("ckFound", tPart, "headline") into tText
      put cwAsk("ckFound", tPart, "progress") into tProgress
      if tState is not empty and tState is not "running" then
         put true into tDone
      end if
      put tState & tab & tText & tab & tProgress & tab & tRunning & tab & the hilite of button ("do-" & tPart) of tCard into tNow
      if sShown[tPart] is tNow then
         next repeat
      end if
      put tNow into sShown[tPart]
      if tState is empty then
         set the text of field ("say-" & tPart) of tCard to cwAbout(tPart)
         set the text of field ("state-" & tPart) of tCard to empty
         set the visible of graphic ("dot-" & tPart) of tCard to false
      else
         set the text of field ("say-" & tPart) of tCard to tText
         set the text of field ("state-" & tPart) of tCard to cwAsk("ckStateWord", tState)
         set the foregroundColor of field ("state-" & tPart) of tCard to cwInk(tState)
         set the backgroundColor of graphic ("dot-" & tPart) of tCard to cwInk(tState)
         set the visible of graphic ("dot-" & tPart) of tCard to true
      end if
      set the enabled of button ("do-" & tPart) of tCard to not tRunning
      if tState is "running" and tProgress is a number then
         set the backgroundColor of graphic ("bar-" & tPart) of tCard to cwInk("running")
         set the rect of graphic ("bar-" & tPart) of tCard to 60, the top of graphic ("bar-" & tPart) of tCard, \
               62 + round(758 * tProgress), the bottom of graphic ("bar-" & tPart) of tCard
         set the visible of graphic ("bar-" & tPart) of tCard to true
      else
         set the visible of graphic ("bar-" & tPart) of tCard to false
      end if
   end repeat
   if tRunning is true then
      put "Stop" into tText
   else if tDone is true then
      put "Start again" into tText
   else
      put "Start the checkup" into tText
   end if
   if the label of button "start" of tCard is not tText then
      set the label of button "start" of tCard to tText
   end if
   set the enabled of button "report" of tCard to (tDone is true and tRunning is not true)
   unlock screen
end ckShow

on ckFinished
   if cwAsk("ckHasProblem") is true then
      set the text of field "note" of me to "A problem was found. Nothing has been sent: see the report, and please report it from there."
   else
      set the text of field "note" of me to "Done. Nothing has been sent: see the report, and share it if you like."
   end if
end ckFinished

################################################################################
#
# The report
#

private function cwOptions
   local tOptions, tCard, tPart
   put cwReportCard() into tCard
   repeat for each item tPart in cwAsk("ckParts")
      if not the hilite of button ("want-" & tPart) of tCard then
         put tPart & comma after tOptions["without"]
      end if
   end repeat
   put the hilite of button "stacks" of tCard into tOptions["stacks"]
   put the hilite of button "fonts" of tCard into tOptions["fonts"]
   put the text of field "words" of tCard into tOptions["words"]
   put the text of field "name" of tCard into tOptions["name"]
   return tOptions
end cwOptions

on cwSeeReport
   local tCard
   put cwReportCard() into tCard
   set the text of field "note" of tCard to empty
   cwPreview
   go to tCard
end cwSeeReport

on cwBack
   go to me
end cwBack

on cwPreview
   local tScroll, tField, tCard, tIssue
   put cwReportCard() into tCard
   put the long id of field "text" of tCard into tField
   lock screen
   put the scroll of tField into tScroll
   set the text of tField to cwAsk("ckReport", cwOptions())
   set the scroll of tField to tScroll
   -- (an issue is for something that is wrong: found here, or told by the user)
   put cwAsk("ckIssueNow") into tIssue
   set the enabled of button "github" of tCard to \
         (tIssue["address"] is not empty and (cwAsk("ckHasProblem") is true or word 1 of field "words" of tCard is not empty))
   unlock screen
end cwPreview

private function cwFileName
   local tMade, tCard
   put cwReportCard() into tCard
   put line 3 of the text of field "text" of tCard into tMade
   set the itemDelimiter to tab
   put item 2 of tMade into tMade
   replace ":" with "." in tMade
   return "Beyond Checkup" && word 1 to 2 of tMade & ".txt"
end cwFileName

on cwSave
   local tFile, tPicture, tCard
   put cwReportCard() into tCard
   cwPreview
   ask file "Save the report as:" with (specialFolderPath("desktop") & "/" & cwFileName())
   if it is empty then
      exit cwSave
   end if
   put it into tFile
   put textEncode(the text of field "text" of tCard, "UTF-8") into url ("binfile:" & tFile)
   if the result is not empty then
      answer "The report could not be saved there. Try another folder."
      exit cwSave
   end if
   if the hilite of button "picture" of tCard then
      put cwAsk("ckTextPicture") into tPicture
      if tPicture is not empty then
         if tFile ends with ".txt" then
            delete char -4 to -1 of tFile
         end if
         put tPicture into url ("binfile:" & tFile & ".png")
      end if
   end if
   set the text of field "note" of tCard to "Saved."
end cwSave

on cwCopy
   local tCard
   put cwReportCard() into tCard
   set the clipboardData["text"] to cwAsk("ckSummary")
   set the text of field "note" of tCard to "Copied. Paste it into your post."
end cwCopy

-- GitHub in the user's browser, with an issue filled in that says what was
-- found. The report is too long for an address, so it goes onto the clipboard
-- for the user to paste. They read it there, and send it or do not.
on cwGitHub
   local tCard, tIssue
   put cwReportCard() into tCard
   cwPreview
   put cwAsk("ckIssueNow", the text of field "words" of tCard) into tIssue
   if tIssue["address"] is empty then
      exit cwGitHub
   end if
   answer "Your browser will open GitHub with an issue that says what was found." & return & return & \
         "The whole report goes onto your clipboard. Click between the two lines at the end of the issue, paste it, and press Create." & return & return & \
         "You need a GitHub account, and everybody can read the issue." with "Cancel" or "Open GitHub"
   if it is not "Open GitHub" then
      exit cwGitHub
   end if
   set the clipboardData["text"] to the text of field "text" of tCard
   launch url tIssue["address"]
   set the text of field "note" of tCard to "The report is on your clipboard."
end cwGitHub

on cwForum
   launch url "https://openxtalk.org/forum/"
end cwForum
