script "revComponents"
-- OXT-Beyond Experimental: Tools > Components..., which adds what a Core
-- download leaves out: the standalone runtimes for other platforms, and
-- the xTalk Suite's extensions.
--
-- A switch above the list shows the runtimes or the extensions. Each has
-- a page that says whether this install has it (as part of the program,
-- or added here), what it is, and where it comes from. Install downloads
-- it from this version's release and installs it once it is the size and
-- the SHA-256 the release's list of components gives; an extension that
-- needs another member of the suite gets that one first. Remove takes
-- away one that was added here (never one that is part of the program).
-- Install from File... installs a component downloaded before, checked
-- against the release's list when it is at hand; when it is not, the
-- window asks first.
--
-- The reading, the checking and the installing are the library
-- oxtComponents' (Toolset/libraries/oxtcomponents.livecodescript); this
-- script lists and asks. The list needs nothing from the site: the
-- runtimes are the library's table and the extensions a Core left out
-- are in its catalog. The release's list is asked for when the window
-- opens, for the sizes and for Install.
--
-- It is drawn by revLearnKit, which is its behavior, as the Community
-- Stacks window is. It is a script-only stack, so it keeps no controls:
-- this script builds them when it opens. Its name begins with "rev", so
-- the IDE treats it as one of its own windows.
--
-- tests/lcs/components runs the library in the engine;
-- tools/ci/tests/test_components_ide.py holds this window's wiring; and
-- the IDE tour's step components runs the window on a release folder.

constant kWidth = 900
constant kHeight = 600
constant kSide = 264
constant kHeaderHeight = 96
constant kFootHeight = 66
constant kPad = 32
constant kIndexLine = 30

-- What the window lists ("runtimes" or "extensions"), the components of
-- it (an array by number, each an entry as the library's index gives
-- one), how many, and the one in front, by number
local sMode, sList, sCount, sPage
-- The release's list of components: "loading", "ready" or "problem";
-- the list read, and why there is none
local sIndexState, sIndex, sIndexProblem
-- This IDE's version; true while something is fetched or installed;
-- what the foot says meanwhile, and what is being downloaded
local sVersion, sBusy, sProgress, sDoing

################################################################################
#
# Opening
#

-- Opens the window on pMode ("runtimes" or "extensions"), and on the
-- component pId when given
command revComponentsShow pMode, pId
   if pMode is not "extensions" then
      put "runtimes" into pMode
   end if
   if the mode of me is 0 then
      put pMode into sMode
      put empty into sPage
      put empty into sIndex
      put empty into sIndexProblem
      put "loading" into sIndexState
      put false into sBusy
      put empty into sProgress
      put oxtComponentsVersion() into sVersion
      cpFillList
      cpGoId pId
      modeless me
   else
      go me
      cpSwitch pMode
      cpGoId pId
      cpRenderAll
   end if
end revComponentsShow

-- What the window lists: "runtimes" or "extensions"
function revComponentsMode
   return sMode
end revComponentsMode

-- The component in front (an entry; empty when there is none)
function revComponentsShown
   if sPage is an integer and sList[sPage] is an array then
      return sList[sPage]
   end if
   return empty
end revComponentsShown

-- The state of the release's list: "loading", "ready" or "problem"
function revComponentsState
   return sIndexState
end revComponentsState

-- The components listed, a line each: id, a tab and its state
function revComponentsListed
   local tOut, tIndex
   repeat with tIndex = 1 to sCount
      put sList[tIndex]["id"] & tab & cpStateOf(sList[tIndex]) & return after tOut
   end repeat
   delete the last char of tOut
   return tOut
end revComponentsListed

on preOpenStack
   local tSaved, tError
   put the defaultStack into tSaved
   set the defaultStack to the short name of me
   try
      cpUseKit
      get lkReadAppearance()
      cpBuild
      cpPlace
      cpRenderAll
      -- (a script-only stack is made invisible when it is loaded)
      show me
   catch tError
      cpRestore tSaved
      throw tError
   end try
   cpRestore tSaved
end preOpenStack

private command cpRestore pSaved
   if pSaved is not empty and there is a stack pSaved then
      set the defaultStack to pSaved
   end if
end cpRestore

on openStack
   lkStartTicking
   lkEnter "side"
   lkFollowAppearance
   if sIndexState is "loading" then
      send "cpLoadIndex" to me in 60 milliseconds
   end if
end openStack

on closeStack
   lkStopTicking
end closeStack

-- The desktop switched between light and dark (revLearnKit): built again
-- in the other colours, showing what it showed
on lkAppearanceChanged
   if there is no field "page" of me then
      exit lkAppearanceChanged
   end if
   lock screen
   lkClear
   cpBuild
   cpRenderAll
   lkEnter "side"
   unlock screen
