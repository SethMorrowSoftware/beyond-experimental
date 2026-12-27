script "org.openxtalk.plugin.mcpbridge"
-- OXT-Beyond: the xTalk MCP Bridge, which lets Claude, in the Claude
-- desktop app or Claude Code, signed in with the user's own Claude plan
-- (Free, Pro, Max, Team or Enterprise), read and build the stacks open in
-- this IDE: their cards, controls and scripts, new stacks, code run in a
-- sandbox, all with the xTalk Assistant's tools.
--
-- Why a bridge. The xTalk Assistant talks to a model with an API key the
-- user pastes; a Claude plan cannot be used that way, because Anthropic lets
-- no program but its own sign in to a Claude account (its terms for Claude
-- Code and the Agent SDK). So the bridge turns it around: the user adds
-- OXT-Beyond to Claude's own app as an MCP server (mcp/server.js in this
-- folder, which that app starts and signs nothing in), and the server asks
-- this IDE, over a socket only this computer reaches, to do what Claude
-- asks for. The plan pays for the model; this IDE holds no key, account or
-- password, and sends nothing to the internet. It is an addition beside the
-- assistant, which stays as it is: either, both or neither can be on.
--
-- Off by default. The IDE loads this stack as it loads every extension,
-- and while the bridge is off that is all that happens: nothing listens,
-- nothing is loaded. The only thing it adds is the "xTalk MCP Bridge" item
-- of Development > Plugins (revmenubar.livecodescript), which asks the user
-- before turning it on. Once on, it stays on from one session to the next
-- (it starts a moment after the IDE does) until the user turns it off from
-- the same item. Set the environment variable OXTBEYOND_MCP_BRIDGE to "off"
-- to keep it off for good.
--
-- Asking. While on, the user is asked before every run of Claude's code
-- and every save. The same menu's "Stop Asking..." lets those go ahead
-- without a question, after a window that says what that gives away
-- (mcbStopAsking); it is off by default, kept as a preference while the
-- bridge stays on (so a restart keeps it), put off with the bridge, and
-- "Ask Me Again" puts it off at once. Each run and save it lets through is
-- noted in a log beside the bridge's file (mcbUnaskedLogPath). Set the
-- environment variable OXTBEYOND_MCP_BRIDGE_ASK to "always" to keep the
-- questions for good on a computer. The web IDE always asks.
--
-- Read Only, and a switch per tool. Two more choices in the same menu
-- while the bridge is on. "Read Only": Claude's tools that read go on
-- working, and each that can change a stack, a file or the IDE's state is
-- refused (the bridge's kReadingTools says which, and why). "Tools...": a
-- window with a tick per tool; a tool without its tick is refused. Both
-- are kept as preferences, stay as they are when the bridge is turned off
-- and on, and are given to the bridge before it takes its first request
-- (mcbApplySwitches). Neither is on at first, and no tool changes either:
-- the bridge refuses where a call is dispatched (its mcbCallTool), so the
-- MCP server lists every tool as before.
--
-- In the web IDE (the IDE in a browser tab, tools/web-ide) the same item
-- connects instead (mcbWebMenuPick). A page cannot listen for a
-- connection, so the MCP server, started by Claude's app on the user's
-- computer with --web, listens on 127.0.0.1, and the page connects out to
-- it: mcp/web-link.js, put into the page when the user chooses Connect,
-- keeps that connection and queues what the server asks, and a timer here
-- (mcbWebPoll) hands each request to the tools (mcbLinkHandle) and the
-- answer back. The setup window gives a desktop extension and a Claude Code
-- command for that server, named oxt-beyond-web so that it sits beside a
-- desktop OXT-Beyond's. Both carry a key this page made (mcbWebKey, kept
-- with the preferences) and the port (mcbWebPort): the server proves to
-- the page that it holds the key before the page takes a request from it,
-- and the page proves the same back (mcp/web-link.js, server.js), so a
-- program that took the port first gets nothing. Once connected, the page connects again at the
-- next visit until the user disconnects. Every branch for the web asks
-- mcbOnWeb() first, so the desktop IDE does what it did before.
--
-- Files: this stack (the plugin's lifecycle, its dialogs, and the
-- functions the bridge asks: mcbConfirm, mcbEditorStack and
-- mcbEditorContext), mcpbridge-errors.livecodescript (notes the errors the
-- IDE shows the user and what scripts put into the Message Box, for
-- ide_context),
-- mcpbridge-tools.livecodescript (the socket and the tools, tested by
-- tests/lcs/mcpbridge), mcp/server.js (the MCP server, tested by
-- tools/ci/tests/test_mcp_bridge_server.py), mcp/manifest.json (what
-- makes it a Claude desktop extension, a .mcpb file the setup dialog
-- saves) and mcp/web-link.js (the web IDE page's end of the link). The tools come from the xTalk Assistant's folder
-- (org.openxtalk.plugin.xtalkassistant), its core and build library and
-- its guide.
--
-- Public handlers (all reached with dispatch):
--    mcpBridgeMenuPick           Development > Plugins > xTalk MCP Bridge
--    mcbWebMenuPick              the same in the web IDE
--    mcbIsEnabled()
--    mcbConfirm(pTitle, pDetail, pYes, pParts), mcbTooLate, mcbEditorStack(),
--    mcbEditorContext(), mcbShowsLongCode(), mcbStopDebugger(),
--    mcbUnaskedChanged pOn, mcbRestartCommand(), mcbQuitForRestart
--                                (the bridge's)
--    mcbChooseReadOnly pOn, mcbChooseToolsOff pNames, mcbApplySwitches,
--    mcbBuildToolsWindow(pTools, pOff, pChanging, pReadOnly),
--    mcbToolsWindowOff(), mcbToolsWindowDone pKeep
--                                (the menu's Read Only and Tools)
--    mcbClaudeConfigFiles(pPlatform, pFolders), mcbNodeByPath(pPlatform,
--    pFolders), mcbWriteClaudeConfig(pFile, pName, pServerPath,
--    pBridgeFile, pNode)         (Add to Claude Desktop, apart from its
--                                windows so that they can be tested)
--    mcbZipExtension(pArchive, pManifest, pServer, pIcon)
--                                (the desktop extension's file)
--    mcbWebOfferedVersion(), mcbWebOlderServerText(pRunning, pOffered)
--                                (the web IDE's menu, when the server
--                                Claude's app runs for the page is older
--                                than the one the page gives)

constant kTitle = "xTalk MCP Bridge"
constant kTools = "org.openxtalk.plugin.mcpbridge-tools"
constant kAssistantFolderName = "org.openxtalk.plugin.xtalkassistant"
-- Where a package of the bridge keeps its copy of the assistant's files
-- (mcbAssistantFolder)
constant kBundledAssistantFolder = "xtalkassistant"
-- Preferences (custom properties of the revPreferences stack)
constant kPrefEnabled = "cMcpBridge,enabled"
-- That runs and saves go ahead without asking (mcbStopAsking)
constant kPrefUnasked = "cMcpBridge,unasked"
-- That the tools that change things are refused (mcbChooseReadOnly), and
-- the tools the user turned off, a comma list (mcbChooseToolsOff): both
-- stay as they are when the bridge is turned off
constant kPrefReadOnly = "cMcpBridge,readOnly"
constant kPrefToolsOff = "cMcpBridge,toolsOff"
-- The window with a tick per tool (mcbToolsDialog)
constant kToolsWindow = "revMcpBridgeTools"
-- The name Claude's apps show for the server (mcbServerName: a package of
-- the bridge in another xTalk's IDE gives that IDE's own)
constant kServerName = "oxt-beyond"
-- What a package of this plugin for another xTalk's IDE carries
-- (tools/plugins); OXT-Beyond's own copy has no such file
constant kCompat = "org.openxtalk.plugin.mcpbridge-compat"
-- Where in the user's ~/.oxt-beyond folder a package keeps the copy of the
-- MCP server that Claude runs (mcbServerPath)
constant kStableServerFile = "mcp/server.js"
-- The web IDE: the preference that it connects at the next visit, the
-- preferences for the key it shares with the MCP server and for the port
-- of this computer that server listens on (set by script only; the setup
-- gives both to the server), the port unless that preference says another
-- (server.js's WEB_PORT), the name Claude's apps show for that server, the
-- name the server's file is downloaded as, and how often the page's queue
-- is read
constant kPrefWebEnabled = "cMcpBridge,web"
constant kPrefWebKey = "cMcpBridge,webKey"
constant kPrefWebPort = "cMcpBridge,webPort"
constant kWebPort = 47861
constant kWebServerName = "oxt-beyond-web"
constant kWebServerFile = "oxt-beyond-mcp-server.js"
constant kWebPollMilliseconds = 100

-- Why the bridge could not start when it last tried, for the menu item
local sStartProblem
-- The web IDE: true while connected or connecting; the link's state and
-- generation, as the page last gave them (mcp/web-link.js); and the count
-- of times it was started, which ends the timer of an earlier start
local sWebOn, sWebState, sWebGeneration, sWebRun

on extensionInitialize
   if the target is not me then
      pass extensionInitialize
   end if
   -- Part of the IDE, not of the user's work
   set the _ideoverride of me to true
   -- In another xTalk's IDE (LiveCode Community 9 and the IDEs built on
   -- it), a package of this plugin (tools/plugins) carries a stack that
   -- gives it the menu item and the Script Editor handlers that IDE lacks.
   -- OXT-Beyond's own copy has no such file, so this does nothing here.
   mcbStartCompat
   -- Turned on in an earlier session: started once the IDE is up
   if mcbOnWeb() then
      if mcbWebIsEnabled() then
         send "mcbWebAutoStart" to me in 2 seconds
      end if
   else if mcbIsEnabled() then
      send "mcbAutoStart" to me in 2 seconds
   end if
end extensionInitialize

on extensionFinalize
   if the target is not me then
      pass extensionFinalize
   end if
   if mcbOnWeb() then
      mcbWebStop
   else
      mcbStop
   end if
   mcbStopCompat
end extensionFinalize

on mcbAutoStart
   if not mcbIsEnabled() then
      exit mcbAutoStart
   end if
   put mcbStart() into sStartProblem
end mcbAutoStart

--------------------------------------------------------------------------------
-- On and off

function mcbIsEnabled
   if mcbIsLockedOff() then
      return false
   end if
   return revIDEGetPreference(kPrefEnabled) is true
end mcbIsEnabled

private function mcbIsLockedOff
   return toLower($OXTBEYOND_MCP_BRIDGE) is among the items of "off,0,false,no"
end mcbIsLockedOff

-- True when the user chose that runs and saves go ahead without asking,
-- and this computer does not forbid it (OXTBEYOND_MCP_BRIDGE_ASK=always)
private function mcbIsUnaskedChosen
   if mcbAskIsLocked() then
      return false
   end if
   return revIDEGetPreference(kPrefUnasked) is true
end mcbIsUnaskedChosen

private function mcbAskIsLocked
   return toLower($OXTBEYOND_MCP_BRIDGE_ASK) is "always"
end mcbAskIsLocked

-- The bridge's tool set_asking changed the user's choice (to turn asking
-- off, only after they said yes in its window): kept as the menu's is
on mcbUnaskedChanged pOn
   revIDESetPreference kPrefUnasked, (pOn is true and not mcbAskIsLocked())
end mcbUnaskedChanged

-- Gives the running bridge the user's choice about asking
private command mcbApplyUnasked
   local tError
   if mcbToolsInUse() then
      try
         mcbSetUnasked mcbIsUnaskedChosen()
      catch tError
      end try
   end if
end mcbApplyUnasked

-- "Stop Asking...": says what it gives away, and on yes lets runs and
-- saves go ahead without asking until the user asks again or turns the
-- bridge off
private command mcbStopAsking
   local tText, tSpec, tChoice
   if mcbAskIsLocked() then
      if not mcbKitSay("Asking stays on", "On this computer, Claude's runs and saves are always asked about (the environment variable OXTBEYOND_MCP_BRIDGE_ASK is always).", "lock", "amber") then
         answer information "On this computer, Claude's runs and saves are always asked about (the environment variable OXTBEYOND_MCP_BRIDGE_ASK is always)." titled kTitle
      end if
      exit mcbStopAsking
   end if
   put "Claude's code will run, and its saves will be made, without a window asking you first." & return & return & \
         "Code Claude runs can do anything " & mcbHostName() & " can: read, change and delete your files, run programs, and reach the internet. " & \
         "So can the code of a stack file that Claude opens. " & \
         "You will not see it before it runs. Claude can be misled by what it reads (a stack, a web page, a file someone gave you) into running code you would not want." & return & return & \
         "Claude's app still asks before each tool unless you told it not to. Changes to stacks can still be undone from this menu, and undoing what you changed yourself is still asked about. " & \
         "Each run and save is written down, with its code, in:" & return & mcbUnaskedLogPathText() & return & return & \
         "This stays until you choose Ask Me Again here or turn the bridge off." into tText
   put "Stop asking before runs and saves?" into tSpec["heading"]
   put "Only for Claude you trust with this computer" into tSpec["subheading"]
   put "triangle-alert" into tSpec["icon"]
   put "rose" into tSpec["tone"]
   put tText into tSpec["text"]
   put "Cancel" & return & "Stop Asking" into tSpec["buttons"]
   put "Cancel" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      answer warning tText with "Cancel" or "Stop Asking" titled kTitle
      put it into tChoice
   end if
   if tChoice is not "Stop Asking" then
      exit mcbStopAsking
   end if
   revIDESetPreference kPrefUnasked, true
   mcbApplyUnasked
end mcbStopAsking

private command mcbAskAgain
   revIDESetPreference kPrefUnasked, false
   mcbApplyUnasked
   if not mcbKitSay("Asking again", "You will be asked before each run of Claude's code and each save.", "lock", "emerald") then
      answer information "You will be asked before each run of Claude's code and each save." titled kTitle
   end if
end mcbAskAgain

-- Where the log of what went ahead without asking is, as the system writes it
private function mcbUnaskedLogPathText
   local tPath, tError
   try
      put mcbUnaskedLogPath() into tPath
   catch tError
      return "the folder .oxt-beyond in your home folder"
   end try
   return mcbNativePath(tPath)
end mcbUnaskedLogPathText

command mcpBridgeMenuPick
   local tProblem, tPort, tClients, tText, tSpec, tChoice, tAskButton, tAskText, tReadButton, tButtons
   if mcbIsLockedOff() then
      put "The bridge is turned off" into tSpec["heading"]
      put "On this computer, by the environment variable OXTBEYOND_MCP_BRIDGE" into tSpec["subheading"]
      put "power" into tSpec["icon"]
      put "amber" into tSpec["tone"]
      if not mcbKit(tSpec, tChoice) then
         answer information "The xTalk MCP Bridge is turned off on this computer (by the environment variable OXTBEYOND_MCP_BRIDGE)." titled kTitle
      end if
      exit mcpBridgeMenuPick
   end if
   if mcbOnWeb() then
      mcbWebMenuPick
      exit mcpBridgeMenuPick
   end if
   if not mcbIsEnabled() then
      put "The xTalk MCP Bridge lets Claude, in the Claude desktop app or in Claude Code, work on the stacks you have open here: read them, build cards, controls, scripts and new stacks, and try code. It uses your own Claude plan (Free, Pro, Max, Team or Enterprise): you sign in to Claude's app as usual, and this IDE needs no API key." & return & return & \
            "Turning it on starts a connection that only programs on this computer can reach, with a key that is kept in a file only you can read, and " & mcbHostName() & " sends nothing to the internet. Then you add " & mcbHostName() & " to Claude once (the next window shows how)." & return & return & \
            "Claude's app asks you before it uses each tool. Here you are asked before any code Claude sends runs (you see the code), and before a stack is saved; everything else Claude changes can be undone from this menu item." into tText
      put "Let Claude work on your stacks" into tSpec["heading"]
      put "With your own Claude plan, in Claude's app or in Claude Code" into tSpec["subheading"]
      put "bot" into tSpec["icon"]
      put tText into tSpec["text"]
      put "Cancel" & return & "Turn On" into tSpec["buttons"]
      put "Cancel" into tSpec["cancel"]
      if not mcbKit(tSpec, tChoice) then
         answer question tText with "Cancel" or "Turn On" titled kTitle
         put it into tChoice
      end if
      if tChoice is not "Turn On" then
         exit mcpBridgeMenuPick
      end if
      put mcbStart() into tProblem
      if tProblem is not empty then
         if not mcbKitSay("The bridge could not start", tProblem, "triangle-alert", "rose") then
            answer error "The bridge could not start:" && tProblem titled kTitle
         end if
         exit mcpBridgeMenuPick
      end if
      revIDESetPreference kPrefEnabled, true
      mcbSetupDialog
      exit mcpBridgeMenuPick
   end if
   -- On: started at launch, or not when that failed
   if mcbPort() is empty then
      put mcbStart() into sStartProblem
   end if
   put mcbPort() into tPort
   if tPort is empty then
      put "The bridge is on but could not start" into tSpec["heading"]
      put "triangle-alert" into tSpec["icon"]
      put "rose" into tSpec["tone"]
      put sStartProblem into tSpec["text"]
      put "Turn Off" & return & "Close" into tSpec["buttons"]
      put "Close" into tSpec["cancel"]
      if not mcbKit(tSpec, tChoice) then
         answer error "The xTalk MCP Bridge is on but could not start:" && sStartProblem with "Turn Off" or "Close" titled kTitle
         put it into tChoice
      end if
      if tChoice is "Turn Off" then
         mcbTurnOff
      end if
      exit mcpBridgeMenuPick
   end if
   put mcbClients() into tClients
   put "The bridge is on" into tSpec["heading"]
   put "bot" into tSpec["icon"]
   put "emerald" into tSpec["tone"]
   if tClients is 0 then
      put "The xTalk MCP Bridge is on. Claude is not connected yet: in Claude's app, ask it to do something with " & mcbHostName() & "." into tText
      put "Claude is not connected yet" into tSpec["subheading"]
      put "In Claude's app, ask it to do something with " & mcbHostName() & "." & return & return into tSpec["text"]
   else
      put "The xTalk MCP Bridge is on, and Claude is connected." into tText
      put "Claude is connected" into tSpec["subheading"]
   end if
   put return & return & "Undo Last Change takes back the newest change Claude made to a stack, or the newest run of its code on one." after tText
   put "Undo Last Change takes back the newest change Claude made to a stack, or the newest run of its code on one." after tSpec["text"]
   -- Asking before runs and saves: on (the default), or off by the user's
   -- choice (mcbStopAsking); a computer that forbids it offers neither
   if mcbIsUnaskedChosen() then
      put "Ask Me Again" into tAskButton
      put return & return & "Claude's code runs, and its saves are made, without asking you. Each is written down in" && mcbUnaskedLogPathText() & "." into tAskText
   else if not mcbAskIsLocked() then
      put "Stop Asking..." into tAskButton
      put return & return & "You are asked before each run of Claude's code and each save." into tAskText
   end if
   put tAskText after tText
   put tAskText after tSpec["text"]
   -- Read Only and the tools turned off, said only when either is so
   put mcbSwitchesText() after tText
   put mcbSwitchesText() after tSpec["text"]
   put mcbReadOnlyButton() into tReadButton
   put "Turn Off" & return & "Undo Last Change" into tButtons
   if tAskButton is not empty then
      put return & tAskButton after tButtons
   end if
   put return & tReadButton & return & "Tools..." & return & "Claude Setup..." & return & "Close" after tButtons
   put tButtons into tSpec["buttons"]
   put "Close" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      -- (answer takes seven buttons at most, which this is with them all)
      if tAskButton is empty then
         answer information tText with "Turn Off" or "Undo Last Change" or tReadButton or "Tools..." or "Claude Setup..." or "Close" titled kTitle
      else
         answer information tText with "Turn Off" or "Undo Last Change" or tAskButton or tReadButton or "Tools..." or "Claude Setup..." or "Close" titled kTitle
      end if
      put it into tChoice
   end if
   switch tChoice
      case "Stop Asking..."
         mcbStopAsking
         break
      case "Ask Me Again"
         mcbAskAgain
         break
      case "Read Only"
         mcbReadOnlyOn
         break
      case "Allow Changes"
         mcbReadOnlyOff
         break
      case "Tools..."
         mcbToolsDialog
         break
      case "Turn Off"
         mcbTurnOff
         break
      case "Undo Last Change"
         mcbUndoLastChange
         break
      case "Claude Setup..."
         mcbSetupDialog
         break
   end switch
end mcpBridgeMenuPick

private command mcbTurnOff
   local tText, tSpec, tChoice
   put "Claude can no longer reach " & mcbHostName() & ", and what it changed can no longer be undone from here (it stays as it is). You can turn it on again from Development > Plugins." into tText
   put "Turn the bridge off?" into tSpec["heading"]
   put "power" into tSpec["icon"]
   put "rose" into tSpec["tone"]
   put tText into tSpec["text"]
   put "Cancel" & return & "Turn Off" into tSpec["buttons"]
   put "Cancel" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      answer question "Turn the xTalk MCP Bridge off?" && tText with "Cancel" or "Turn Off" titled kTitle
      put it into tChoice
   end if
   if tChoice is not "Turn Off" then
      exit mcbTurnOff
   end if
   revIDESetPreference kPrefEnabled, false
   -- Not asking was for this time the bridge was on: turned on again, it asks
   revIDESetPreference kPrefUnasked, false
   mcbStop
end mcbTurnOff

private command mcbUndoLastChange
   local tUndone
   put mcbUndoLast() into tUndone
   if not mcbKitSay("Undo Last Change", tUndone["text"], "rotate-cw", "violet") then
      answer information tUndone["text"] titled kTitle
   end if
end mcbUndoLastChange

--------------------------------------------------------------------------------
-- Read Only, and a switch per tool (see the top)

-- Gives the bridge the user's two switches. Called before the bridge
-- takes its first request, and not caught there: a bridge that could not
-- be told what the user turned off does not start (mcbStart).
command mcbApplySwitches
   if mcbToolsInUse() then
      mcbSetReadOnly (revIDEGetPreference(kPrefReadOnly) is true)
      mcbSetToolsOff revIDEGetPreference(kPrefToolsOff)
   end if
end mcbApplySwitches

-- Read Only on (pOn true) or off: kept, and given to the bridge at once
command mcbChooseReadOnly pOn
   revIDESetPreference kPrefReadOnly, (pOn is true)
   mcbApplySwitches
end mcbChooseReadOnly

-- The tools the user turned off, their names with commas or one a line
-- (empty: every tool is on): kept, and given to the bridge at once
command mcbChooseToolsOff pNames
   replace return with comma in pNames
   revIDESetPreference kPrefToolsOff, pNames
   mcbApplySwitches
end mcbChooseToolsOff

-- The menu's button for Read Only: what choosing it does now
private function mcbReadOnlyButton
   if revIDEGetPreference(kPrefReadOnly) is true then
      return "Allow Changes"
   end if
   return "Read Only"
end mcbReadOnlyButton

-- What the menu says about the two switches: nothing while neither is used
private function mcbSwitchesText
   local tText, tOff
   if revIDEGetPreference(kPrefReadOnly) is true then
      put return & return & "Read Only is on: Claude can read your stacks, and cannot change them, run code or save." into tText
   end if
   put revIDEGetPreference(kPrefToolsOff) into tOff
   if tOff is not empty then
      replace comma with ", " in tOff
      put return & return & "Tools turned off:" && tOff & "." after tText
   end if
   return tText
end mcbSwitchesText

private command mcbReadOnlyOn
   mcbChooseReadOnly true
   if not mcbKitSay("Read Only is on", "Claude can still read your stacks, look at cards and check code. It cannot change a stack, run code, save, or change anything else here, until you choose Allow Changes in this menu.", "lock", "emerald") then
      answer information "Read Only is on. Claude can still read your stacks, look at cards and check code. It cannot change a stack, run code, save, or change anything else here, until you choose Allow Changes in this menu." titled kTitle
   end if
end mcbReadOnlyOn

private command mcbReadOnlyOff
   local tText
   mcbChooseReadOnly false
   if mcbIsUnaskedChosen() then
      put "Claude can change your stacks again. Its code runs, and its saves are made, without asking you." into tText
   else
      put "Claude can change your stacks again. You are asked before each run of its code and each save." into tText
   end if
   if not mcbKitSay("Changes are allowed", tText, "lock", "amber") then
      answer information "Changes are allowed." && tText titled kTitle
   end if
end mcbReadOnlyOff

-- "Tools...": the window with a tick per tool. Its OK and Cancel come
-- back through mcbToolsWindowDone, so nothing here waits on the window.
private command mcbToolsDialog
   local tStack
   if not mcbToolsInUse() then
      exit mcbToolsDialog
   end if
   put mcbBuildToolsWindow(mcbToolNames(), revIDEGetPreference(kPrefToolsOff), mcbChangingTools(), revIDEGetPreference(kPrefReadOnly) is true) into tStack
   set the loc of tStack to the screenLoc
   xtaOpenModal kToolsWindow
end mcbToolsDialog

-- A few plain words on what a tool does, for its tick; empty for a tool
-- that has none here yet, which is then shown by its name alone
private function mcbToolSays pTool
   switch pTool
      case "xtalk_guide"
         return "the guide Claude reads first"
      case "list_stacks"
         return "lists the open stacks"
      case "ide_context"
         return "what you have open, and the last error"
      case "ide_info"
         return "the IDE, the system, screens and fonts"
      case "read_stack"
         return "reads cards and controls"
      case "read_script"
         return "reads a script"
      case "search_scripts"
         return "searches the scripts"
      case "look_at_card"
         return "takes a picture of a card"
      case "lookup_dictionary"
         return "looks a word up in the Dictionary"
      case "check_code"
         return "checks that code compiles"
      case "list_changes"
         return "lists what Claude changed"
      case "debug_state"
         return "reads a paused script"
      case "wait_until"
         return "waits for a control to change"
      case "make_changes"
         return "builds and changes stacks"
      case "edit_script"
         return "changes part of a script"
      case "set_script_from_file"
         return "sets a script from a file"
      case "run_code"
         return "runs Claude's code"
      case "save_stack"
         return "saves a stack"
      case "undo_changes"
         return "takes Claude's changes back"
      case "close_stack"
         return "closes a stack"
      case "import_hypercard"
         return "brings in a HyperCard stack"
      case "stop_paused_script"
         return "stops a paused script"
      case "answer_dialog"
         return "presses a button of a dialog"
      case "set_asking"
         return "changes whether you are asked"
      case "set_quiet"
         return "turns the sounds off or on"
      case "restart_ide"
         return "restarts the IDE"
      case "open_stack"
         return "opens a stack file"
      case "show_in_ide"
         return "shows you a card or a script"
   end switch
   return empty
end mcbToolSays

-- Builds the Tools window, not yet shown, and gives the long id of its
-- stack: a tick per tool of pTools (names, one a line), without it for
-- the tools of pOff (commas). The tools of pChanging (one a line), which
-- Read Only refuses, stand apart from the ones that read, and pReadOnly
-- true says under them that they are refused whatever their ticks. Apart
-- from showing it, so that the engine tests can build and read it.
function mcbBuildToolsWindow pTools, pOff, pChanging, pReadOnly
   local tOldDefault, tStack, tName, tReading, tChanging, tRows, tColumn, tLeft, tTop, tBottom, tList, tButton, tLabel
   local tColumnWidth, tRowHeight, tRight
   put 360 into tColumnWidth
   put 22 into tRowHeight
   put 2 * tColumnWidth + 32 into tRight
   replace return with comma in pOff
   repeat for each line tName in pTools
      if tName is among the lines of pChanging then
         put tName & return after tChanging
      else
         put tName & return after tReading
      end if
   end repeat
   put max(the number of lines of tReading, the number of lines of tChanging) into tRows
   put the defaultStack into tOldDefault
   lock screen
   lock messages
   if there is a stack kToolsWindow then
      delete stack kToolsWindow
   end if
   create invisible stack kToolsWindow
   put the long id of stack kToolsWindow into tStack
   -- Part of the IDE, not of the user's work
   set the _ideoverride of tStack to true
   set the defaultStack to kToolsWindow
   set the title of tStack to kTitle & ": Tools"
   set the resizable of tStack to false
   set the cOwner of tStack to the long id of me
   create field "Heading"
   mcbToolsWindowLabel "Heading", "A tool with its tick is one Claude may use. Without it, Claude is told that you turned that tool off.", 16, 12, tRight, 48
   repeat with tColumn = 1 to 2
      put 16 + (tColumn - 1) * (tColumnWidth + 16) into tLeft
      put 54 into tTop
      if tColumn is 1 then
         put tReading into tList
         put "Tools that read" into tLabel
      else
         put tChanging into tList
         put "Tools that change things" into tLabel
      end if
      create field ("Title" && tColumn)
      mcbToolsWindowLabel "Title" && tColumn, tLabel, tLeft, tTop, tLeft + tColumnWidth, tTop + 20
      set the textStyle of field ("Title" && tColumn) to "bold"
      add 24 to tTop
      repeat for each line tName in tList
         create button ("Tool" && tName)
         put the long id of button ("Tool" && tName) into tButton
         set the style of tButton to "checkbox"
         -- Ticked, a checkbox made by script is drawn with a raised frame
         -- (hiliteBorder); the Tools palette's have none
         set the hiliteBorder of tButton to false
         set the cTool of tButton to tName
         if mcbToolSays(tName) is empty then
            set the label of tButton to tName
         else
            set the label of tButton to tName & "  (" & mcbToolSays(tName) & ")"
         end if
         set the hilite of tButton to (tName is not among the items of pOff)
         set the rect of tButton to tLeft, tTop, tLeft + tColumnWidth, tTop + tRowHeight
         add tRowHeight to tTop
      end repeat
   end repeat
   put 54 + 24 + tRows * tRowHeight + 8 into tBottom
   if pReadOnly is true then
      create field "Read Only"
      mcbToolsWindowLabel "Read Only", "Read Only is on: the tools that change things are refused, whatever their ticks.", 16, tBottom, tRight, tBottom + 20
      add 26 to tBottom
   end if
   create button "Cancel"
   set the rect of button "Cancel" to tRight - 196, tBottom, tRight - 106, tBottom + 24
   create button "OK"
   set the rect of button "OK" to tRight - 98, tBottom, tRight, tBottom + 24
   set the default of button "OK" to true
   set the width of tStack to tRight + 16
   set the height of tStack to tBottom + 24 + 16
   -- OK and Cancel, the Escape key and the window's close box come back
   -- to this plugin, which keeps the ticks or not and closes the window
   set the script of tStack to "on mouseUp" & return & \
         "   if the short name of the target is " & quote & "OK" & quote & " then" & return & \
         "      dispatch " & quote & "mcbToolsWindowDone" & quote & " to the cOwner of me with true" & return & \
         "   else if the short name of the target is " & quote & "Cancel" & quote & " then" & return & \
         "      dispatch " & quote & "mcbToolsWindowDone" & quote & " to the cOwner of me with false" & return & \
         "   end if" & return & \
         "end mouseUp" & return & return & \
         "on escapeKey" & return & \
         "   dispatch " & quote & "mcbToolsWindowDone" & quote & " to the cOwner of me with false" & return & \
         "end escapeKey" & return & return & \
         "on closeStackRequest" & return & \
         "   dispatch " & quote & "mcbToolsWindowDone" & quote & " to the cOwner of me with false" & return & \
         "end closeStackRequest" & return
   unlock messages
   if tOldDefault is not empty and there is a stack tOldDefault then
      set the defaultStack to tOldDefault
   end if
   unlock screen
   return tStack
end mcbBuildToolsWindow

-- A line of words in the Tools window: the field pName of the stack being
-- built, which is the defaultStack
private command mcbToolsWindowLabel pName, pText, pLeft, pTop, pRight, pBottom
   set the text of field pName to pText
   set the lockText of field pName to true
   set the traversalOn of field pName to false
   set the opaque of field pName to false
   set the showBorder of field pName to false
   set the threeD of field pName to false
   set the borderWidth of field pName to 0
   set the dontWrap of field pName to false
   set the rect of field pName to pLeft, pTop, pRight, pBottom
end mcbToolsWindowLabel

-- The tools without a tick in the Tools window, a comma list
function mcbToolsWindowOff
   local tIndex, tButton, tOff
   if there is not a stack kToolsWindow then
      return empty
   end if
   repeat with tIndex = 1 to the number of buttons of card 1 of stack kToolsWindow
      put the long id of button tIndex of card 1 of stack kToolsWindow into tButton
      if the cTool of tButton is not empty and the hilite of tButton is not true then
         put the cTool of tButton & comma after tOff
      end if
   end repeat
   delete the last char of tOff
   return tOff
end mcbToolsWindowOff

-- The Tools window's OK (pKeep true) or its Cancel: the ticks become the
-- user's choice, or are forgotten, and the window closes. It is deleted a
-- moment later, once its own script, which called this, has ended.
command mcbToolsWindowDone pKeep
   if there is not a stack kToolsWindow then
      exit mcbToolsWindowDone
   end if
   if pKeep is true then
      mcbChooseToolsOff mcbToolsWindowOff()
   end if
   lock messages
   close stack kToolsWindow
   unlock messages
   send "mcbToolsWindowGone" to me in 10 milliseconds
end mcbToolsWindowDone

on mcbToolsWindowGone
   lock messages
   if there is a stack kToolsWindow and the mode of stack kToolsWindow is 0 then
      delete stack kToolsWindow
   end if
   unlock messages
end mcbToolsWindowGone

-- OXT-Beyond: the bridge's windows in the look of Learn, Home and the
-- About window: OXT-Beyond's revIDEKitDialog, with pSpec as it describes,
-- titled as answer was. False when that dialog is not shown, and the
-- caller asks with answer as before: in another xTalk's IDE, which has no
-- such dialog (a package of this plugin, tools/plugins), with the Option
-- (Alt) key down, and in the web IDE. rChoice gets the button pressed, as
-- answer's it.
private function mcbKit pSpec, @rChoice
   local tShown, tError
   put empty into rChoice
   if the optionKey is down then
      return false
   end if
   put kTitle into pSpec["title"]
   try
      put revIDEKitDialog(pSpec, rChoice) into tShown
   catch tError
      put false into tShown
   end try
   return tShown is true
end mcbKit

private function mcbKitSay pHeading, pText, pIcon, pTone
   local tSpec, tChoice
   put pHeading into tSpec["heading"]
   put pText into tSpec["text"]
   put pIcon into tSpec["icon"]
   put pTone into tSpec["tone"]
   return mcbKit(tSpec, tChoice)
end mcbKitSay

-- Loads the bridge's library and starts it; empty, or why it could not
private function mcbStart
   local tFolder, tError
   put mcbPluginFolder() into tFolder
   try
      if there is not a stack kTools then
         get the short name of stack (tFolder & "/mcpbridge-tools.livecodescript")
      end if
      if not mcbToolsInUse() then
         start using stack kTools
      end if
      set the _ideoverride of stack kTools to true
      -- Read Only and the tools turned off, kept from an earlier session:
      -- before the bridge listens, so that no call gets past either
      mcbApplySwitches
      get mcbServerStart(mcbAssistantFolder(), the long id of me, empty)
   catch tError
      return line 1 of tError
   end try
   -- The user's choice about asking, kept from an earlier session
   mcbApplyUnasked
   return empty
end mcbStart

private command mcbStop
   local tError
   if mcbToolsInUse() then
      try
         mcbServerStop
      catch tError
      end try
      stop using stack kTools
   end if
   put empty into sStartProblem
end mcbStop

private function mcbToolsInUse
   local tLine
   if there is not a stack kTools then
      return false
   end if
   repeat for each line tLine in the stacksInUse
      if there is a stack tLine and the long id of stack tLine is the long id of stack kTools then
         return true
      end if
   end repeat
   return false
end mcbToolsInUse

private function mcbPort
   if not mcbToolsInUse() then
      return empty
   end if
   return mcbServerPort()
end mcbPort

private function mcbClients
   if not mcbToolsInUse() then
      return 0
   end if
   return mcbServerClients()
end mcbClients

private function mcbPluginFolder
   set the itemDelimiter to slash
   return item 1 to -2 of the effective filename of me
end mcbPluginFolder

-- The xTalk Assistant's folder, beside this one. A package of the bridge
-- for another xTalk's IDE (tools/plugins) is installed in a folder of its
-- own, named with its version, so it carries the assistant's core, build
-- library and guide in a folder inside its own (kBundledAssistantFolder);
-- that one is used only when there is no assistant beside the bridge, as
-- there always is in OXT-Beyond.
private function mcbAssistantFolder
   local tBeside
   set the itemDelimiter to slash
   put item 1 to -2 of mcbPluginFolder() & slash & kAssistantFolderName into tBeside
   if there is not a folder tBeside and there is a folder (mcbPluginFolder() & slash & kBundledAssistantFolder) then
      return mcbPluginFolder() & slash & kBundledAssistantFolder
   end if
   return tBeside
end mcbAssistantFolder

--------------------------------------------------------------------------------
-- Setting Claude up

private command mcbSetupDialog
   local tText, tSpec, tChoice
   put "Add " & mcbHostName() & " to Claude once, in the app you use:" & return & return & \
         "Claude desktop app: press Save Desktop Extension..., then in Claude choose Settings > Extensions > Advanced settings > Install Extension... and choose the file it saved (opening the file works only where Windows or macOS knows it is Claude's). Claude's app runs it with its own Node.js; you install nothing else." & return & return & \
         "Or press Add to Claude Desktop, which adds " & mcbHostName() & " to the Claude desktop app's settings file for you. That way needs Node.js (nodejs.org)." & return & return & \
         "Claude Code: press Copy Claude Code Command and paste it into a terminal. It needs Node.js 16 or later." & return & return & \
         "Another app that runs MCP servers (Codex, Gemini CLI, Cursor, VS Code, Windsurf, LM Studio and others): press Other MCP Apps..." & return & return & \
         "Then sign in to Claude with your own account, as usual, and ask it to work on your stack. This IDE must be open with the bridge on." into tText
   put "Add " & mcbHostName() & " to Claude" into tSpec["heading"]
   put "Once, in the app you use" into tSpec["subheading"]
   put "bot" into tSpec["icon"]
   put "Save Desktop Extension...|Claude desktop app: save the desktop extension|package|" & \
         "Then in Claude choose Settings > Extensions > Advanced settings > Install Extension... and choose the file it saved. Claude's app runs it with its own Node.js; you install nothing else." & return & \
         "Add to Claude Desktop|Claude desktop app: add it to Claude's settings|settings|" & \
         "Adds " & mcbHostName() & " to the Claude desktop app's settings file for you. This way needs Node.js (nodejs.org)." & return & \
         "Copy Claude Code Command|Claude Code: copy the command|square-terminal|" & \
         "Paste it into a terminal. It needs Node.js 16 or later." & return & \
         "Other MCP Apps...|Another app that runs MCP servers|puzzle|" & \
         "Codex, Gemini CLI, Cursor, VS Code, Windsurf, LM Studio and others. They need Node.js." into tSpec["choices"]
   put "Then sign in to Claude with your own account, as usual, and ask it to work on your stack. This IDE must be open with the bridge on." into tSpec["text"]
   put "Close" into tSpec["buttons"]
   put "Close" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      answer information tText with "Save Desktop Extension..." or "Add to Claude Desktop" or "Copy Claude Code Command" or "Other MCP Apps..." or "Close" titled kTitle
      put it into tChoice
   end if
   switch tChoice
      case "Other MCP Apps..."
         mcbOtherAppsDialog
         break
      case "Save Desktop Extension..."
         mcbSaveDesktopExtension
         break
      case "Add to Claude Desktop"
         mcbAddToClaudeDesktop
         break
      case "Copy Claude Code Command"
         set the clipboardData["text"] to mcbClaudeCodeCommand()
         put "The command is on the clipboard" into tSpec["heading"]
         put empty into tSpec["subheading"]
         put "square-terminal" into tSpec["icon"]
         put "Paste it into a terminal (Ctrl+V, or Command-V on a Mac), then start Claude Code (claude) and ask it to work on your stack. It reads:" into tSpec["text"]
         put mcbClaudeCodeCommand() into tSpec["detail"]
         put "Terminal" into tSpec["detailKind"]
         put empty into tSpec["choices"]
         put "OK" into tSpec["buttons"]
         put "OK" into tSpec["cancel"]
         if not mcbKit(tSpec, tChoice) then
            answer information "The command is on the clipboard: paste it into a terminal (Ctrl+V, or Command-V on a Mac), then start Claude Code (claude) and ask it to work on your stack. It reads:" & return & return & mcbClaudeCodeCommand() titled kTitle
         end if
         break
   end switch
end mcbSetupDialog

-- Setting up another app that runs MCP servers: the bridge's server is an
-- ordinary one on stdio (mcp/server.js, run with Node.js), so any such app
-- can start it. Codex and Gemini CLI add it with a command of their own;
-- the others read the same JSON entry Claude's settings file holds, in a
-- file of their own.
private command mcbOtherAppsDialog
   local tText, tSpec, tChoice, tCopied, tHow
   put "Add " & mcbHostName() & " to another app that runs MCP servers. Each needs Node.js (nodejs.org), and this IDE open with the bridge on:" & return & return & \
         "Codex (OpenAI's coding agent): press Copy Codex Command and paste it into a terminal." & return & return & \
         "Gemini CLI: press Copy Gemini CLI Command and paste it into a terminal." & return & return & \
         "Cursor, Windsurf, Cline, Roo Code, LM Studio, Continue and other apps: press Copy MCP JSON and paste it into the app's MCP settings file (in Cursor, ~/.cursor/mcp.json; in LM Studio, Program > Install > Edit mcp.json). VS Code names the list " & quote & "servers" & quote & " instead of " & quote & "mcpServers" & quote & ", in .vscode/mcp.json." into tText
   put "Add " & mcbHostName() & " to another app" into tSpec["heading"]
   put "Any app that runs MCP servers" into tSpec["subheading"]
   put "puzzle" into tSpec["icon"]
   put "Copy Codex Command|Codex: copy the command|square-terminal|" & \
         "Paste it into a terminal, then start Codex and ask it to work on your stack." & return & \
         "Copy Gemini CLI Command|Gemini CLI: copy the command|square-terminal|" & \
         "Paste it into a terminal, then start Gemini CLI and ask it to work on your stack." & return & \
         "Copy MCP JSON|Cursor, Windsurf, LM Studio and others: copy the JSON|braces|" & \
         "Paste it into the app's MCP settings file. VS Code names the list " & quote & "servers" & quote & "." into tSpec["choices"]
   put "Each needs Node.js (nodejs.org), and this IDE open with the bridge on." into tSpec["text"]
   put "Close" into tSpec["buttons"]
   put "Close" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      answer information tText with "Copy Codex Command" or "Copy Gemini CLI Command" or "Copy MCP JSON" or "Close" titled kTitle
      put it into tChoice
   end if
   switch tChoice
      case "Copy Codex Command"
         put mcbCodexCommand() into tCopied
         put "Paste it into a terminal (Ctrl+V, or Command-V on a Mac), then start Codex (codex) and ask it to work on your stack. It reads:" into tHow
         break
      case "Copy Gemini CLI Command"
         put mcbGeminiCommand() into tCopied
         put "Paste it into a terminal (Ctrl+V, or Command-V on a Mac), then start Gemini CLI (gemini) and ask it to work on your stack. It reads:" into tHow
         break
      case "Copy MCP JSON"
         put mcbMcpJson() into tCopied
         put "Paste it into the app's MCP settings file (or, if the file has an " & quote & "mcpServers" & quote & " list already, just the " & mcbServerName() & " entry inside it), save it, and restart the app. It reads:" into tHow
         break
      default
         exit mcbOtherAppsDialog
   end switch
   set the clipboardData["text"] to tCopied
   put "It is on the clipboard" into tSpec["heading"]
   put empty into tSpec["subheading"]
   put "clipboard-copy" into tSpec["icon"]
   put tHow into tSpec["text"]
   put tCopied into tSpec["detail"]
   if tChoice is "Copy MCP JSON" then
      put "JSON" into tSpec["detailKind"]
   else
      put "Terminal" into tSpec["detailKind"]
   end if
   put empty into tSpec["choices"]
   put "OK" into tSpec["buttons"]
   put "OK" into tSpec["cancel"]
   if not mcbKit(tSpec, tChoice) then
      answer information "It is on the clipboard. " & tHow & return & return & tCopied titled kTitle
   end if
end mcbOtherAppsDialog

-- Where the Claude desktop app keeps its settings file: the files to add
-- the server to, one a line (mcbClaudeConfigFiles)
private function mcbClaudeConfigPath
   return mcbClaudeConfigFiles(the platform, mcbSystemFolders())
end mcbClaudeConfigPath

-- The folders of this computer that Claude's settings file and Node.js are
-- looked for in, with slashes: the user's home, and what the environment
-- names (on Windows the application data folders and Program Files;
-- elsewhere the folders a version manager of Node.js was told to use)
private function mcbSystemFolders
   local tFolders, tKey
   put specialFolderPath("home") into tFolders["home"]
   put $APPDATA into tFolders["appData"]
   put $LOCALAPPDATA into tFolders["localAppData"]
   put $ProgramFiles into tFolders["programFiles"]
   put $XDG_CONFIG_HOME into tFolders["xdgConfig"]
   put $NVM_DIR into tFolders["nvm"]
   put $NVM_HOME into tFolders["nvmWindows"]
   put $FNM_DIR into tFolders["fnm"]
   put $VOLTA_HOME into tFolders["volta"]
   repeat for each key tKey in tFolders
      replace backslash with slash in tFolders[tKey]
   end repeat
   return tFolders
end mcbSystemFolders

-- The Claude desktop app's settings files on a computer of the platform
-- pPlatform whose folders are pFolders (mcbSystemFolders): the files to
-- add the server to, one a line. On Windows, Claude installed from the
-- Microsoft Store keeps its settings in a folder of its own (under
-- Packages in the user's local application data, in a folder whose name
-- begins Claude_) and does not read the usual one, so the bridge said
-- "Added" and Claude showed nothing. Each such install is given, and the
-- usual file with them only when its folder is there (Claude's own
-- installer was used too). With no Store install it is the usual file,
-- as it was before; so it is on a Mac and elsewhere.
function mcbClaudeConfigFiles pPlatform, pFolders
   local tFiles, tFolder, tPackages, tNames, tName
   switch pPlatform
      case "Win32"
         put pFolders["localAppData"] & "/Packages" into tPackages
         if pFolders["localAppData"] is not empty and there is a folder tPackages then
            put folders(tPackages) into tNames
            sort lines of tNames
            repeat for each line tName in tNames
               if tName begins with "Claude_" then
                  put tPackages & slash & tName & "/LocalCache/Roaming/Claude/claude_desktop_config.json" & return after tFiles
               end if
            end repeat
         end if
         put pFolders["appData"] & "/Claude" into tFolder
         if tFiles is empty or there is a folder tFolder then
            put tFolder & "/claude_desktop_config.json" & return after tFiles
         end if
         delete the last char of tFiles
         break
      case "MacOS"
         put pFolders["home"] & "/Library/Application Support/Claude/claude_desktop_config.json" into tFiles
         break
      default
         put pFolders["xdgConfig"] into tFolder
         if tFolder is empty then
            put pFolders["home"] & "/.config" into tFolder
         end if
         put tFolder & "/Claude/claude_desktop_config.json" into tFiles
   end switch
   return tFiles
end mcbClaudeConfigFiles

-- The path as the platform writes it, for the user to read
private function mcbNativePath pPath
   if the platform is "Win32" then
      replace slash with backslash in pPath
   end if
   return pPath
end mcbNativePath

-- The node program as Claude's settings should name it: "node" when the
-- system finds it by that name, as before; else its full path where an
-- installer or a version manager put it (mcbNodeByPath), which Claude's
-- app, started with the same PATH as this IDE, would not find by name
-- either; empty when there is none.
private function mcbNodePath
   if mcbNodeOnPath() then
      return "node"
   end if
   return mcbNativePath(mcbNodeByPath(the platform, mcbSystemFolders()))
end mcbNodePath

-- True when a program named node is found on the PATH
private function mcbNodeOnPath
   local tOut, tResult, tHide, tWhere
   put the hideConsoleWindows into tHide
   set the hideConsoleWindows to true
   if the platform is "Win32" then
      -- where.exe by its full path: a PATH without System32 (seen on a
      -- user's PC) still finds node, but not where
      put "where" into tWhere
      if $SystemRoot is not empty and there is a file ($SystemRoot & "/System32/where.exe") then
         put quote & $SystemRoot & "\System32\where.exe" & quote into tWhere
      end if
      put shell(tWhere && "node") into tOut
   else
      put shell("command -v node") into tOut
   end if
   put the result into tResult
   set the hideConsoleWindows to tHide
   return tResult is 0 and word 1 to -1 of tOut is not empty
end mcbNodeOnPath

-- Where Node.js is on a computer of the platform pPlatform whose folders
-- are pFolders (mcbSystemFolders), for when it is not on the PATH: the
-- full path, with slashes, of the node program in the first of the
-- places its installers and version managers put it, or empty. An app
-- opened from the Finder, the Dock or a desktop's menu has the system's
-- PATH, without /usr/local/bin (nodejs.org's installer), Homebrew's and
-- MacPorts' folders, or what nvm, fnm and Volta add in a terminal, and
-- the bridge said Node.js was not installed when it was. pFolders["root"]
-- is put before the fixed places (the tests' stand-in for the disk).
function mcbNodeByPath pPlatform, pFolders
   local tPlaces, tPlace, tHome, tRoot, tFolder
   put pFolders["home"] into tHome
   put pFolders["root"] into tRoot
   if pPlatform is "Win32" then
      -- nodejs.org's installer; nvm for Windows, its newest version; fnm's
      -- default version; Volta
      if pFolders["programFiles"] is not empty then
         put pFolders["programFiles"] & "/nodejs/node.exe" & return after tPlaces
      end if
      put pFolders["nvmWindows"] into tFolder
      if tFolder is empty and pFolders["appData"] is not empty then
         put pFolders["appData"] & "/nvm" into tFolder
      end if
      if tFolder is not empty then
         put mcbNewestNode(tFolder, "node.exe") & return after tPlaces
      end if
      if pFolders["appData"] is not empty then
         put pFolders["appData"] & "/fnm/aliases/default/node.exe" & return after tPlaces
      end if
      if pFolders["localAppData"] is not empty then
         put pFolders["localAppData"] & "/Volta/bin/node.exe" & return after tPlaces
      end if
   else
      if pPlatform is "MacOS" then
         put tRoot & "/usr/local/bin/node" & return & tRoot & "/opt/homebrew/bin/node" & return & tRoot & "/opt/local/bin/node" & return after tPlaces
      else
         put tRoot & "/usr/local/bin/node" & return & tRoot & "/snap/bin/node" & return after tPlaces
      end if
      if tHome is not empty then
         -- Volta; fnm's default version; nvm's newest
         put pFolders["volta"] into tFolder
         if tFolder is empty then
            put tHome & "/.volta" into tFolder
         end if
         put tFolder & "/bin/node" & return after tPlaces
         if pFolders["fnm"] is not empty then
            put pFolders["fnm"] & "/aliases/default/bin/node" & return after tPlaces
         end if
         if pPlatform is "MacOS" then
            put tHome & "/Library/Application Support/fnm/aliases/default/bin/node" & return after tPlaces
         end if
         put tHome & "/.local/share/fnm/aliases/default/bin/node" & return & tHome & "/.fnm/aliases/default/bin/node" & return after tPlaces
         put pFolders["nvm"] into tFolder
         if tFolder is empty then
            put tHome & "/.nvm" into tFolder
         end if
         put mcbNewestNode(tFolder & "/versions/node", "bin/node") & return after tPlaces
      end if
   end if
   repeat for each line tPlace in tPlaces
      if tPlace is not empty and there is a file tPlace then
         return tPlace
      end if
   end repeat
   return empty
end mcbNodeByPath

-- The file pInside of the newest version of Node.js among the folders of
-- pFolder that are named for a version (v20.11.1), or empty
private function mcbNewestNode pFolder, pInside
   local tNames, tName, tBest, tBestKey, tKey
   if there is not a folder pFolder then
      return empty
   end if
   put folders(pFolder) into tNames
   set the itemDelimiter to "."
   repeat for each line tName in tNames
      if not matchText(tName, "^v[0-9]+\.[0-9]+\.[0-9]+$") or there is not a file (pFolder & slash & tName & slash & pInside) then
         next repeat
      end if
      put char 2 to -1 of item 1 of tName * 1000000 + item 2 of tName * 1000 + item 3 of tName into tKey
      if tBest is empty or tKey > tBestKey then
         put tName into tBest
         put tKey into tBestKey
      end if
   end repeat
   if tBest is empty then
      return empty
   end if
   return pFolder & slash & tBest & slash & pInside
end mcbNewestNode

-- Adds the server's entry (pName, run by pNode with the server
-- pServerPath; pBridgeFile as mcbDesktopConfigText takes it) to the Claude
-- desktop app's settings file pFile, keeping the rest of the file as it
-- was. A copy of the file as it was is kept beside it: the first time as
-- <file>.bak, which is never written again, so that it stays the user's
-- own file from before the bridge touched it (a second Add used to write
-- over it); later as <file>.bak2, the file as it was before the newest
-- Add. An array: "problem" when the file cannot be read as JSON or
-- written (it is then as it was), else "backup", the copy made, when one
-- was; and "text", what the file holds or should hold.
function mcbWriteClaudeConfig pFile, pName, pServerPath, pBridgeFile, pNode
   local tDone, tFolder, tOld, tData, tMerged, tBackup, tProblem, tError
   if there is a file pFile then
      put url ("binfile:" & pFile) into tData
      put the result into tProblem
      -- There, and not read (its rights, or a program that holds it): it
      -- is not an empty file, and is not written over
      if tProblem is not empty then
         put "it could not be read (" & tProblem & ")" into tDone["problem"]
         put "unread" into tDone["why"]
         return tDone
      end if
      put textDecode(tData, "UTF-8") into tOld
      -- A byte order mark some editors write
      if char 1 of tOld is numToCodepoint(65279) then
         delete char 1 of tOld
      end if
   end if
   try
      put mcbDesktopConfigTextWith(tOld, pName, pServerPath, pBridgeFile, pNode) into tMerged
   catch tError
      put line 1 of tError into tMerged["problem"]
   end try
   if tMerged["problem"] is not empty then
      put tMerged["problem"] into tDone["problem"]
      put "unread" into tDone["why"]
      return tDone
   end if
   put tMerged["text"] into tDone["text"]
   set the itemDelimiter to slash
   put item 1 to -2 of pFile into tFolder
   if there is not a folder tFolder then
      mcbCreateFolders tFolder
   end if
   if tData is not empty then
      if there is not a file (pFile & ".bak") then
         put pFile & ".bak" into tBackup
      else if url ("binfile:" & pFile & ".bak") is not tData then
         put pFile & ".bak2" into tBackup
      end if
      if tBackup is not empty then
         put tData into url ("binfile:" & tBackup)
         put the result into tProblem
         if tProblem is not empty then
            put "no copy of it could be kept (" & tProblem & ")" into tDone["problem"]
            put "unwritten" into tDone["why"]
            return tDone
         end if
         put tBackup into tDone["backup"]
      end if
   end if
   put textEncode(tMerged["text"], "UTF-8") into url ("binfile:" & pFile)
   put the result into tProblem
   if tProblem is not empty then
      put tProblem into tDone["problem"]
      put "unwritten" into tDone["why"]
   end if
   return tDone
end mcbWriteClaudeConfig

-- Creates the folder pFolder and those above it that are missing
private command mcbCreateFolders pFolder
   local tAbove
   if pFolder is empty or there is a folder pFolder then
      exit mcbCreateFolders
   end if
   set the itemDelimiter to slash
   put item 1 to -2 of pFolder into tAbove
   if tAbove is not empty and tAbove is not pFolder then
      mcbCreateFolders tAbove
   end if
   create folder pFolder
end mcbCreateFolders

-- Adds OXT-Beyond's entry to the Claude desktop app's settings file, after
-- the user says yes, keeping the rest of the file as it was and a copy of
-- it beside it (mcbWriteClaudeConfig). The windows name the file, or the
-- files where Claude keeps more than one on this computer
-- (mcbClaudeConfigFiles), and the node program when it goes in by its
-- full path. When a file cannot be read as JSON, the whole entry goes on
-- the clipboard for the user to put in by hand.
private command mcbAddToClaudeDesktop
   local tFiles, tFile, tNode, tNote, tDone, tWritten, tFailed, tText, tKept, tSay
   put mcbClaudeConfigPath() into tFiles
   put mcbNodePath() into tNode
   if tNode is empty then
      put return & return & "Node.js does not seem to be installed (no node program was found). Install it from nodejs.org first, or use Save Desktop Extension..., which needs none." into tNote
   else if tNode is not "node" then
      put " (" & tNode & ")" into tSay
   end if
   if the number of lines of tFiles > 1 then
      put "Add " & mcbHostName() & " to the Claude desktop app's settings files? Claude keeps more than one on this computer:" into tText
   else
      put "Add " & mcbHostName() & " to the Claude desktop app's settings file?" into tText
   end if
   answer question tText & return & return & mcbNativePath(tFiles) & return & return & \
         "Its other settings stay as they are. A copy of the file as it is now is kept beside it: claude_desktop_config.json.bak the first time, which is not written over again, and .bak2 after that. Claude runs the bridge's server with Node.js" & tSay & "." & tNote \
         with "Cancel" or "Add" titled kTitle
   if it is not "Add" then
      exit mcbAddToClaudeDesktop
   end if
   repeat for each line tFile in tFiles
      put mcbWriteClaudeConfig(tFile, mcbServerName(), mcbServerPath(), mcbBridgeFile(), tNode) into tDone
      if tDone["problem"] is empty then
         put mcbNativePath(tFile) & return after tWritten
      else
         put mcbNativePath(tFile) && "(" & tDone["problem"] & ")" & return after tFailed
         if tDone["why"] is "unwritten" and tDone["text"] is not empty then
            put tDone["text"] into tKept
         end if
      end if
   end repeat
   delete the last char of tWritten
   delete the last char of tFailed
   if tWritten is empty then
      if tKept is not empty then
         set the clipboardData["text"] to tKept
         answer error "The settings file could not be written:" & return & tFailed & return & return & \
               "What it should hold is on the clipboard: in Claude, open Settings > Developer > Edit Config, replace the text with it (Ctrl+V), save, and quit and reopen Claude." titled kTitle
      else
         set the clipboardData["text"] to mcbDesktopConfig()
         answer error "The settings file could not be changed:" & return & tFailed & return & return & \
               mcbHostName() & "'s entry is on the clipboard. In Claude, open Settings > Developer > Edit Config, paste it (Ctrl+V) inside " & quote & "mcpServers" & quote & \
               ", save, and quit and reopen Claude." titled kTitle
      end if
      exit mcbAddToClaudeDesktop
   end if
   put "Added to:" & return & tWritten into tText
   if tFailed is not empty then
      put return & return & "Not changed:" & return & tFailed after tText
   end if
   answer information tText & return & return & \
         "Now quit the Claude desktop app completely and open it again: closing its window is not enough (on Windows, right-click its icon by the clock and choose Quit; on a Mac, Claude > Quit Claude)." & return & return & \
         "Then ask Claude to list your " & mcbHostName() & " stacks. If it cannot, Claude's log of the server is in its logs folder (Settings > Developer shows it), as mcp-server-" & mcbServerName() & ".log." titled kTitle
end mcbAddToClaudeDesktop

-- The server's file, in the form of the platform's paths. A package of
-- the bridge for another xTalk's IDE is installed in a folder named with
-- its version, which the next version replaces, so there Claude is given
-- a copy that outlives an upgrade (the compatibility stack's
-- xtpcStableCopy); OXT-Beyond's own copy has no compatibility stack, and
-- its path is given as it is.
private function mcbServerPath
   local tPath, tCopy
   put mcbPluginFolder() & "/mcp/server.js" into tPath
   if there is a stack kCompat then
      dispatch function "xtpcStableCopy" to stack kCompat with tPath, kStableServerFile, false
      put the result into tCopy
      if it is "handled" and tCopy is not empty then
         put tCopy into tPath
      end if
   end if
   if the platform is "Win32" then
      replace slash with backslash in tPath
   end if
   return tPath
end mcbServerPath

-- The name Claude's apps give the server: "oxt-beyond", or in a package
-- of the bridge for another xTalk's IDE that IDE's (its compatibility
-- stack's xtpcServerName), so that two IDEs bridged on one computer are
-- two servers
private function mcbServerName
   local tName
   if there is a stack kCompat then
      dispatch function "xtpcServerName" to stack kCompat
      put the result into tName
      if it is "handled" and tName is not empty then
         return tName
      end if
   end if
   return kServerName
end mcbServerName

-- The file the server is told to read the port and token from
-- (OXT_MCP_BRIDGE_FILE), in the form of the platform's paths: in a package
-- for another xTalk's IDE, that IDE's own (xtpcBridgeFile, which the
-- bridge writes: mcbInfoFilePath); empty in OXT-Beyond, whose server reads
-- its own ~/.oxt-beyond/mcp-bridge.json unasked
private function mcbBridgeFile
   local tFile
   if there is a stack kCompat then
      dispatch function "xtpcBridgeFile" to stack kCompat
      put the result into tFile
      if it is not "handled" then
         put empty into tFile
      end if
   end if
   if the platform is "Win32" then
      replace slash with backslash in tFile
   end if
   return tFile
end mcbBridgeFile

private function mcbClaudeCodeCommand
   local tEnv
   if mcbBridgeFile() is not empty then
      put " -e" && quote & "OXT_MCP_BRIDGE_FILE=" & mcbBridgeFile() & quote into tEnv
   end if
   return "claude mcp add --scope user" && mcbServerName() & tEnv && "-- node" && quote & mcbServerPath() & quote
end mcbClaudeCodeCommand

-- The command that adds the bridge's server to Codex (codex mcp add)
private function mcbCodexCommand
   local tEnv
   if mcbBridgeFile() is not empty then
      put " --env" && quote & "OXT_MCP_BRIDGE_FILE=" & mcbBridgeFile() & quote into tEnv
   end if
   return "codex mcp add" && mcbServerName() & tEnv && "-- node" && quote & mcbServerPath() & quote
end mcbCodexCommand

-- The command that adds it to Gemini CLI, for every folder (--scope user)
private function mcbGeminiCommand
   local tEnv
   if mcbBridgeFile() is not empty then
      put " -e" && quote & "OXT_MCP_BRIDGE_FILE=" & mcbBridgeFile() & quote into tEnv
   end if
   return "gemini mcp add --scope user" & tEnv && mcbServerName() && "node" && quote & mcbServerPath() & quote
end mcbGeminiCommand

-- A whole MCP settings file with the server's entry (mcbDesktopConfig) in
-- its "mcpServers" list, as Cursor, Windsurf, LM Studio and others read it
private function mcbMcpJson
   local tEntry, tLine, tJson
   put mcbDesktopConfig() into tEntry
   repeat for each line tLine in tEntry
      put "    " & tLine & return after tJson
   end repeat
   return "{" & return & "  " & quote & "mcpServers" & quote & ": {" & return & tJson & "  }" & return & "}"
end mcbMcpJson

private function mcbDesktopConfig
   local tPath, tFile, tEnv, tNode
   put mcbServerPath() into tPath
   replace backslash with backslash & backslash in tPath
   replace quote with backslash & quote in tPath
   -- node by the name the system finds it by, or by its full path where
   -- it does not (mcbNodePath); "node" too when none was found
   put mcbNodePath() into tNode
   if tNode is empty then
      put "node" into tNode
   end if
   replace backslash with backslash & backslash in tNode
   replace quote with backslash & quote in tNode
   put mcbBridgeFile() into tFile
   if tFile is not empty then
      replace backslash with backslash & backslash in tFile
      replace quote with backslash & quote in tFile
      put "," & return & "  " & quote & "env" & quote & ": {" & quote & "OXT_MCP_BRIDGE_FILE" & quote & ": " & quote & tFile & quote & "}" into tEnv
   end if
   return quote & mcbServerName() & quote & ": {" & return & \
         "  " & quote & "command" & quote & ": " & quote & tNode & quote & "," & return & \
         "  " & quote & "args" & quote & ": [" & quote & tPath & quote & "]" & tEnv & return & "}"
end mcbDesktopConfig

-- A Claude desktop extension (.mcpb): a zip of the manifest, the server
-- and the bridge's picture when it has one (mcbZipExtension), which
-- Claude's app installs and runs with its own Node.js
private command mcbSaveDesktopExtension
   local tFile, tArchive, tProblem, tManifest
   ask file "Save the Claude desktop extension as:" with (mcbHostName() & ".mcpb")
   if it is empty then
      exit mcbSaveDesktopExtension
   end if
   put it into tFile
   if not (tFile ends with ".mcpb") then
      put ".mcpb" after tFile
   end if
   if there is a file tFile then
      delete file tFile
   end if
   put mcbDesktopManifest() into tManifest
   if tManifest["problem"] is not empty then
      answer error "The extension could not be saved:" && tManifest["problem"] titled kTitle
      exit mcbSaveDesktopExtension
   end if
   put mcbZipExtension(tFile, tManifest["file"], mcbPluginFolder() & "/mcp/server.js", mcbPluginFolder() & "/mcp/icon.png") into tProblem
   if tManifest["temporary"] then
      delete file tManifest["file"]
   end if
   if tProblem is not empty then
      answer error "The extension could not be saved:" && tProblem & return & return & \
            "Add to Claude Desktop sets Claude up another way." titled kTitle
      exit mcbSaveDesktopExtension
   end if
   answer information "Saved" && mcbNativePath(tFile) & "." & return & return & \
         "In the Claude desktop app, choose Settings > Extensions > Advanced settings > Install Extension..., choose this file, and turn the extension on. (Opening the file itself works only where the system knows it is Claude's.)" titled kTitle
end mcbSaveDesktopExtension

-- Writes the desktop extension pArchive (a zip, as an .mcpb file is): the
-- manifest pManifest as manifest.json, the server pServer as server.js,
-- and the picture pIcon as icon.png when there is such a file, for the
-- manifest that names one (a bridge without the file makes the extension
-- as it did). Empty, or why it could not. Apart from the windows around
-- it, so that it can be tested.
function mcbZipExtension pArchive, pManifest, pServer, pIcon
   local tProblem, tError
   try
      revZipOpenArchive pArchive, "write"
      put the result into tProblem
      if tProblem is empty then
         revZipAddItemWithFile pArchive, "manifest.json", pManifest
         put the result into tProblem
      end if
      if tProblem is empty then
         revZipAddItemWithFile pArchive, "server.js", pServer
         put the result into tProblem
      end if
      if tProblem is empty and pIcon is not empty and there is a file pIcon then
         revZipAddItemWithFile pArchive, "icon.png", pIcon
         put the result into tProblem
      end if
      revZipCloseArchive pArchive
      if tProblem is empty then
         put the result into tProblem
      end if
   catch tError
      put "the zip library is not available (" & line 1 of tError & ")" into tProblem
   end try
   return tProblem
end mcbZipExtension

-- The manifest.json the desktop extension takes: the bridge's own
-- (mcp/manifest.json); or, in a package for another xTalk's IDE, a copy in
-- the temporary folder with that IDE's server name, its name to show, and
-- the bridge file its server reads (mcbServerName, mcbBridgeFile). An array
-- with "file" and "temporary" (true for the copy), or "problem".
private function mcbDesktopManifest
   local tResult, tText, tFile, tCopy, tOld
   put mcbPluginFolder() & "/mcp/manifest.json" into tResult["file"]
   put false into tResult["temporary"]
   put mcbBridgeFile() into tFile
   if tFile is empty then
      return tResult
   end if
   put textDecode(url ("binfile:" & tResult["file"]), "UTF-8") into tText
   -- "name" of the server, not of a tool, and only as written
   set the caseSensitive to true
   replace backslash with backslash & backslash in tFile
   replace quote with backslash & quote in tFile
   repeat for each item tOld in "name,display_name,args"
      if not (tText contains mcbManifestLine(tOld)) then
         put "its manifest has no" && mcbManifestLine(tOld) into tResult["problem"]
         return tResult
      end if
   end repeat
   replace mcbManifestLine("name") with quote & "name" & quote & ": " & quote & mcbServerName() & quote in tText
   replace mcbManifestLine("display_name") with quote & "display_name" & quote & ": " & quote & mcbHostName() & quote in tText
   replace mcbManifestLine("args") with mcbManifestLine("args") & "," & return & \
         "      " & quote & "env" & quote & ": {" & quote & "OXT_MCP_BRIDGE_FILE" & quote & ": " & quote & tFile & quote & "}" in tText
   put specialFolderPath("temporary") & "/mcpbridge-manifest-" & the milliseconds & ".json" into tCopy
   put textEncode(tText, "UTF-8") into url ("binfile:" & tCopy)
   if the result is not empty then
      put "the manifest could not be written to" && tCopy && "(" & the result & ")" into tResult["problem"]
      return tResult
   end if
   put tCopy into tResult["file"]
   put true into tResult["temporary"]
   return tResult
end mcbDesktopManifest

-- A line of mcp/manifest.json as the bridge's own reads, which a package
-- for another xTalk's IDE changes (mcbDesktopManifest;
-- tools/ci/tests/test_plugin_packages.py checks the manifest has them)
private function mcbManifestLine pKey
   switch pKey
      case "name"
         return quote & "name" & quote & ": " & quote & kServerName & quote
      case "display_name"
         return quote & "display_name" & quote & ": " & quote & "OXT-Beyond" & quote
      case "args"
         return quote & "args" & quote & ": [" & quote & "${__dirname}/server.js" & quote & "]"
   end switch
   return empty
end mcbManifestLine

--------------------------------------------------------------------------------
-- The web IDE

-- True in the web IDE (the engine built for the web)
private function mcbOnWeb
   return the platform is "HTML5"
end mcbOnWeb

private function mcbWebIsEnabled
   return revIDEGetPreference(kPrefWebEnabled) is true
end mcbWebIsEnabled

on mcbWebAutoStart
   if not mcbWebIsEnabled() or sWebOn is true then
      exit mcbWebAutoStart
   end if
   put mcbWebStart() into sStartProblem
end mcbWebAutoStart

command mcbWebMenuPick
   local tProblem, tText, tReadButton, tOlder
   if sWebOn is not true then
      answer question "The xTalk MCP Bridge lets Claude, in the Claude desktop app or in Claude Code on this computer, work on the stacks you have open in this web IDE: read them, build cards, controls, scripts and new stacks, and try code. It uses your own Claude plan (Free, Pro, Max, Team or Enterprise): you sign in to Claude's app as usual, and this IDE needs no API key." & return & return & \
            "Connecting links this page to Claude's app on your computer, directly: nothing goes through a server of ours. Your browser may ask whether this page may reach apps on this device; allow it. Then you add the web IDE to Claude once (the next window shows how)." & return & return & \
            "Claude's app asks you before it uses each tool. Here you are asked before any code Claude sends runs (you see the code), and before a stack is saved; everything else Claude changes can be undone from this menu item." \
            with "Cancel" or "Connect" titled kTitle
      if it is not "Connect" then
         exit mcbWebMenuPick
      end if
      put mcbWebStart() into tProblem
      if tProblem is not empty then
         answer error "The bridge could not start:" && tProblem titled kTitle
         exit mcbWebMenuPick
      end if
      revIDESetPreference kPrefWebEnabled, true
      mcbWebSetupDialog
      exit mcbWebMenuPick
   end if
   if sWebState is "connected" then
      put "The xTalk MCP Bridge is on, and Claude's app is connected to this page." into tText
      -- The server Claude's app runs for this page is a file downloaded
      -- once: said when it is older than the one this page gives now, with
      -- a button that downloads that one
      put mcbWebOlderServerText(mcbWebRunningVersion(), mcbWebOfferedVersion()) into tOlder
      if tOlder is not empty then
         put return & return & tOlder after tText
      end if
   else if sWebState is "refused" then
      put "The xTalk MCP Bridge is on, but what answers on port" && mcbWebPort() && "of this computer did not prove that Claude was set up from this page, so this page takes nothing from it. Set Claude up again (Claude Setup...), and use the extension or the command it gives now: it holds this page's key." into tText
   else if sWebState is "insecure" then
      put "The xTalk MCP Bridge is on, but this page cannot connect: the browser gives the cryptography the link needs only to a page over https, or on this computer (localhost)." into tText
   else
      put "The xTalk MCP Bridge is on, and waiting for Claude's app: open the Claude desktop app, or start Claude Code, with the OXT-Beyond web IDE set up in it (Claude Setup... shows how). This page connects to it as soon as it is there." into tText
   end if
   put return & return & "Undo Last Change takes back the newest change Claude made to a stack, or the newest run of its code on one." after tText
   -- Read Only and the tools turned off, as the desktop's menu has them
   put mcbSwitchesText() after tText
   put mcbReadOnlyButton() into tReadButton
   if tOlder is empty then
      answer information tText with "Disconnect" or "Undo Last Change" or tReadButton or "Tools..." or "Claude Setup..." or "Close" titled kTitle
   else
      -- (answer takes seven buttons at most, which this is)
      answer information tText with "Disconnect" or "Undo Last Change" or tReadButton or "Tools..." or "Claude Setup..." or "Download Desktop Extension" or "Close" titled kTitle
   end if
   switch it
      case "Read Only"
         mcbReadOnlyOn
         break
      case "Allow Changes"
         mcbReadOnlyOff
         break
      case "Tools..."
         mcbToolsDialog
         break
      case "Disconnect"
         answer question "Disconnect Claude from this page? What it changed can no longer be undone from here (it stays as it is). You can connect again from Development > Plugins." \
               with "Cancel" or "Disconnect" titled kTitle
         if it is "Disconnect" then
            revIDESetPreference kPrefWebEnabled, false
            mcbWebStop
         end if
         break
      case "Undo Last Change"
         mcbUndoLastChange
         break
      case "Claude Setup..."
         mcbWebSetupDialog
         break
      case "Download Desktop Extension"
         mcbWebDownloadExtension
         break
   end switch
end mcbWebMenuPick

-- What the MCP server Claude's app runs for this page said of its own
-- version when it said hello (the bridge's mcbLinkServerVersion): empty
-- until it has, and for a server from before 0.4.0, which says none
private function mcbWebRunningVersion
   local tVersion, tError
   try
      put mcbLinkServerVersion() into tVersion
   catch tError
      put empty into tVersion
   end try
   return tVersion
end mcbWebRunningVersion

-- The version of the MCP server this page gives for download: what the
-- mcp/server.js beside this script calls its own (its SERVER_BASE_VERSION,
-- which is the version of mcp/manifest.json too). That file is the server
-- Download Server gives and the one in the desktop extension. Empty when
-- it cannot be read there.
function mcbWebOfferedVersion
   local tText, tVersion
   put textDecode(url ("binfile:" & mcbPluginFolder() & "/mcp/server.js"), "UTF-8") into tText
   if matchText(tText, "SERVER_BASE_VERSION = '([0-9][0-9.]*)'", tVersion) then
      return tVersion
   end if
   return empty
end mcbWebOfferedVersion

-- What the web IDE's menu says when the MCP server Claude's app runs for
-- this page is older than the one the page gives for download, or empty
-- when it is not, or when that cannot be told. pRunning is the version
-- that server said it is ("0.4.0+1a2b3c4d"), pOffered the page's own
-- (mcbWebOfferedVersion). That server is a file the user downloaded once,
-- and nothing brings it up to date, so an update of the web IDE left
-- Claude with the tools of the day it was downloaded. One line, since the
-- menu says much already. Apart from the menu, so that it can be tested.
function mcbWebOlderServerText pRunning, pOffered
   if not mcbVersionIsOlder(pRunning, pOffered) then
      return empty
   end if
   return "Claude's app runs an older copy of what you downloaded from this page (" & mcbVersionNumbers(pRunning) & "; the page now gives " & mcbVersionNumbers(pOffered) & \
         "), and nothing updates it. Press Download Desktop Extension and install the file in Claude in place of the old one; " & \
         "for Claude Code, Claude Setup... has Download Server."
end mcbWebOlderServerText

-- The numbers a version begins with ("0.4.0" of "0.4.0+1a2b3c4d"), or
-- empty when it begins with none
private function mcbVersionNumbers pVersion
   local tNumbers
   if matchText(pVersion, "^([0-9]+(?:\.[0-9]+)*)", tNumbers) then
      return tNumbers
   end if
   return empty
end mcbVersionNumbers

-- True when the version pA is older than pB by the numbers they begin
-- with, part by part (0.9 is older than 0.10, and 0.4 is 0.4.0); false
-- when it is the same or newer, and when either has no numbers
private function mcbVersionIsOlder pA, pB
   local tA, tB, tIndex
   put mcbVersionNumbers(pA) into tA
   put mcbVersionNumbers(pB) into tB
   if tA is empty or tB is empty then
      return false
   end if
   set the itemDelimiter to "."
   repeat with tIndex = 1 to max(the number of items of tA, the number of items of tB)
      -- (a part one of them lacks counts as 0)
      if (item tIndex of tA) + 0 < (item tIndex of tB) + 0 then
         return true
      end if
      if (item tIndex of tA) + 0 > (item tIndex of tB) + 0 then
         return false
      end if
   end repeat
   return false
end mcbVersionIsOlder

-- The key this page shares with the MCP server (64 hexadecimal digits),
-- made the first time from the browser's random numbers and kept with the
-- preferences, so that the setup given once stays good
private function mcbWebKey
   local tKey
   put revIDEGetPreference(kPrefWebKey) into tKey
   if length(tKey) is 64 and matchText(tKey, "^[0-9a-f]+$") then
      return tKey
   end if
   do "(function () { var b = crypto.getRandomValues(new Uint8Array(32)), s = ''; " & \
         "for (var i = 0; i < b.length; i++) { s += (b[i] + 256).toString(16).slice(1); } return s; })()" as "JavaScript"
   put the result into tKey
   if length(tKey) is not 64 or not matchText(tKey, "^[0-9a-f]+$") then
      throw "the browser gave no random numbers for the bridge's key"
   end if
   revIDESetPreference kPrefWebKey, tKey
   return tKey
end mcbWebKey

-- The port of this computer the MCP server listens on for this page
private function mcbWebPort
   local tPort
   put revIDEGetPreference(kPrefWebPort) into tPort
   if tPort is an integer and tPort >= 1024 and tPort <= 65535 then
      return tPort
   end if
   return kWebPort
end mcbWebPort

-- Readies the tools without a socket, puts the link into the page and
-- starts reading its queue; empty, or why it could not
private function mcbWebStart
   local tFolder, tScript, tKey, tError
   if sWebOn is true then
      return empty
   end if
   put mcbPluginFolder() into tFolder
   try
      if there is not a stack kTools then
         get the short name of stack (tFolder & "/mcpbridge-tools.livecodescript")
      end if
      if not mcbToolsInUse() then
         start using stack kTools
      end if
      set the _ideoverride of stack kTools to true
      -- (Read Only and the tools turned off, as mcbStart gives them)
      mcbApplySwitches
      get mcbLinkStart(mcbAssistantFolder(), the long id of me)
      put textDecode(url ("binfile:" & tFolder & "/mcp/web-link.js"), "UTF-8") into tScript
      if tScript is empty then
         throw "the bridge's file mcp/web-link.js is missing"
      end if
      put mcbWebKey() into tKey
      do tScript as "JavaScript"
      do "window.oxtMcpLink.start(" & mcbWebPort() & "," & mcbJsString(tKey) & ")" as "JavaScript"
   catch tError
      mcbWebStop
      return line 1 of tError
   end try
   put true into sWebOn
   put empty into sWebGeneration
   put "connecting" into sWebState
   add 1 to sWebRun
   send "mcbWebPoll" && sWebRun to me in kWebPollMilliseconds milliseconds
   return empty
end mcbWebStart

private command mcbWebStop
   local tError
   put false into sWebOn
   add 1 to sWebRun
   put empty into sWebState
   put empty into sWebGeneration
   try
      do "if (window.oxtMcpLink) { window.oxtMcpLink.stop(); }" as "JavaScript"
   catch tError
   end try
   if mcbToolsInUse() then
      try
         mcbLinkStop
      catch tError
      end try
      stop using stack kTools
   end if
   put empty into sStartProblem
end mcbWebStop

-- Reads the page's link (mcp/web-link.js): its state, and the oldest
-- request queued, which goes to the tools, its answer back to the page.
-- The next read is set before a request is handled, so that while a tool
-- asks the user, a lost connection is still noticed (mcbLinkLost: a yes
-- given after it does nothing) and a second request is told the bridge is
-- busy, as on the desktop.
on mcbWebPoll pRun
   local tText, tGeneration, tLine, tReply, tError
   if sWebOn is not true or pRun is not sWebRun then
      exit mcbWebPoll
   end if
   try
      do "window.oxtMcpLink ? window.oxtMcpLink.poll() : ''" as "JavaScript"
      put the result into tText
   catch tError
      put empty into tText
   end try
   set the itemDelimiter to tab
   put item 1 of line 1 of tText into sWebState
   put item 2 of line 1 of tText into tGeneration
   if tGeneration is an integer then
      if sWebGeneration is an integer and tGeneration is not sWebGeneration then
         mcbLinkLost
      end if
      put tGeneration into sWebGeneration
   end if
   put line 2 to -1 of tText into tLine
   if tLine is empty then
      send "mcbWebPoll" && pRun to me in kWebPollMilliseconds milliseconds
      exit mcbWebPoll
   end if
   send "mcbWebPoll" && pRun to me in 0 milliseconds
   put item 1 of tLine into tGeneration
   delete item 1 of tLine
   try
      put mcbLinkHandle(tLine) into tReply
   catch tError
      put "{" & quote & "id" & quote & ":null," & quote & "ok" & quote & ":false," & quote & "error" & quote & ":" & \
            quote & "The bridge failed." & quote & "}" into tReply
   end try
   if sWebOn is true and pRun is sWebRun and tGeneration is an integer then
      try
         do "window.oxtMcpLink.reply(" & tGeneration & "," & mcbJsString(tReply) & ")" as "JavaScript"
      catch tError
      end try
   end if
end mcbWebPoll

-- pText as a JavaScript string, with its quotes. The answers are JSON,
-- whose own strings have no line breaks or other control characters left
-- in them; these are escaped anyway.
private function mcbJsString pText
   replace backslash with backslash & backslash in pText
   replace quote with backslash & quote in pText
   replace numToChar(10) with backslash & "n" in pText
   replace numToChar(13) with backslash & "r" in pText
   replace numToCodepoint(8232) with backslash & "u2028" in pText
   replace numToCodepoint(8233) with backslash & "u2029" in pText
   return quote & pText & quote
end mcbJsString

-- Setting Claude up for the web IDE: the MCP server runs on the user's
-- computer, started by Claude's app, with --web
private command mcbWebSetupDialog
   local tText
   put "Add the web IDE to Claude once, on this computer, in the app you use:" & return & return & \
         "Claude desktop app: press Download Desktop Extension, then in Claude choose Settings > Extensions > Advanced settings > Install Extension... and choose the file you downloaded. Claude's app runs it with its own Node.js; you install nothing else." & return & return & \
         "Claude Code: press Download Server, then Copy Claude Code Command, and paste the command into a terminal. It runs the server from your Downloads folder (change the path in it if you saved the file somewhere else), and needs Node.js 16 or later." & return & return & \
         "Both hold a key that only this browser has, so that this page connects to that server and nothing else: keep them to yourself, and set Claude up again if you use the web IDE from another browser." & return & return & \
         "Then keep Claude's app open with this page open, sign in to Claude with your own account, as usual, and ask it to work on your stack." into tText
   answer information tText with "Download Desktop Extension" or "Download Server" or "Copy Claude Code Command" or "Close" titled kTitle
   switch it
      case "Download Desktop Extension"
         mcbWebDownloadExtension
         break
      case "Download Server"
         mcbWebDownload mcbPluginFolder() & "/mcp/server.js", kWebServerFile
         break
      case "Copy Claude Code Command"
         set the clipboardData["text"] to mcbWebClaudeCodeCommand()
         answer information "The command is on the clipboard: paste it into a terminal, then start Claude Code (claude) and ask it to work on your stack. It reads:" & return & return & mcbWebClaudeCodeCommand() titled kTitle
         break
   end switch
end mcbWebSetupDialog

-- The command that adds the web IDE's server to Claude Code, run from the
-- Downloads folder of the computer the browser runs on
private function mcbWebClaudeCodeCommand
   local tPlatform, tPath, tError
   try
      do "navigator.platform" as "JavaScript"
      put the result into tPlatform
   catch tError
      put empty into tPlatform
   end try
   if tPlatform begins with "Win" then
      put "$env:USERPROFILE\Downloads\" & kWebServerFile into tPath
   else
      put "$HOME/Downloads/" & kWebServerFile into tPath
   end if
   -- The name before the options: --env takes several values, and would
   -- take the name as one
   return "claude mcp add" && kWebServerName && "--scope user --env OXT_MCP_WEB_KEY=" & mcbWebKey() && \
         "--env OXT_MCP_WEB_PORT=" & mcbWebPort() && "-- node" && quote & tPath & quote && "--web"
end mcbWebClaudeCodeCommand

-- Gives the user a copy of pFile, named pName, as a download: a file
-- written into the downloads folder goes to the user (revWebIDELibrary)
private command mcbWebDownload pFile, pName
   local tDownloads, tData
   put specialFolderPath("downloads") into tDownloads
   if tDownloads is empty then
      put "/downloads" into tDownloads
   end if
   if there is not a folder tDownloads then
      create folder tDownloads
   end if
   put url ("binfile:" & pFile) into tData
   if tData is empty then
      answer error "The file could not be downloaded: " & pFile & " is missing." titled kTitle
      exit mcbWebDownload
   end if
   put tData into url ("binfile:" & tDownloads & slash & pName)
   if the result is not empty then
      answer error "The file could not be downloaded:" && the result titled kTitle
   end if
end mcbWebDownload

-- The web IDE's desktop extension (.mcpb): the bridge's manifest with the
-- web server's name, --web, and this page's key and port, and the server
private command mcbWebDownloadExtension
   local tText, tTemp, tManifest, tArchive, tProblem
   put textDecode(url ("binfile:" & mcbPluginFolder() & "/mcp/manifest.json"), "UTF-8") into tText
   set the caseSensitive to true
   repeat for each item tProblem in "name,display_name,args"
      if not (tText contains mcbManifestLine(tProblem)) then
         answer error "The extension could not be made: its manifest has no" && mcbManifestLine(tProblem) titled kTitle
         exit mcbWebDownloadExtension
      end if
   end repeat
   put empty into tProblem
   replace mcbManifestLine("name") with quote & "name" & quote & ": " & quote & kWebServerName & quote in tText
   replace mcbManifestLine("display_name") with quote & "display_name" & quote & ": " & quote & mcbHostName() & " (web IDE)" & quote in tText
   replace mcbManifestLine("args") with quote & "args" & quote & ": [" & quote & "${__dirname}/server.js" & quote & ", " & quote & "--web" & quote & "]," & \
         return & "      " & quote & "env" & quote & ": {" & quote & "OXT_MCP_WEB_KEY" & quote & ": " & quote & mcbWebKey() & quote & ", " & \
         quote & "OXT_MCP_WEB_PORT" & quote & ": " & quote & mcbWebPort() & quote & "}" in tText
   put specialFolderPath("temporary") into tTemp
   if tTemp is empty or there is not a folder tTemp then
      put "/tmp" into tTemp
      if there is not a folder tTemp then
         create folder tTemp
      end if
   end if
   put tTemp & "/mcpbridge-web-manifest-" & the milliseconds & ".json" into tManifest
   put tTemp & "/mcpbridge-web-" & the milliseconds & ".mcpb" into tArchive
   put textEncode(tText, "UTF-8") into url ("binfile:" & tManifest)
   put mcbZipExtension(tArchive, tManifest, mcbPluginFolder() & "/mcp/server.js", mcbPluginFolder() & "/mcp/icon.png") into tProblem
   if there is a file tManifest then
      delete file tManifest
   end if
   if tProblem is not empty then
      answer error "The extension could not be made:" && tProblem titled kTitle
      exit mcbWebDownloadExtension
   end if
   mcbWebDownload tArchive, mcbHostName() & " web IDE.mcpb"
   delete file tArchive
end mcbWebDownloadExtension

--------------------------------------------------------------------------------
-- What the bridge asks

-- Asks the user before what cannot be undone; true when they said yes.
-- pParts, when the bridge sends it, is pDetail in its parts (mcbAsk)
function mcbConfirm pTitle, pDetail, pYes, pParts
   local tSpec, tChoice
   -- OXT-Beyond: in the look of Learn (mcbKit). Code Claude sent is shown
   -- whole, in Learn's colours, on a code panel that scrolls when it is
   -- long, under what to heed about it
   put pTitle into tSpec["heading"]
   put "Claude is waiting for your answer" into tSpec["subheading"]
   put "bot" into tSpec["icon"]
   put "amber" into tSpec["tone"]
   if pParts is an array and pParts["code"] is not empty then
      put pParts["prose"] into tSpec["callout"]
      put "caution" into tSpec["calloutKind"]
      put pParts["code"] into tSpec["code"]
      put pParts["handlers"] into tSpec["moreCode"]
      put "With these handlers:" into tSpec["moreCodeLabel"]
   else
      put pDetail into tSpec["text"]
   end if
   put "Cancel" & return & pYes into tSpec["buttons"]
   put "Cancel" into tSpec["cancel"]
   -- Claude asks while the user is in Claude's app, and the question came
   -- up behind the Script Editor: it stays in front of every window while
   -- it is open (revKitDialog's "front")
   put true into tSpec["front"]
   if mcbKit(tSpec, tChoice) then
      return tChoice is pYes
   end if
   -- Code longer than answer shows whole (mcbShowsLongCode said it would be
   -- shown on the panel): not asked about, so nothing runs that the user
   -- could not read
   if pParts is an array and pParts["long"] is true then
      answer information "Claude asked to run code that is too long to show in this window, so it did not run." titled kTitle
      return false
   end if
   answer question pTitle & return & return & pDetail with "Cancel" or pYes titled kTitle
   return it is pYes
end mcbConfirm

-- True when mcbConfirm shows the code of a run whole, on the kit dialog's
-- panel that scrolls, and not with answer, which the bridge cuts: the
-- bridge then lets a run be longer
function mcbShowsLongCode
   if the optionKey is down or mcbOnWeb() then
      return false
   end if
   return there is a file (revIDESpecialFolderPath("Toolset") & "/palettes/kitdialog/revkitdialog.livecodescript")
end mcbShowsLongCode

-- Stops the script paused in the debugger as the Script Editor's Stop
-- does (its actionDebugStop puts the editor back to editing too); true
-- when it was stopped
function mcbStopDebugger
   local tEditor, tError
   try
      put revTopMostScriptEditor() into tEditor
      if tEditor is not empty and there is a tEditor then
         dispatch "actionDebugStop" to tEditor
         if it is "handled" then
            return true
         end if
      end if
      revDebuggerStop
      return true
   catch tError
      return false
   end try
end mcbStopDebugger

-- The stack of the script open in the Script Editor, or empty
-- The user said yes to a question after Claude's app stopped waiting for
-- the answer (mcbAsk): nothing was done
on mcbTooLate
   if not mcbKitSay("Nothing was done", "Claude stopped waiting for this answer, so nothing was done. Ask Claude again if you still want it.", "info", "sky") then
      answer information "Claude stopped waiting for this answer, so nothing was done. Ask Claude again if you still want it." titled kTitle
   end if
end mcbTooLate

-- How this IDE is started, as a line of the system's shell that does not
-- wait for it, for the bridge's restart_ide (whose script runs it once
-- this process has gone); empty when that cannot be said. The engine's own
-- file is the second part of the address (the computer's name, a colon,
-- the file). On Windows the line is cmd's start (a % of the path doubled,
-- as a .cmd file reads one); on a Mac the application's bundle is opened
-- as the Finder opens it; elsewhere the engine is run in the background.
function mcbRestartCommand
   local tEngine, tAt
   if mcbOnWeb() then
      return empty
   end if
   put the address into tEngine
   delete char 1 to offset(":", tEngine) of tEngine
   if tEngine is empty or there is not a file tEngine then
      return empty
   end if
   switch the platform
      case "Win32"
         replace slash with backslash in tEngine
         replace "%" with "%%" in tEngine
         if quote is in tEngine then
            return empty
         end if
         return "start" && quote & quote && quote & tEngine & quote
      case "MacOS"
         put offset(".app/Contents/MacOS/", tEngine) into tAt
         if tAt is 0 then
            return mcbShellQuoted(tEngine) && ">/dev/null 2>&1 &"
         end if
         return "open -n" && mcbShellQuoted(char 1 to tAt + 3 of tEngine)
   end switch
   return mcbShellQuoted(tEngine) && ">/dev/null 2>&1 &"
end mcbRestartCommand

-- pText as one word of sh: between apostrophes, an apostrophe of its own
-- written '\''
private function mcbShellQuoted pText
   replace "'" with "'\''" in pText
   return "'" & pText & "'"
end mcbShellQuoted

-- The bridge's restart_ide, allowed by the user: quits as File > Quit
-- does, so that the user is asked about stacks not saved and may cancel
on mcbQuitForRestart
   revIDEQuit
end mcbQuitForRestart

function mcbEditorStack
   local tEditor, tObject, tError
   try
      put revTopMostScriptEditor() into tEditor
      if tEditor is empty or there is not a tEditor then
         return empty
      end if
      dispatch "revSEGetCurrentObject" to tEditor
      put the result into tObject
      -- (the name of its stack may be one that the engine would run)
      if tObject is empty or not xtaIsPlainId(tObject) or there is not a tObject then
         return empty
      end if
      return revIDEStackOfObject(tObject)
   catch tError
      return empty
   end try
end mcbEditorStack

-- The script open in the topmost Script Editor: an array with "object"
-- (its long id), "line" (the line the caret was last on, or empty) and
-- "unapplied" (true when the editor holds changes not yet applied), or
-- empty when no script is open
function mcbEditorContext
   local tEditor, tObject, tContext, tLine, tError
   try
      put revTopMostScriptEditor() into tEditor
      if tEditor is empty or there is not a tEditor then
         return empty
      end if
      dispatch "revSEGetCurrentObject" to tEditor
      put the result into tObject
      if tObject is empty or not xtaIsPlainId(tObject) or there is not a tObject then
         return empty
      end if
      put the long id of tObject into tContext["object"]
      dispatch function "revSEGetLastSelectedLine" to tEditor
      put the result into tContext["line"]
      -- The objects whose scripts the user changed and has not applied
      put false into tContext["unapplied"]
      dispatch "revSEGetModifiedObjects" to tEditor
      repeat for each line tLine in the result
         if xtaIsPlainId(tLine) and there is a tLine then
            if the long id of tLine is tContext["object"] then
               put true into tContext["unapplied"]
            end if
         end if
      end repeat
   catch tError
      return empty
   end try
   return tContext
end mcbEditorContext

--------------------------------------------------------------------------------
-- In another xTalk's IDE

-- Loads the package's compatibility stack (mcpbridge-compat.livecodescript),
-- when this copy of the plugin has one, and starts it; it does nothing on
-- an IDE whose menu bar and Script Editor know the plugin already
private command mcbStartCompat
   local tFile, tError
   put mcbPluginFolder() & "/mcpbridge-compat.livecodescript" into tFile
   if there is not a file tFile then
      exit mcbStartCompat
   end if
   try
      if there is not a stack kCompat then
         get the short name of stack tFile
      end if
      if not (the long id of stack kCompat is among the lines of mcbCompatInUse()) then
         start using stack kCompat
      end if
      set the _ideoverride of stack kCompat to true
      dispatch "xtpcStart" to stack kCompat
      -- A copy of the MCP server that Claude was given before an upgrade
      -- is brought up to this version's
      dispatch function "xtpcStableCopy" to stack kCompat with mcbPluginFolder() & "/mcp/server.js", kStableServerFile, true
   catch tError
   end try
end mcbStartCompat

private command mcbStopCompat
   local tError
   if there is not a stack kCompat then
      exit mcbStopCompat
   end if
   try
      dispatch "xtpcStop" to stack kCompat
      if the long id of stack kCompat is among the lines of mcbCompatInUse() then
         stop using stack kCompat
      end if
      delete stack kCompat
   catch tError
   end try
end mcbStopCompat

private function mcbCompatInUse
   local tList, tName
   repeat for each line tName in the stacksInUse
      if there is a stack tName then
         put the long id of stack tName & return after tList
      end if
   end repeat
   return tList
end mcbCompatInUse

-- The IDE's name, where the user or the model reads it: "OXT-Beyond", or,
-- in a package of the plugin installed in another xTalk's IDE, the name
-- its compatibility stack gives (tools/plugins/plugin-compat.livecodescript.in)
private function mcbHostName
   local tStack, tName
   repeat for each item tStack in "org.openxtalk.plugin.xtalkassistant-compat,org.openxtalk.plugin.mcpbridge-compat"
      if there is a stack tStack then
         dispatch function "xtpcHostName" to stack tStack
         put the result into tName
         if it is "handled" and tName is not empty then
            return tName
         end if
      end if
   end repeat
   return "OXT-Beyond"
end mcbHostName