end lkAppearanceChanged

-- Escape closes it
on rawKeyDown pKey
   if pKey is 65307 then
      close me
   else
      pass rawKeyDown
   end if
end rawKeyDown

on arrowKey pKey
   switch pKey
      case "up"
      case "left"
         cpStep -1
         break
      case "down"
      case "right"
         cpStep 1
         break
      default
         pass arrowKey
   end switch
end arrowKey

-- The kit is this stack's behavior (see revLearnKit)
private command cpUseKit
   local tKit
   if the behavior of me is not empty then
      exit cpUseKit
   end if
   if there is no stack "revLearnKit" then
      put cpToolset() & "/palettes/learn/revlearnkit.livecodescript" into tKit
      if there is no file tKit then
         throw "no revLearnKit"
      end if
      -- (naming the file loads the stack)
      get the short name of stack tKit
   end if
   set the behavior of me to the long id of stack "revLearnKit"
end cpUseKit

-- The IDE's Toolset folder, from this stack's file
private function cpToolset
   set the itemDelimiter to slash
   return item 1 to -4 of the filename of me
end cpToolset

-- In the middle of the screen, a little above it
private command cpPlace
   local tScreen
   put the screenRect into tScreen
   set the rect of me to 0, 0, kWidth, kHeight
   set the loc of me to (item 1 of tScreen + item 3 of tScreen) div 2, \
         max(item 2 of tScreen + kHeight div 2 + 30, (item 2 of tScreen + item 4 of tScreen) div 2 - 20)
end cpPlace

################################################################################
#
# The list
#

-- The components of sMode, from what this install knows: the runtimes'
-- table, and the catalog of the extensions a Core left out (or, in a full
-- install, which has no catalog, the release's list's). The release's
-- list adds the size and the file of each.
private command cpFillList
   local tLine, tEntry, tCatalog, tMember, tIndex, tKeep
   put sList[sPage]["id"] into tKeep
   put empty into sList
   put 0 into sCount
   if sMode is "runtimes" then
      set the itemDelimiter to tab
      repeat for each line tLine in oxtComponentsRuntimes()
         put empty into tEntry
         put "runtime" into tEntry["kind"]
         put item 1 of tLine into tEntry["id"]
         put item 2 of tLine into tEntry["title"]
         put item 3 of tLine into tEntry["contents"]
         cpAdd tEntry
      end repeat
   else
      put oxtComponentsCatalog() into tCatalog
      if tCatalog["count"] is an integer and tCatalog["count"] > 0 then
         repeat with tMember = 1 to tCatalog["count"]
            put empty into tEntry
            put "extension" into tEntry["kind"]
            put tCatalog[tMember]["id"] into tEntry["id"]
            put tCatalog[tMember]["name"] into tEntry["title"]
            put tCatalog[tMember]["extensions"] into tEntry["contents"]
            put tCatalog[tMember]["handlers"] into tEntry["handlers"]
            cpAdd tEntry
         end repeat
      else if sIndexState is "ready" then
         repeat with tIndex = 1 to sIndex["count"]
            if sIndex[tIndex]["kind"] is "extension" then
               cpAdd sIndex[tIndex]
            end if
         end repeat
      end if
   end if
   put empty into sPage
   if sCount > 0 then
      put 1 into sPage
   end if
   cpGoId tKeep
end cpFillList

-- Lists pEntry, with what the release's list says of it when it is read
private command cpAdd pEntry
   local tListed, tKey
   if sIndexState is "ready" then
      put oxtComponentsEntry(sIndex, pEntry["id"]) into tListed
      if tListed is an array and tListed["kind"] is pEntry["kind"] then
         repeat for each key tKey in tListed
            put tListed[tKey] into pEntry[tKey]
         end repeat
         put true into pEntry["listed"]
      end if
   end if
   add 1 to sCount
   put pEntry into sList[sCount]
end cpAdd

-- To the component pId, when it is listed
private command cpGoId pId
   local tIndex
   if pId is empty then
      exit cpGoId
   end if
   repeat with tIndex = 1 to sCount
      if sList[tIndex]["id"] is pId then
         put tIndex into sPage
         exit cpGoId
      end if
   end repeat
end cpGoId

-- "added", "program", "part" (an extension component some of whose
-- extensions are installed) or "missing"
private function cpStateOf pEntry
   if pEntry["kind"] is "runtime" then
      return oxtComponentsRuntimeState(pEntry["id"])
   end if
   return oxtComponentsExtensionState(pEntry)
end cpStateOf

-- The release's list of components, asked for; then the list again
on cpLoadIndex
   local tOut
   if sBusy is true or the mode of me is 0 then
      exit cpLoadIndex
   end if
   put true into sBusy
   put "loading" into sIndexState
   put "Asking this version's release for its list of components" into sProgress
   cpRenderAll
   put oxtComponentsLoadIndex(sVersion) into tOut
   put false into sBusy
   put empty into sProgress
   if the mode of me is 0 then
      exit cpLoadIndex
   end if
   if tOut["problem"] is not empty then
      put "problem" into sIndexState
      put tOut["problem"] into sIndexProblem
      put empty into sIndex
   else
      put "ready" into sIndexState
      put empty into sIndexProblem
      put tOut into sIndex
   end if
   cpFillList
   cpRenderAll
end cpLoadIndex

-- Lists the runtimes (pMode "runtimes") or the extensions ("extensions")
private command cpSwitch pMode
   if pMode is not "extensions" then
      put "runtimes" into pMode
   end if
   if pMode is sMode or sBusy is true then
      exit cpSwitch
   end if
   put pMode into sMode
   put empty into sPage
   cpFillList
   if there is a field "idx" of me then
      set the vScroll of field "idx" of me to 0
   end if
   cpRenderAll
end cpSwitch

################################################################################
#
# Building the window
#

private command cpBuild
   local tSaved, tObj
   if there is a field "page" of me then
      exit cpBuild
   end if
   put the defaultStack into tSaved
   set the defaultStack to the short name of me
   lock screen
   lock messages
   set the label of me to "Components"
   set the resizable of me to false
   set the destroyStack of me to true
   set the rect of me to 0, 0, kWidth, kHeight
   set the backgroundColor of me to lkColor("bg")
   cpBuildSide
   cpBuildHeader

   -- The page
   put lkBox("pageBg", lkR(kSide + kPad - 8, kHeaderHeight + 4, kWidth - kPad + 8, kHeight - kFootHeight), \
         lkColor("panel"), 16, empty) into tObj
   lkBorder tObj, lkColor("line")
   put lkLabel("page", lkR(kSide + kPad + 8, kHeaderHeight + 18, kWidth - kPad - 18, kHeight - kFootHeight - 12), \
         empty, 14, lkColor("soft"), empty) into tObj
   set the textHeight of tObj to 21
   set the vScrollbar of tObj to true
   set the rightMargin of tObj to 14
   lkPageEnd tObj
   if lkDark() then
      lkScroller "pageThumb", tObj, "148,163,184", 45, empty
   else
      lkScroller "pageThumb", tObj, "100,116,139", 45, empty
   end if
   lkScroller "idxThumb", the long id of field "idx", "255,255,255", 70, empty

   -- The foot: what to do with the component in front
   get lkButton("install", kSide + kPad - 8, kHeight - kFootHeight + 16, 34, "Install", "package", "primary", \
         lkColor("violet"), empty, "install", 0)
   get lkButton("remove", kSide + kPad - 8, kHeight - kFootHeight + 16, 34, "Remove", "x", "ghost", \
         lkColor("violet"), empty, "remove", 0)
   get lkButton("again", kSide + kPad - 8, kHeight - kFootHeight + 16, 34, "Try Again", "rotate-cw", "ghost", \
         lkColor("violet"), empty, "again", 0)
   put lkLabel("progress", lkR(kSide + kPad - 8, kHeight - kFootHeight + 24, kWidth - kPad + 8, kHeight - kFootHeight + 44), \
         empty, 13, lkColor("muted"), empty) into tObj
   set the dontWrap of tObj to true
   unlock messages
   unlock screen
   cpRestore tSaved
end cpBuild

private command cpBuildSide
   local tObj
   put lkBox("sideBg", lkR(0, 0, kSide, kHeight), lkColor("side"), 0, empty) into tObj
   lkGradient tObj, "15,23,42|20,24,54|36,27,82", "0,0", "0," & kHeight
   -- The mark
   put lkBox("sideMark", "20,22,56,58", lkColor("violet"), 22, empty) into tObj
   lkGradient tObj, "139,92,246|20,184,166", "20,22", "56,58"
   lkGlow tObj, "139,92,246", 16, 110
   get lkIcon("sideMarkIcon", "package", "255,255,255", "28,30,48,50", empty)
   get lkLabel("sideTitle", lkR(66, 21, kSide - 8, 45), "Components", 18, "255,255,255", empty)
   put lkLabel("sideSub", lkR(66, 45, kSide - 8, 61), "What this install can add", 11, lkColor("muted"), empty) into tObj
   set the dontWrap of tObj to true
   repeat while the formattedWidth of tObj > the width of tObj and the textSize of tObj > 9
      set the textSize of tObj to the textSize of tObj - 1
   end repeat

   -- Runtimes or extensions
   get lkButton("modeRuntimes", 14, 80, 30, "Runtimes", "hard-drive", "dark", lkColor("violet"), empty, "mode-runtimes", \
         (kSide - 36) div 2)
   get lkButton("modeExtensions", kSide - 14 - (kSide - 36) div 2, 80, 30, "Extensions", "puzzle", "dark", \
         lkColor("violet"), empty, "mode-extensions", (kSide - 36) div 2)

   -- The index: a component a line
   put lkLabel("idx", lkR(8, 122, kSide - 8, kHeight - 54), empty, 14, lkColor("sideInk"), empty) into tObj
   set the autoHilite of tObj to true
   lkSelectedInk tObj, "255,255,255"
   set the dontWrap of tObj to true
   lkListLines tObj, kIndexLine, 12
   set the threeDHilite of tObj to false
   set the hiliteColor of tObj to lkMix(lkColor("side2"), lkColor("violet"), 0.45)

   get lkLabel("navCount", lkR(0, kHeight - 42, kSide, kHeight - 26), empty, 12, lkColor("muted"), empty, "center")
end cpBuildSide

private command cpBuildHeader
   local tObj
   put lkLabel("hdrTitle", lkR(kSide + kPad, 16, kWidth - 230, 50), empty, 26, lkColor("ink"), empty) into tObj
   set the dontWrap of tObj to true
   put lkLabel("hdrTag", lkR(kSide + kPad, 52, kWidth - 230, 70), empty, 13, lkColor("soft"), empty) into tObj
   set the dontWrap of tObj to true
   put lkBox("hdrLine", lkR(kSide + kPad, 78, kSide + kPad + 56, 81), lkAccentInk(lkColor("violet")), 3, empty) into tObj
   get lkButton("file", 0, 24, 32, "Install from File...", "folder-open", "ghost", lkColor("violet"), \
         empty, "file", 0)
   set the right of group "file" to kWidth - kPad + 8
   lkRestAt "file"
end cpBuildHeader

-- The switch shows which list is in front
private command cpSyncSwitch
   local tName, tOn
   repeat for each item tName in "modeRuntimes,modeExtensions"
      put (tName is "modeExtensions") is (sMode is "extensions") into tOn
      if tOn then
         lkSetLook tName, "bg0", lkMix(lkColor("side2"), lkColor("violet"), 0.45)
         lkSetLook tName, "bg1", lkMix(lkColor("side2"), lkColor("violet"), 0.55)
         lkSetLook tName, "ink0", "255,255,255"
      else
         lkSetLook tName, "bg0", lkColor("side2")
         lkSetLook tName, "bg1", lkColor("sideLine")
         lkSetLook tName, "ink0", lkColor("sideInk")
      end if
      lkApply tName
   end repeat
end cpSyncSwitch

################################################################################
#
# The sidebar
#

-- The index: every component of the list, with a word for one this
-- install has
private command cpFillIndex
   local tHtml, tIndex, tState, tHave, tMuted
   put 0 into tHave
   put lkHex(lkColor("sideMuted")) into tMuted
   repeat with tIndex = 1 to sCount
      put cpStateOf(sList[tIndex]) into tState
      put "<p>" & lkEscape(sList[tIndex]["title"]) into tHtml[tIndex]
      if tState is "added" or tState is "program" then
         add 1 to tHave
         put "  <font color=" & quote & tMuted & quote & ">" & cpStateWord(tState) & "</font>" after tHtml[tIndex]
      end if
      put "</p>" after tHtml[tIndex]
   end repeat
   lock screen
   set the htmlText of field "idx" of me to cpJoin(tHtml, sCount)
   lkListCentre the long id of field "idx" of me
   if sCount is 0 then
      put empty into field "navCount" of me
   else if sMode is "runtimes" then
      put tHave && "of" && sCount && "runtimes here" into field "navCount" of me
   else
      put tHave && "of" && sCount && "extensions here" into field "navCount" of me
   end if
   unlock screen
   cpSyncIndex
end cpFillIndex

private function cpJoin pParts, pCount
   local tOut, tIndex
   repeat with tIndex = 1 to pCount
      put pParts[tIndex] after tOut
   end repeat
   return tOut
end cpJoin

-- The index marks the component in front, and scrolls to it
private command cpSyncIndex
   local tTop
   if sPage is not an integer then
      set the hilitedLine of field "idx" of me to empty
   else
      set the hilitedLine of field "idx" of me to sPage
      put (sPage - 1) * kIndexLine into tTop
      if tTop < the vScroll of field "idx" of me or tTop + kIndexLine > the vScroll of field "idx" of me + the height of field "idx" of me - 8 then
         set the vScroll of field "idx" of me to max(0, tTop - (the height of field "idx" of me div 2) + kIndexLine)
      end if
   end if
   lkScrollSync "idxThumb"
end cpSyncIndex

on mouseUp pButton
   local tLine
   if word 1 of the name of the target is "field" and the short name of the target is "idx" then
      if pButton is 1 then
         put the hilitedLine of field "idx" of me into tLine
         if tLine is an integer and tLine <= sCount then
            cpGo tLine
         else
            cpSyncIndex
         end if
      end if
      exit mouseUp
   end if
   pass mouseUp
end mouseUp

################################################################################
#
# What a click does
#

on lkAction pAction
   switch pAction
      case "mode-runtimes"
         cpSwitch "runtimes"
         break
      case "mode-extensions"
         cpSwitch "extensions"
         break
      case "install"
         cpInstall
         break
      case "remove"
         cpRemove
         break
      case "again"
         if sBusy is not true then
            put "loading" into sIndexState
            cpLoadIndex
         end if
         break
      case "file"
         cpFromFile
         break
   end switch
end lkAction

-- Goes to a component of the list, by its number
private command cpGo pPage
   local tSaved
   if pPage is empty or pPage is sPage then
      cpSyncIndex
      exit cpGo
   end if
   put pPage into sPage
   put the defaultStack into tSaved
   set the defaultStack to the short name of me
   lock screen for visual effect in rect lkR(kSide, 0, the width of me, the height of me)
   cpRender
   cpSyncIndex
   unlock screen with visual effect "dissolve" very fast
   cpRestore tSaved
end cpGo

private command cpStep pBy
   local tNext
   if sPage is an integer then
      put sPage + pBy into tNext
   else
      put 1 into tNext
   end if
   if tNext >= 1 and tNext <= sCount then
      cpGo tNext
   end if
end cpStep

-- Install: downloads the component in front (and, for an extension, the
-- members it needs that are not here yet, first), checks and installs it
private command cpInstall
   local tEntry, tChain, tId, tNeed, tResult, tTitle
   if sBusy is true or sPage is not an integer or sIndexState is not "ready" then
      exit cpInstall
   end if
   put sList[sPage] into tEntry
   if tEntry["listed"] is not true then
      exit cpInstall
   end if
   if tEntry["kind"] is "extension" then
      set the itemDelimiter to comma
      repeat for each item tId in tEntry["requires"]
         put oxtComponentsEntry(sIndex, tId) into tNeed
         if tNeed is an array and oxtComponentsExtensionState(tNeed) is among the items of "missing,part" then
            put tId & comma after tChain
         end if
      end repeat
   end if
   put tEntry["id"] after tChain
   put true into sBusy
   repeat for each item tId in tChain
      put oxtComponentsEntry(sIndex, tId) into tNeed
      put tNeed["title"] into tTitle
      put "Downloading" && tTitle into sDoing
      put sDoing && "(" & cpSize(tNeed["size"]) & ")" into sProgress
      cpRenderAll
      oxtComponentsDownloadAndInstall tNeed, sVersion, the long id of me
      put the result into tResult
      if tResult is not empty then
         exit repeat
      end if
   end repeat
   put false into sBusy
   put empty into sProgress
   put empty into sDoing
   if the mode of me is not 0 then
      cpRenderAll
   end if
   if tResult begins with "error:" then
      cpTell tTitle && "was not installed", word 2 to -1 of tResult, "amber"
   end if
end cpInstall

-- While a component downloads (oxtComponentsFetch): pBytes of pTotal
on oxtComponentsProgress pBytes, pTotal
   if sBusy is not true or sDoing is empty or the mode of me is 0 then
      exit oxtComponentsProgress
   end if
   if pTotal is a number and pTotal > 0 then
      put sDoing && "(" & cpSize(pBytes) && "of" && cpSize(pTotal) & ")" into sProgress
   else
      put sDoing && "(" & cpSize(pBytes) & ")" into sProgress
   end if
   put sProgress into field "progress" of me
end oxtComponentsProgress

-- Remove: takes away the component in front, which was added here
private command cpRemove
   local tEntry, tSpec, tChoice, tText
   if sBusy is true or sPage is not an integer then
      exit cpRemove
   end if
   put sList[sPage] into tEntry
   if cpStateOf(tEntry) is not "added" then
      exit cpRemove
   end if
   if tEntry["kind"] is "runtime" then
      put "Standalones for" && tEntry["title"] && "cannot be built until it is installed again." into tText
   else
      put "Stacks that call its handlers stop with an error until it is installed again." into tText
   end if
   put "Components" into tSpec["title"]
   put "Remove" && tEntry["title"] & "?" into tSpec["heading"]
   put cpKindWords(tEntry) into tSpec["subheading"]
   put "x" into tSpec["icon"]
   put "amber" into tSpec["tone"]
   put tText into tSpec["text"]
   put "Cancel" & return & "Remove" into tSpec["buttons"]
   put "Cancel" into tSpec["cancel"]
   if not revIDEKitDialog(tSpec, tChoice) then
      answer warning "Remove" && tEntry["title"] & "?" && tText with "Cancel" or "Remove"
      put it into tChoice
   end if
   if tChoice is not "Remove" then
      exit cpRemove
   end if
   put true into sBusy
   oxtComponentsRemove tEntry
   put the result into tText
   put false into sBusy
   if the mode of me is not 0 then
      cpRenderAll
   end if
   if tText begins with "error:" then
      cpTell tEntry["title"] && "was not removed", word 2 to -1 of tText, "amber"
   end if
end cpRemove

-- Install from File...: a component downloaded before
private command cpFromFile
   if sBusy is true then
      exit cpFromFile
   end if
   answer file "Choose a component of OXT-Beyond Experimental" with type ("Component|zip|")
   if it is empty then
      exit cpFromFile
   end if
   revComponentsInstallFromFile it, false
end cpFromFile

-- Installs the component in the file pFile. It is checked against the
-- release's list when the list is at hand and has it; when not, the
-- window asks first, unless pAsked is true (the caller asked). Returns
-- in the result empty, or "error: " and a sentence (which it has told).
command revComponentsInstallFromFile pFile, pAsked
   local tInfo, tEntry, tProblem, tSpec, tChoice, tResult, tName
   set the itemDelimiter to slash
   put the last item of pFile into tName
   set the itemDelimiter to comma
   put oxtComponentsPackInfo(pFile) into tInfo
   if tInfo["problem"] is not empty then
      cpTell tName && "was not installed", tInfo["problem"], "amber"
      return "error:" && tInfo["problem"]
   end if
   if sIndexState is "ready" then
      put oxtComponentsEntry(sIndex, tInfo["id"]) into tEntry
   end if
   if tEntry is an array and tEntry["kind"] is tInfo["kind"] then
      put oxtComponentsCheck(url ("binfile:" & pFile), tEntry) into tProblem
      if tProblem is not empty then
         put "It is not the" && tEntry["title"] && "that this version's release lists:" && tProblem && "Nothing was installed." into tProblem
         cpTell tName && "was not installed", tProblem, "amber"
         return "error:" && tProblem
      end if
   else
      put empty into tEntry
      if pAsked is not true then
         put "Components" into tSpec["title"]
         put "Install a file that cannot be checked?" into tSpec["heading"]
         put tName into tSpec["subheading"]
         put "triangle-alert" into tSpec["icon"]
         put "amber" into tSpec["tone"]
         put "This version's list of components is not at hand, or does not list this file's component, so it cannot be checked for its size and SHA-256." & return & return & \
               "Install it only if it came from this version's release." into tSpec["text"]
         put "Cancel" & return & "Install" into tSpec["buttons"]
         put "Cancel" into tSpec["cancel"]
         if not revIDEKitDialog(tSpec, tChoice) then
            answer warning tSpec["text"] with "Cancel" or "Install"
            put it into tChoice
         end if
         if tChoice is not "Install" then
            return empty
         end if
      end if
   end if
   put true into sBusy
   put "Installing" && tName into sProgress
   if the mode of me is not 0 then
      cpRenderAll
   end if
   oxtComponentsInstallFile pFile, tEntry, sVersion
   put the result into tResult
   put false into sBusy
   put empty into sProgress
   if the mode of me is not 0 then
      if tInfo["kind"] is "extension" then
         cpSwitch "extensions"
      else
         cpSwitch "runtimes"
      end if
      cpGoId tInfo["id"]
      cpRenderAll
   end if
   if tResult begins with "error:" then
      cpTell tName && "was not installed", word 2 to -1 of tResult, "amber"
   end if
   return tResult
end revComponentsInstallFromFile

-- Says something in the IDE's kit dialog (answer where it cannot open)
private command cpTell pHeading, pText, pTone
   local tSpec, tChoice
   put "Components" into tSpec["title"]
   put pHeading into tSpec["heading"]
   put "info" into tSpec["icon"]
   put pTone into tSpec["tone"]
   put pText into tSpec["text"]
   put "OK" into tSpec["buttons"]
   put "OK" into tSpec["cancel"]
   if not revIDEKitDialog(tSpec, tChoice) then
      answer information pHeading & "." && pText with "OK"
   end if
end cpTell

################################################################################
#
# The page
#

private command cpRenderAll
   local tSaved
   if there is no field "page" of me then
      exit cpRenderAll
   end if
   put the defaultStack into tSaved
   set the defaultStack to the short name of me
   lock screen
   cpSyncSwitch
   cpFillIndex
   cpRender
   unlock screen
   cpRestore tSaved
end cpRenderAll

private command cpRender
   local tSaved, tEntry, tState, tShown, tCanInstall
   put the defaultStack into tSaved
   set the defaultStack to the short name of me
   lock screen
   put sPage is an integer and sList[sPage] is an array into tShown
   if tShown then
      put sList[sPage] into tEntry
      put cpStateOf(tEntry) into tState
      put tEntry["title"] into field "hdrTitle"
      put cpTagLine(tEntry, tState) into field "hdrTag"
      set the htmlText of field "page" to cpEntryHtml(tEntry, tState)
   else
      put "Components" into field "hdrTitle"
      if sMode is "extensions" then
         put "The xTalk Suite's extensions" into field "hdrTag"
      else
         put "The standalone runtimes" into field "hdrTag"
      end if
      set the htmlText of field "page" to cpNothingHtml()
   end if
   set the vScroll of field "page" to 0
   lkScrollSync "pageThumb"
   lkEllipsize the long id of field "hdrTitle"
   lkEllipsize the long id of field "hdrTag"
   -- The buttons that fit what is shown
   put tShown and sBusy is not true and sIndexState is "ready" and tEntry["listed"] is true \
         and (tState is "missing" or tState is "part") into tCanInstall
   set the visible of group "install" to tCanInstall
   set the visible of group "remove" to tShown and sBusy is not true and tState is "added"
   set the visible of group "again" to sBusy is not true and sIndexState is "problem" and not tCanInstall \
         and (not tShown or tState is "missing" or tState is "part")
   put sProgress into field "progress"
   set the visible of field "progress" to sProgress is not empty
   set the enabled of group "file" to sBusy is not true
   unlock screen
   cpRestore tSaved
end cpRender

-- "Standalone runtime, 41.2 MB, Not added yet", with a raised dot between
private function cpTagLine pEntry, pState
   local tDot, tOut
   put "  " & numToCodepoint(0x00B7) & "  " into tDot
   put cpKindWords(pEntry) into tOut
   if pEntry["size"] is an integer then
      put tDot & cpSize(pEntry["size"]) after tOut
   end if
   put tDot & cpStateWords(pState) after tOut
   return tOut
end cpTagLine

private function cpKindWords pEntry
   if pEntry["kind"] is "runtime" then
      return "Standalone runtime"
   end if
   return "xTalk Suite extension"
end cpKindWords

-- The word the index puts after a component this install has
private function cpStateWord pState
   if pState is "program" then
      return "built in"
   end if
   return "added"
end cpStateWord

private function cpStateWords pState
   switch pState
      case "added"
         return "Added"
      case "program"
         return "Part of this install"
      case "part"
         return "Partly added"
   end switch
   return "Not added yet"
end cpStateWords

-- The page of a component: whether this install has it, what it is, and
-- where it comes from
private function cpEntryHtml pEntry, pState
   local tHtml, tInk, tSoft, tText, tCount, tHandlers, tItem, tNeed, tTitles
   put lkHex(lkColor("ink")) into tInk
   put lkHex(lkColor("muted")) into tSoft
   -- Whether it is here
   if pEntry["kind"] is "runtime" then
      switch pState
         case "added"
            put "Added. Standalones for" && pEntry["title"] && "can be built. It serves this version of OXT-Beyond Experimental, as a runtime must match the IDE's engine." into tText
            break
         case "program"
            put "Part of this install. Standalones for" && pEntry["title"] && "can be built." into tText
            break
         default
            put "Not added yet. Standalones for" && pEntry["title"] && "are built on this runtime: once it is added, the Standalone Application Settings offer" && pEntry["title"] & "." into tText
      end switch
   else
      switch pState
         case "added"
            put "Added. It is installed in your extensions, as the Extension Manager installs one, and stacks can call it." into tText
            break
         case "program"
            put "Part of this install, and stacks can call it." into tText
            break
         case "part"
            put "Partly added: some of its extensions are installed. Install adds the rest." into tText
            break
         default
            put "Not added yet. A stack that calls its handlers stops with an error until it is." into tText
      end switch
   end if
   put "<p><font size=" & quote & "16" & quote & " color=" & quote & tInk & quote & ">" & lkEscape(tText) & "</font></p>" into tHtml

   -- What it is
   put "<p></p>" after tHtml
   put "<p><font color=" & quote & tInk & quote & "><b>What it is</b></font></p>" after tHtml
   if pEntry["kind"] is "runtime" then
      put "<p>The engine that OXT-Beyond Experimental builds standalones for" && lkEscape(pEntry["title"]) && "on: the folder Runtime/" & \
            lkEscape(pEntry["contents"]) & ".</p>" after tHtml
      if pState is "added" then
         -- A field breaks a line only at a space, and a folder path has
         -- none, so a long one ran off the page; it is cut after a "/"
         -- into lines short enough to show whole
         put "<p>It is in the folder:</p>" after tHtml
         put cpPathHtml(oxtComponentsUserRoot() & "/" & pEntry["contents"], tSoft) after tHtml
      end if
   else
      set the itemDelimiter to comma
      put "<p>From the xTalk Suite: " & lkEscape(cpWordList(pEntry["contents"])) & ".</p>" after tHtml
      if pEntry["handlers"] is not empty then
         put 0 into tCount
         repeat for each item tItem in pEntry["handlers"]
            add 1 to tCount
            if tCount > 8 then
               exit repeat
            end if
            put tItem & comma after tHandlers
         end repeat
         delete the last char of tHandlers
         put "<p>A script calls it with " & lkEscape(cpWordList(tHandlers)) & " and more.</p>" after tHtml
      end if
      if pEntry["requires"] is not empty then
         repeat for each item tItem in pEntry["requires"]
            put oxtComponentsEntry(sIndex, tItem) into tNeed
            if tNeed is an array then
               put tNeed["title"] & comma after tTitles
            else
               put tItem & comma after tTitles
            end if
         end repeat
         delete the last char of tTitles
         put "<p>It needs " & lkEscape(cpWordList(tTitles)) & ", which Install adds first.</p>" after tHtml
      end if
   end if

   -- Where it comes from
   put "<p></p>" after tHtml
   put "<p><font color=" & quote & tInk & quote & "><b>Where it comes from</b></font></p>" after tHtml
   if pState is "program" then
      put "<p>It came with this install. There is nothing to add.</p>" after tHtml
   else if sIndexState is "ready" and pEntry["listed"] is true then
      put "<p>Install downloads it from this version's release (" & cpSize(pEntry["size"]) & \
            "), checks it against the size and SHA-256 the release lists, and only then installs it.</p>" after tHtml
   else if sIndexState is "ready" then
      put "<p>This version's release does not list it.</p>" after tHtml
   else if sIndexState is "problem" then
      put "<p>This version's release, where Install gets it, did not answer: " & lkEscape(sIndexProblem) & "</p>" after tHtml
   else
      put "<p>Asking this version's release for its list of components.</p>" after tHtml
   end if
   put "<p><font color=" & quote & tSoft & quote & ">Install from File... installs one downloaded before from the release.</font></p>" after tHtml
   return tHtml
end cpEntryHtml

-- The page when nothing is listed
private function cpNothingHtml
   if sMode is "extensions" then
      if sIndexState is "loading" then
         return "<p>Asking this version's release for its list of components.</p>"
      end if
      return "<p>The xTalk Suite's extensions are part of this install. There is nothing to add.</p>"
   end if
   return "<p>There are no runtimes to list.</p>"
end cpNothingHtml

-- A folder path as paragraphs of at most 60 characters each, cut after a
-- "/" (a part longer than that is a line of its own), in pColor
private function cpPathHtml pPath, pColor
   local tHtml, tLine, tPart, tParts, tCount, tIndex
   put pPath into tParts
   split tParts by "/"
   put the number of elements of tParts into tCount
   repeat with tIndex = 1 to tCount
      put tParts[tIndex] into tPart
      if tIndex < tCount then
         put "/" after tPart
      end if
      if tLine is not empty and the number of chars of (tLine & tPart) > 60 then
         put "<p><font color=" & quote & pColor & quote & ">" & lkEscape(tLine) & "</font></p>" after tHtml
         put empty into tLine
      end if
      put tPart after tLine
   end repeat
   if tLine is not empty then
      put "<p><font color=" & quote & pColor & quote & ">" & lkEscape(tLine) & "</font></p>" after tHtml
   end if
   return tHtml
end cpPathHtml

-- "a, b and c"
private function cpWordList pItems
   local tCount
   set the itemDelimiter to comma
   put the number of items of pItems into tCount
   if tCount <= 1 then
      return pItems
   end if
   replace comma with ", " in pItems
   return item 1 to -2 of pItems & " and" & item -1 of pItems
end cpWordList

-- "41.2 MB"
private function cpSize pBytes
   if pBytes is not a number then
      return empty
   end if
   if pBytes < 1024 then
      return pBytes && "bytes"
   end if
   if pBytes < 1048576 then
      return round(pBytes / 1024) && "KB"
   end if
   return format("%.1f", pBytes / 1048576) && "MB"
end cpSize
