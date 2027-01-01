script "xTalk Suite Showcase"
-- xTalk Suite Showcase: every extension of the xTalk Suite that runs in a
-- browser, each with something to play with and the lines of xTalk that
-- do it. One stack for a phone, a tablet and a desktop, with the Mobile
-- Web library. Built by tools/web-player/suite-showcase.livecodescript in
-- OXT-Beyond's repository; to make your own, save a copy and change it.
--
-- How it is made. One card. The list of extensions (group "List") is the
-- whole screen on a phone and a sidebar on a tablet or a desktop; the
-- demo (group "Demo") is a pane beside it, or a sheet over it on a phone.
-- Their places are rules in their mwLayout custom properties, which the
-- library follows; what is inside the demo's pane is placed by ssLayoutPane.
--
-- A demo is a handful of handlers named after it: ssOpen_<demo> makes
-- what it shows in group "Stage", ssAct_<demo> answers its buttons,
-- ssPress_<demo> and ssRelease_<demo> a click or a tap on the stage,
-- ssTick_<demo> draws a frame (for the demos that move), ssInput_<demo>
-- follows what is typed, and ssClose_<demo> lets go of what it opened.
-- ssInfo says what each demo is.
--
-- The same stack runs on a desktop where the extensions are installed.
-- Where one is missing, its demo says so and the others go on.

constant kDemos = "box2d,box3d,render3d,audio,midi,gamepad,datachannel,sodium,coin,barcode,webp,xlsx,spell"
-- the demos that keep what they have while the stage is made again
constant kKeepsState = "audio,midi,gamepad,datachannel,sodium,coin,barcode,webp,xlsx,spell"
constant kMaxBodies = 36
constant kPi = 3.14159265358979

-- whether the Mobile Web library is there; the look ("light" or "dark");
-- the demo open (empty for none: the list, on a phone); whether its code
-- is shown over the stage (a phone, a tablet); the frame timer's message
-- id; and the frames drawn and when the count began, for the frame rate
local sLibrary, sLook, sDemo, sCodeShown, sTickId, sFrames, sFramesSince, sFps
-- each demo's own state
local sB2, sB3, sR3, sAu, sMidi, sGp, sDc, sSx, sCx, sBc, sWp, sXl, sSp

on preOpenStack
   put empty into sDemo
   put false into sCodeShown
   put true into sLibrary
   try
      mwStart the short name of me, "swipe"
      put mwAppearance() into sLook
      mwResponsive the short name of me
   catch tError
      put false into sLibrary
   end try
   if sLook is empty then
      put "dark" into sLook
   end if
   if "Cousine" is among the lines of the fontNames then
      set the textFont of field "Code" of me to "Cousine"
   end if
   ssTheme sLook
   -- beside the list there is always a demo; on a phone the list is first
   if ssClass() is not "phone" then
      ssOpenDemo item 1 of kDemos
   else
      ssAfterLayout
   end if
   pass preOpenStack
end preOpenStack

on closeStack
   ssCloseDemo
   if sLibrary then
      mwResponsive the short name of me, false
      mwStop
   end if
   pass closeStack
end closeStack

on resizeStack
   local tWas
   put ssStageRect() into tWas
   if sLibrary then
      mwApplyLayout the short name of me
   end if
   ssAfterLayout
   -- a demo draws for the stage's size: made again for a new one
   if sDemo is not empty and ssStageRect() is not tWas then
      ssRestage
   end if
   pass resizeStack
end resizeStack

on layoutChanged pClass, pOrientation
   -- beside the list there is always a demo
   if pClass is not "phone" and sDemo is empty then
      ssOpenDemo item 1 of kDemos
   else
      ssAfterLayout
   end if
   pass layoutChanged
end layoutChanged

on systemAppearanceChanged
   if sLibrary then
      ssTheme mwAppearance()
   end if
   pass systemAppearanceChanged
end systemAppearanceChanged

-- "phone", "tablet" or "desktop"
function ssClass
   if sLibrary then
      return mwLayoutClass(the short name of me)
   end if
   return "desktop"
end ssClass

private function ssOnWeb
   return the platform is "HTML5"
end ssOnWeb

-- ---------------------------------------------------------------------
-- What each demo is: name|what it is, in a word or two|colour|two
-- letters|its buttons|the hint of its input (empty for no input)|
-- whether it moves|a sentence about it
function ssInfo pDemo
   switch pDemo
      case "box2d"
         return "Box2Dxt|2D physics|#F97316|2D|Add five,Shake,Flip,Clear||true|Rigid bodies in two dimensions, on Box2D v3: every shape here is a body the library moves and a graphic the script puts where it is"
      case "box3d"
         return "Box3Dxt|3D physics|#EF4444|3D|Throw a ball,Rebuild,Orbit: on||true|Rigid bodies in three dimensions, on Box3D, with a small renderer of its own that draws the world into an image"
      case "render3d"
         return "Render3Dxt|A 3D renderer|#A855F7|R3|Draw: cpu,Shadows: off,Bloom: off,Spin: on||true|The suite's own 3D renderer: meshes, textures, lights and shadows drawn into an image, on the graphics card where there is one"
      case "audio"
         return "AudioXT|Sound, mixed live|#14B8A6|Au|Wave: sine,Chord,Noise,Arpeggio||true|Any number of sounds mixed at once, on miniaudio: tones, noise, files and 3D sound, and a look at what is playing"
      case "midi"
         return "MidiXT|MIDI devices|#0EA5E9|Mi|Connect,Chord,Notes off||true|Notes sent to and heard from MIDI instruments. In a browser it goes through Web MIDI, where the browser has it"
      case "gamepad"
         return "GamepadXT|Game controllers|#22C55E|Gp|Virtual pad,Rumble,Unplug||true|Game controllers of every make read the same way, on SDL 3: sticks, buttons and rumble"
      case "datachannel"
         return "DataChannelXT|Peer-to-peer data|#3B82F6|Dc|Connect,Send,Ping,Hang up|A message for the other peer|true|Messages straight from one computer to another over WebRTC data channels, with no server in between once they are joined"
      case "sodium"
         return "SodiumXT|Encryption|#EAB308|Na|Encrypt,Decrypt,Sign,Tamper|Type a secret message|false|Modern cryptography on libsodium: fingerprints, sealed boxes and signatures, in a call each"
      case "coin"
         return "CoinXT|Wallet keys|#F59E0B|Cx|New wallet,Next address,Sign|A message to sign|false|The words, keys and addresses of Bitcoin and Ethereum wallets, on trezor-crypto and libsecp256k1"
      case "barcode"
         return "BarcodeXT|Barcodes|#64748B|Bc|QR Code,Data Matrix,Code 128,Aztec|Text for the barcode|false|QR codes and barcodes of many kinds made from text, and read out of pictures, on zxing-cpp"
      case "webp"
         return "WebPXT|WebP pictures|#EC4899|Wp|Quality -,Quality +,Lossless,Download||false|WebP pictures written and read, lossy and lossless, still and animated, on libwebp"
      case "xlsx"
         return "XlsXT|Excel files|#16A34A|Xl|Make .xlsx,Add a row,Download||false|Excel workbooks written with formats, formulas and charts, and read back, on libxlsxwriter and Expat"
      case "spell"
         return "SpellXT|Spell checking|#6366F1|Sp|Correct,Learn,Start over|Something to check|false|Misspelled words found as they are typed, and what each may have been, on Hunspell, the checker of LibreOffice and Firefox"
   end switch
   return empty
end ssInfo

private function ssInfoItem pDemo, pItem
   local tInfo
   put ssInfo(pDemo) into tInfo
   set the itemDelimiter to "|"
   return item pItem of tInfo
end ssInfoItem

-- The lines of xTalk behind a demo, for its Code panel
function ssCode pDemo
   switch pDemo
      case "box2d"
         return "-- a world, and a ball in it" & return & \
               "put b2NewWorld(0, -10, true, true) into tWorld" & return & \
               "put b2NewDynamicBody(tWorld, 3, 8) into tBall" & return & \
               "get b2AddCircle(tBall, 0, 0, 0.5, 1, 0.4, 0.3)" & return & return & \
               "-- each frame: step, then read where it is" & return & \
               "b2Step tWorld, 1/60, 4" & return & \
               "set the loc of graphic " & quote & "Ball" & quote & " to \" & return & \
               "      tLeft + b2BodyX(tBall) * tScale, \" & return & \
               "      tBottom - b2BodyY(tBall) * tScale"
      case "box3d"
         return "put b3WorldCreate(0, -10, 0, 1) into tWorld" & return & \
               "put b3BodyCreate(tWorld, 2, 0, 5, 0) into tBox" & return & \
               "put b3ShapeAddBox(tBox, 0.5, 0.5, 0.5, 1, 0.6, 0.1) into tShape" & return & \
               "b3ShapeSetColor tShape, 239, 68, 68" & return & return & \
               "-- each frame: step, draw, show" & return & \
               "b3WorldStep tWorld, 1/60, 4" & return & \
               "b3RenderSetCamera 9, 6, 9, 0, 1, 0, 50" & return & \
               "if b3RenderWorld(tWorld, 480, 360, 0) then" & return & \
               "   set the imageData of image " & quote & "View" & quote & " to b3RenderPixels()" & return & \
               "end if" & return & return & \
               "-- a click: the ray through that pixel" & return & \
               "put b3RenderRay(tX, tY) into tRay"
      case "render3d"
         return "put r3SceneCreate() into tScene" & return & \
               "put r3MeshSphere(0.8, 28, 18) into tMesh" & return & \
               "put r3MaterialCreate(168, 85, 247) into tPaint" & return & \
               "r3MaterialSetSpecular tPaint, 0.8, 50" & return & \
               "put r3NodeCreate(tScene, tMesh) into tNode" & return & \
               "r3NodeSetMaterial tNode, tPaint" & return & \
               "get r3LightCreateDirectional(tScene, -0.5, -1, -0.6, \" & return & \
               "      255, 246, 232, 0.7)" & return & \
               "r3SceneSetCamera tScene, 0, 3, 7, 0, 0.6, 0, 50" & return & return & \
               "-- on the graphics card where the browser has WebGL 2" & return & \
               "r3SceneSetRenderer tScene, " & quote & "gpu" & quote & return & \
               "set the imageData of image " & quote & "View" & quote & " to \" & return & \
               "      r3SceneRender(tScene, 640, 480)" & return & return & \
               "-- a click: which thing is under it" & return & \
               "put r3ScenePick(tScene, 640, 480, tX, tY) into tNode"
      case "audio"
         return "-- the sound device (after a click: a browser's rule)" & return & \
               "put auEngineCreate(0, 0, 0) into tEngine" & return & return & \
               "-- a note that fades away" & return & \
               "put auSoundTone(tEngine, " & quote & "sine" & quote & ", 440, 0.3) into tNote" & return & \
               "auSoundStart tNote" & return & \
               "auSoundStopWithFade tNote, 0.8" & return & return & \
               "-- what is playing now, for a scope" & return & \
               "put auEngineWaveform(tEngine, 64) into tPoints" & return & \
               "put auEnginePeak(tEngine) into tLeftAndRight"
      case "midi"
         return "-- the first listing asks the browser's permission" & return & \
               "put midiOutputPorts() into tPorts" & return & \
               "put midiOpenOutput(0) into tOut" & return & \
               "midiNoteOn tOut, 1, 60, 100" & return & \
               "midiNoteOff tOut, 1, 60, 0" & return & return & \
               "-- what a device plays" & return & \
               "put midiOpenInput(0) into tIn" & return & \
               "repeat for each element tEvent in midiPoll(tIn)" & return & \
               "   put tEvent[" & quote & "kind" & quote & "] && tEvent[" & quote & "data1" & quote & "] & return after tLog" & return & \
               "end repeat" & return & return & \
               "-- any bytes, read as MIDI" & return & \
               "put midiDecode(tBytes) into tEvent"
      case "gamepad"
         return "get gpStart()" & return & return & \
               "-- each frame" & return & \
               "get gpPoll()" & return & \
               "put gpPadAt(0) into tPad" & return & \
               "put gpPadStick(tPad, " & quote & "left" & quote & ") into tStick -- x,y" & return & \
               "if gpPadButton(tPad, " & quote & "south" & quote & ") then jump" & return & \
               "put gpEvents() into tWhatHappened" & return & return & \
               "get gpPadRumble(tPad, 0.5, 1, 200)" & return & return & \
               "-- no controller: a virtual one, for tests" & return & \
               "put gpVirtualAttach(" & quote & "Web Pad" & quote & ") into tPad"
      case "datachannel"
         return "get dcInit()" & return & \
               "put dcCreatePeer(empty) into tPeer" & return & \
               "put dcCreateChannel(tPeer, " & quote & "chat" & quote & ") into tChannel" & return & return & \
               "-- on a timer: what happened since" & return & \
               "repeat for each element tEvent in dcPoll()" & return & \
               "   switch tEvent[" & quote & "name" & quote & "]" & return & \
               "      case " & quote & "dcLocalDescription" & quote & return & \
               "         -- send tEvent[" & quote & "sdp" & quote & "] to the other peer," & return & \
               "         -- who calls dcSetRemoteDescription" & return & \
               "         break" & return & \
               "      case " & quote & "dcMessage" & quote & return & \
               "         put tEvent[" & quote & "text" & quote & "] & return after tChat" & return & \
               "         break" & return & \
               "   end switch" & return & \
               "end repeat" & return & return & \
               "get dcSendText(tChannel, " & quote & "hello" & quote & ")"
      case "sodium"
         return "put sxBin2Hex(sxHash(tMessage, 32)) into tDigest" & return & return & \
               "-- a secret key, and a sealed box only it opens" & return & \
               "put sxRandomBytes(32) into tKey" & return & \
               "put sxSecretBox(tMessage, tKey) into tBox" & return & \
               "put sxSecretBoxOpen(tBox, tKey) into tMessage" & return & return & \
               "-- a signature anyone can check" & return & \
               "sxSignKeypair tPublic, tSecret" & return & \
               "put sxSignDetached(tMessage, tSecret) into tSignature" & return & \
               "if sxSignVerifyDetached(tSignature, tMessage, tPublic) then" & return & \
               "   answer " & quote & "It is theirs, and unchanged." & quote & return & \
               "end if"
      case "coin"
         return "put cxMnemonicFromEntropy(randomBytes(16)) into tWords" & return & \
               "put cxHdFromSeed(cxMnemonicToSeed(tWords, empty)) into tMaster" & return & return & \
               "put cxHdDerivePath(tMaster, " & quote & "m/84'/0'/0'/0/0" & quote & ") into tNode" & return & \
               "put cxBtcAddressP2WPKH(tNode[" & quote & "pubkey" & quote & "]) into tBitcoin" & return & return & \
               "put cxHdDerivePath(tMaster, " & quote & "m/44'/60'/0'/0/0" & quote & ") into tNode" & return & \
               "put cxEthAddress(tNode[" & quote & "pubkey" & quote & "]) into tEthereum" & return & return & \
               "put cxSchnorrSign(tNode[" & quote & "seckey" & quote & "], cxSha256(tMessage), \" & return & \
               "      randomBytes(32)) into tSignature"
      case "barcode"
         return "put bcCreate(tText, " & quote & "QR Code" & quote & ", 6) into tPicture" & return & \
               "set the width of image " & quote & "View" & quote & " to tPicture[" & quote & "width" & quote & "]" & return & \
               "set the height of image " & quote & "View" & quote & " to tPicture[" & quote & "height" & quote & "]" & return & \
               "set the imageData of image " & quote & "View" & quote & " to tPicture[" & quote & "imageData" & quote & "]" & return & return & \
               "-- and read out of any picture" & return & \
               "put bcRead(the imageData of image " & quote & "Photo" & quote & ", tWidth, tHeight) into tFound" & return & \
               "put tFound[1][" & quote & "format" & quote & "] && tFound[1][" & quote & "text" & quote & "]"
      case "webp"
         return "put wpEncode(the imageData of image " & quote & "Photo" & quote & ", empty, \" & return & \
               "      tWidth, tHeight, 60) into tFile" & return & \
               "put tFile into URL " & quote & "binfile:photo.webp" & quote & return & return & \
               "put wpEncodeLossless(tPixels, tAlpha, tWidth, tHeight) into tFile" & return & return & \
               "put wpDecode(tFile) into tPicture" & return & \
               "set the imageData of image " & quote & "View" & quote & " to tPicture[" & quote & "imageData" & quote & "]" & return & \
               "put wpInfo(tFile) into tFacts -- width, height, alpha, frames"
      case "xlsx"
         return "put xlWorkbookNew(tPath) into tBook" & return & \
               "put xlWorkbookAddSheet(tBook, " & quote & "Sales" & quote & ") into tSheet" & return & \
               "get xlSheetWriteGrid(tSheet, 1, 1, tTable, " & quote & "numbers" & quote & ", 0)" & return & \
               "xlSheetWriteFormulaValue tSheet, 6, 2, " & quote & "=SUM(B2:B5)" & quote & ", tSum, 0" & return & \
               "put xlWorkbookAddChart(tBook, " & quote & "column" & quote & ") into tChart" & return & \
               "xlSheetInsertChart tSheet, 2, 5, tChart, 1, 1" & return & \
               "get xlWorkbookClose(tBook)" & return & return & \
               "put xlReadOpen(tPath) into tReader" & return & \
               "get xlReadLoad(tReader, 1)" & return & \
               "put xlReadGrid(tReader, 1, 1, 1, 6, 3) into tTable"
      case "spell"
         return "-- a dictionary: its rules and its words" & return & \
               "put spellOpen(tFolder & " & quote & "/en.aff" & quote & ", \" & return & \
               "      tFolder & " & quote & "/en.dic" & quote & ") into tSpeller" & return & return & \
               "-- the misspelled words of a field, marked" & return & \
               "set the flaggedRanges of field " & quote & "Text" & quote & " to \" & return & \
               "      spellCheckText(tSpeller, field " & quote & "Text" & quote & ")" & return & return & \
               "-- one word, and what it may have been" & return & \
               "if not spellCheck(tSpeller, tWord) then" & return & \
               "   put spellSuggest(tSpeller, tWord) into tList" & return & \
               "end if" & return & \
               "get spellAddWord(tSpeller, " & quote & "xTalk" & quote & ")" & return & return & \
               "-- where to get one of ninety dictionaries" & return & \
               "put spellDictionaryURL(" & quote & "en" & quote & ", " & quote & "dic" & quote & ") into tAddress"
   end switch
   return empty
end ssCode

-- ---------------------------------------------------------------------
-- The layout: the rules have placed the list, the bar and the pane; this
-- does what they cannot say

command ssAfterLayout
   local tClass, tOpen, tDemo, tRow, tTitle, tSub, tEnd, tName, tRect
   lock screen
   put ssClass() into tClass
   put sDemo is not empty into tOpen
   -- a phone shows the list or the demo; a tablet and a desktop both
   set the visible of group "List" of me to tClass is not "phone" or not tOpen
   set the visible of group "Nav" of me to tClass is not "phone"
   set the visible of group "Demo" of me to tOpen
   set the visible of button "Back" of me to tClass is "phone" and tOpen
   set the visible of button "Code Button" of me to tClass is not "desktop" and tOpen
   if tClass is "desktop" then
      put false into sCodeShown
   end if
   if sCodeShown then
      set the label of button "Code Button" of me to "Demo"
   else
      set the label of button "Code Button" of me to "Code"
   end if
   -- the bar's words
   if tOpen then
      put ssInfoItem(sDemo, 1) into tTitle
      put ssVersion(sDemo) into tSub
   else
      put "xTalk Suite" into tTitle
      put "Thirteen extensions, running in your browser" into tSub
      if not ssOnWeb() then
         put "Thirteen extensions that also run in a browser" into tSub
      end if
   end if
   set the text of field "Title" of me to tTitle
   set the text of field "Sub" of me to tSub
   -- (they end before the buttons, and begin after Back)
   put the left of button "Theme" of me - 6 into tEnd
   if the visible of button "Code Button" of me then
      put the left of button "Code Button" of me - 6 into tEnd
   end if
   repeat for each item tName in "Title,Sub"
      put the rect of field tName of me into tRect
      put tEnd into item 3 of tRect
      if the visible of button "Back" of me then
         put the right of button "Back" of me + 6 into item 1 of tRect
      end if
      set the rect of field tName of me to tRect
   end repeat
   -- the open demo's row is marked
   repeat for each item tDemo in kDemos
      put the long id of group ("Row" && tDemo) of group "List" of me into tRow
      if tDemo is sDemo and tClass is not "phone" then
         set the backgroundColor of graphic "Row Back" of tRow to ssColor("accentSoft")
      else
         set the backgroundColor of graphic "Row Back" of tRow to ssColor("surface")
      end if
   end repeat
   if tOpen then
      ssLayoutPane
   end if
   unlock screen
end ssAfterLayout

-- The demo's pane, within the rect the rules gave group "Demo": the
-- words about it, the input (for the demos that have one), the stage,
-- the buttons and what it says; on a desktop the code beside them, on a
-- phone or a tablet over the stage when asked for
command ssLayoutPane
   local tRect, tL, tT, tR, tB, tClass, tPad, tSide, tActs, tCount, i, tW, tHasInput, tOutH, tActH, tTop, tBlurbH, tShort
   put the rect of group "Demo" of me into tRect
   put item 1 of tRect into tL
   put item 2 of tRect into tT
   put item 3 of tRect into tR
   put item 4 of tRect into tB
   put ssClass() into tClass
   put 12 into tPad
   if tClass is "desktop" then
      put 20 into tPad
   end if
   -- the code: a column at the right on a desktop
   if tClass is "desktop" then
      put min(400, round((tR - tL) * 0.36)) into tSide
      set the rect of field "Code" of me to tR - tSide - tPad, tT + tPad, tR - tPad, tB - tPad
      set the visible of field "Code" of me to true
      put tR - tSide - tPad into tR
   end if
   -- the words
   put 44 into tBlurbH
   set the textSize of field "Blurb" of me to 15
   if tR - tL < 520 then
      put 56 into tBlurbH
      set the textSize of field "Blurb" of me to 13
   end if
   -- (a phone on its side has no height to spare: the stage has it)
   put tB - tT < 420 into tShort
   set the visible of field "Blurb" of me to not tShort
   if tShort then
      put 0 into tBlurbH
   end if
   set the rect of field "Blurb" of me to tL + tPad, tT + tPad - 4, tR - tPad, tT + tPad - 4 + tBlurbH
   put tT + tPad + tBlurbH into tTop
   -- the input
   put ssInfoItem(sDemo, 6) is not empty into tHasInput
   set the visible of group "Input Box" of me to tHasInput
   if tHasInput then
      set the rect of group "Input Box" of me to tL + tPad, tTop, tR - tPad, tTop + 40
      set the rect of graphic "Input Back" of me to tL + tPad, tTop, tR - tPad, tTop + 40
      set the rect of field "Input Hint" of me to tL + tPad + 4, tTop + 2, tR - tPad - 4, tTop + 38
      set the rect of field "Input" of me to tL + tPad + 4, tTop + 2, tR - tPad - 4, tTop + 38
      set the visible of field "Input Hint" of me to field "Input" of me is empty
      add 48 to tTop
   end if
   -- what it says, at the bottom, and the buttons above it
   put 96 into tOutH
   put 44 into tActH
   if tShort then
      put 40 into tOutH
      put 34 into tActH
   else if tB - tT > 640 then
      put 128 into tOutH
   end if
   set the rect of field "Out" of me to tL + tPad, tB - tPad - tOutH, tR - tPad, tB - tPad
   put ssInfoItem(sDemo, 5) into tActs
   put the number of items of tActs into tCount
   put (tR - tL - 2 * tPad - (tCount - 1) * 8) / max(1, tCount) into tW
   repeat with i = 1 to 4
      set the visible of button ("Act" && i) of me to i <= tCount
      if i <= tCount then
         set the rect of button ("Act" && i) of me to round(tL + tPad + (i - 1) * (tW + 8)), tB - tPad - tOutH - 8 - tActH, \
               round(tL + tPad + (i - 1) * (tW + 8) + tW), tB - tPad - tOutH - 8
         if tW < 96 then
            set the textSize of button ("Act" && i) of me to 11
         else
            set the textSize of button ("Act" && i) of me to 14
         end if
      end if
   end repeat
   -- the stage has the rest
   set the rect of group "Stage" of me to tL + tPad, tTop, tR - tPad, tB - tPad - tOutH - 16 - tActH
   set the rect of graphic "Stage Back" of me to the rect of group "Stage" of me
   -- the code over the stage, on a phone or a tablet
   if tClass is not "desktop" then
      set the rect of field "Code" of me to tL + tPad, tTop, tR - tPad, tB - tPad
      set the visible of field "Code" of me to sCodeShown
   end if
end ssLayoutPane

-- The stage's rect, and its size
function ssStageRect
   return the rect of graphic "Stage Back" of me
end ssStageRect

private function ssStageW
   return the width of graphic "Stage Back" of me
end ssStageW

private function ssStageH
   return the height of graphic "Stage Back" of me
end ssStageH

-- Everything a demo made on the stage is taken away
private command ssStageClear
   local i, tStage
   put the long id of group "Stage" of me into tStage
   repeat with i = the number of controls of tStage down to 1
      if the short name of control i of tStage is not "Stage Back" then
         delete control i of tStage
      end if
   end repeat
end ssStageClear

-- A new control on the stage: its long id
private function ssMake pKind, pName
   local tStage
   put the long id of group "Stage" of me into tStage
   switch pKind
      case "graphic"
         create graphic pName in tStage
         break
      case "field"
         create field pName in tStage
         break
      case "image"
         create image pName in tStage
         break
   end switch
   return it
end ssMake

-- A filled shape on the stage: pStyle oval, rectangle, roundrect or
-- polygon
private function ssShape pName, pStyle, pColor
   local tShape
   put ssMake("graphic", pName) into tShape
   set the style of tShape to pStyle
   set the opaque of tShape to true
   set the lineSize of tShape to 0
   set the backgroundColor of tShape to pColor
   set the foregroundColor of tShape to pColor
   if pStyle is "roundrect" then
      set the roundRadius of tShape to 14
   end if
   return tShape
end ssShape

-- Words on the stage: a locked field with no frame
private function ssWords pName, pText, pSize, pRole
   local tField
   put ssMake("field", pName) into tField
   set the lockText of tField to true
   set the traversalOn of tField to false
   set the opaque of tField to false
   set the showBorder of tField to false
   set the threeD of tField to false
   set the vScrollbar of tField to false
   set the textSize of tField to pSize
   set the textColor of tField to ssColor(pRole)
   set the text of tField to pText
   return tField
end ssWords

-- The picture of the demos that draw one: an image exactly pWidth by
-- pHeight (imageData is not scaled), in the middle of the stage
private command ssView pWidth, pHeight
   local tView, tRect, tX, tY
   if there is not an image "View" of me then
      get ssMake("image", "View")
   end if
   put the long id of image "View" of me into tView
   put ssStageRect() into tRect
   put (item 1 of tRect + item 3 of tRect - pWidth) div 2 into tX
   put (item 2 of tRect + item 4 of tRect - pHeight) div 2 into tY
   set the lockLoc of tView to true
   set the rect of tView to tX, tY, tX + pWidth, tY + pHeight
end ssView

-- The biggest picture of 4 by 3 that fits the stage, no wider than pMost
private function ssViewSize pMost
   local tW, tH
   put min(pMost, ssStageW() - 8) into tW
   put min(ssStageH() - 8, round(tW * 0.75)) into tH
   put min(tW, round(tH / 0.75)) into tW
   put max(64, tW - tW mod 4) into tW
   put max(48, tH - tH mod 2) into tH
   return tW & comma & tH
end ssViewSize

-- A page of words filling the stage (the demos that show text)
private command ssPaper pHtml
   local tField, tRect
   if there is not a field "Paper" of me then
      put ssWords("Paper", empty, 14, "text") into tField
      set the margins of tField to 14
   end if
   put the long id of field "Paper" of me into tField
   put ssStageRect() into tRect
   set the rect of tField to tRect
   set the htmlText of tField to pHtml
   set the textColor of tField to ssColor("text")
end ssPaper

-- "48 frames a second; a picture took 9 ms.", and in the first second,
-- before any frames have been counted, "A picture took 9 ms."
function ssFpsWords pWhat, pMs
   if sFps is not a number or sFps < 1 then
      return toUpper(char 1 of pWhat) & char 2 to -1 of pWhat && pMs && "ms."
   end if
   return sFps && "frames a second;" && pWhat && pMs && "ms."
end ssFpsWords

command ssOut pText
   set the text of field "Out" of me to pText
end ssOut

-- A label and a value for a page of words: the value in the accent
-- colour, in the code font where there is one
private function ssLine pLabel, pValue
   return "<p><b>" & pLabel & "</b></p><p><font color=" & quote & ssColor("accent") & quote & ">" & ssHtml(pValue) & "</font></p><p></p>"
end ssLine

private function ssHtml pText
   replace "&" with "&amp;" in pText
   replace "<" with "&lt;" in pText
   replace ">" with "&gt;" in pText
   return pText
end ssHtml

-- Data as hex, with a mark where it was cut short
private function ssHex pData, pMost
   local tHex, tByte, tCount
   put 0 into tCount
   repeat for each byte tByte in pData
      put format("%02x", byteToNum(tByte)) after tHex
      add 1 to tCount
      -- (in groups of eight bytes, so that a narrow page can wrap it)
      if tCount mod 8 is 0 then
         put space after tHex
      end if
      if pMost is a number and tCount >= pMost then
         exit repeat
      end if
   end repeat
   if pMost is a number and the number of bytes of pData > pMost then
      put " ... (" & the number of bytes of pData && "bytes)" after tHex
   end if
   return tHex
end ssHex

-- A number with commas between its thousands
private function ssThousands pNumber
   local tOut
   put round(pNumber) into pNumber
   repeat while the number of chars of pNumber > 3
      put comma & char -3 to -1 of pNumber before tOut
      delete char -3 to -1 of pNumber
   end repeat
   return pNumber & tOut
end ssThousands

-- A library's own words for its version ("not in this engine" where the
-- extension is missing)
function ssVersion pDemo
   local tText
   try
      switch pDemo
         case "box2d"
            put "box2dxt ABI" && b2Version() & "; Box2D v3" into tText
            break
         case "box3d"
            put b3LibraryVersion() into tText
            break
         case "render3d"
            put r3LibraryVersion() into tText
            break
         case "audio"
            put auLibraryVersion() into tText
            break
         case "midi"
            put "midixt ABI" && midiVersion() into tText
            if ssOnWeb() then
               put "; Web MIDI" after tText
            end if
            break
         case "gamepad"
            put "gamepadxt ABI" && gpABIVersion() & ";" && gpLibraryVersion() into tText
            break
         case "datachannel"
            put dcLibraryVersion() into tText
            break
         case "sodium"
            put sxVersion() into tText
            break
         case "coin"
            cxCheckABI
            put "coinxt; trezor-crypto and libsecp256k1" into tText
            break
         case "barcode"
            put bcLibraryVersion() into tText
            break
         case "webp"
            put wpLibraryVersion() into tText
            break
         case "xlsx"
            put xlLibraryVersion() into tText
            break
         case "spell"
            put spellLibraryVersion() into tText
            break
      end switch
   catch tError
      put "not in this engine" into tText
   end try
   return line 1 of tText
end ssVersion

-- ---------------------------------------------------------------------
-- Opening and closing a demo

command ssOpenDemo pDemo
   if pDemo is not among the items of kDemos then
      exit ssOpenDemo
   end if
   ssCloseDemo
   put pDemo into sDemo
   put false into sCodeShown
   lock screen
   set the text of field "Blurb" of me to ssInfoItem(pDemo, 8) & "."
   set the text of field "Code" of me to ssCode(pDemo)
   set the vScroll of field "Code" of me to 0
   set the text of field "Input" of me to empty
   set the text of field "Input Hint" of me to ssInfoItem(pDemo, 6)
   ssActLabels
   ssOut empty
   ssAfterLayout
   ssStart
   unlock screen
end ssOpenDemo

private command ssActLabels
   local tActs, i
   put ssInfoItem(sDemo, 5) into tActs
   repeat with i = 1 to the number of items of tActs
      set the label of button ("Act" && i) of me to item i of tActs
   end repeat
end ssActLabels

-- The demo's own opening, and its frames if it moves. A demo whose
-- extension is not in this engine says so
private command ssStart
   local tError
   set the defaultStack to the short name of me
   try
      dispatch ("ssOpen_" & sDemo) to me
   catch tError
      ssMissing tError
      exit ssStart
   end try
   put 0 into sFps
   if ssInfoItem(sDemo, 7) then
      put 0 into sFrames
      put the milliseconds into sFramesSince
      put 0 into sFps
      ssSchedule
   end if
end ssStart

private command ssMissing pError
   ssStageClear
   ssPaper "<p><b>" & ssInfoItem(sDemo, 1) && "did not start here.</b></p><p></p><p>" & \
         "It needs the extension, which OXT-Beyond's web engine and its installers carry.</p><p></p><p>" & \
         ssHtml(line 1 of pError) & "</p>"
end ssMissing

command ssCloseDemo
   local tError
   if sDemo is empty then
      exit ssCloseDemo
   end if
   if sTickId is not empty then
      cancel sTickId
      put empty into sTickId
   end if
   set the defaultStack to the short name of me
   try
      dispatch ("ssClose_" & sDemo) to me
   catch tError
   end try
   put empty into sDemo
   lock screen
   ssStageClear
   unlock screen
end ssCloseDemo

-- The stage's size changed, or its look: what the demo drew is made again
-- for it. A demo of kKeepsState is opened again without being closed, and
-- its ssOpen_ keeps what a visitor has made (two peers joined, the rows
-- added to a table, a wallet, a sound device); the three with a world are
-- closed first and build it again.
private command ssRestage
   local tError
   set the defaultStack to the short name of me
   try
      dispatch ("ssResize_" & sDemo) to me
      if it is not "handled" then
         if sDemo is not among the items of kKeepsState then
            dispatch ("ssClose_" & sDemo) to me
         end if
         lock screen
         ssStageClear
         dispatch ("ssOpen_" & sDemo) to me
         unlock screen
      end if
   catch tError
      ssMissing tError
   end try
end ssRestage

-- Back to the list (a phone)
command ssBack
   ssCloseDemo
   ssAfterLayout
end ssBack

command ssToggleCode
   put not sCodeShown into sCodeShown
   ssAfterLayout
end ssToggleCode

private command ssSchedule
   if sTickId is not empty then
      cancel sTickId
   end if
   send "ssTick" to me in 16 milliseconds
   put the result into sTickId
end ssSchedule

-- A frame. Sent by a timer, so the stack is named: an unqualified control
-- in a timer's handler is looked for in the defaultStack
on ssTick
   local tError
   put empty into sTickId
   if sDemo is empty or not ssInfoItem(sDemo, 7) then
      exit ssTick
   end if
   set the defaultStack to the short name of me
   try
      dispatch ("ssTick_" & sDemo) to me
   catch tError
      ssOut "Stopped:" && line 1 of tError
      exit ssTick
   end try
   add 1 to sFrames
   if the milliseconds - sFramesSince >= 1000 then
      put round(sFrames * 1000 / (the milliseconds - sFramesSince)) into sFps
      put 0 into sFrames
      put the milliseconds into sFramesSince
   end if
   ssSchedule
end ssTick

-- A button of the demo
command ssAct pNumber
   local tError
   if sDemo is empty then
      exit ssAct
   end if
   set the defaultStack to the short name of me
   try
      dispatch ("ssAct_" & sDemo) to me with pNumber
   catch tError
      ssOut "That did not work:" && line 1 of tError
   end try
end ssAct

-- What is typed in the input
command ssTyped
   local tError
   set the visible of field "Input Hint" of me to field "Input" of me is empty
   if sDemo is empty then
      exit ssTyped
   end if
   try
      dispatch ("ssInput_" & sDemo) to me
   catch tError
      ssOut "That did not work:" && line 1 of tError
   end try
end ssTyped

-- A click or a tap: on the stage it is the demo's; a locked field that
-- is cut off scrolls with a finger
on mouseDown
   local tError
   if ssOnStage() then
      try
         dispatch ("ssPress_" & sDemo) to me with the mouseH, the mouseV
      catch tError
         ssOut "That did not work:" && line 1 of tError
      end try
   end if
   if sLibrary and word 1 of the name of the target is "field" then
      if the lockText of the target and the formattedHeight of the target > the height of the target then
         mwDragScroll the long id of the target
      end if
   end if
   pass mouseDown
end mouseDown

on mouseUp
   ssReleased
   pass mouseUp
end mouseUp

on mouseRelease
   ssReleased
   pass mouseRelease
end mouseRelease

private command ssReleased
   local tError
   if sDemo is empty then
      exit ssReleased
   end if
   try
      dispatch ("ssRelease_" & sDemo) to me
   catch tError
   end try
end ssReleased

private function ssOnStage
   if sDemo is empty or sCodeShown then
      return false
   end if
   if not the visible of group "Demo" of me then
      return false
   end if
   return the mouseLoc is within ssStageRect()
end ssOnStage

-- The list: a tap (not a drag, which scrolls it with a finger) opens
command ssRowDown pRow
   if sLibrary then
      mwDragScroll the long id of group "List" of me
   end if
end ssRowDown

command ssRowUp pRow
   if sLibrary then
      if mwDragMoved() then
         exit ssRowUp
      end if
   end if
   ssOpenDemo word 2 of the short name of pRow
end ssRowUp

command ssRowHover pRow, pIn
   if sLibrary then
      if mwPointer() is "touch" then
         exit ssRowHover
      end if
   end if
   if word 2 of the short name of pRow is sDemo and ssClass() is not "phone" then
      exit ssRowHover
   end if
   if pIn then
      set the backgroundColor of graphic "Row Back" of pRow to ssColor("hover")
   else
      set the backgroundColor of graphic "Row Back" of pRow to ssColor("surface")
   end if
end ssRowHover

-- The mouse's wheel scrolls the list: 65308 is the wheel turned down
on rawKeyDown pKey
   local tList
   if pKey is not among the items of "65308,65309" then
      pass rawKeyDown
   end if
   put the long id of group "List" of me into tList
   if the mouseLoc is not within the rect of tList or not the visible of tList then
      pass rawKeyDown
   end if
   if pKey is 65308 then
      set the vScroll of tList to min(the vScroll of tList + 48, max(0, the formattedHeight of tList - the height of tList))
   else
      set the vScroll of tList to max(0, the vScroll of tList - 48)
   end if
end rawKeyDown

on escapeKey
   if sDemo is not empty and ssClass() is "phone" then
      ssBack
   else
      pass escapeKey
   end if
end escapeKey

on swipe pDirection
   if pDirection is "right" and sDemo is not empty and ssClass() is "phone" and not ssOnStage() then
      ssBack
   else
      pass swipe
   end if
end swipe

-- ---------------------------------------------------------------------
-- The look

function ssColor pName
   if sLook is "light" then
      switch pName
         case "page"
            return "#F4F5FB"
         case "surface"
            return "#FFFFFF"
         case "stage"
            return "#E9EBF5"
         case "hover"
            return "#EEF0FF"
         case "line"
            return "#DDE0EC"
         case "text"
            return "#1B1E36"
         case "quiet"
            return "#62677F"
         case "accent"
            return "#4F46E5"
         case "accentSoft"
            return "#E3E6FF"
         case "fill"
            return "#4F46E5"
         case "onFill"
            return "#FFFFFF"
      end switch
   end if
   switch pName
      case "page"
         return "#0E1120"
      case "surface"
         return "#181D31"
      case "stage"
         return "#0A0C17"
      case "hover"
         return "#222843"
      case "line"
         return "#2A3150"
      case "text"
         return "#E9EBF7"
      case "quiet"
         return "#9AA1BE"
      case "accent"
         return "#8E96FF"
      case "accentSoft"
         return "#2A3060"
      case "fill"
         return "#5B63F5"
      case "onFill"
         return "#FFFFFF"
   end switch
   return "#FF00FF"
end ssColor

-- Light or dark: every control takes its colour from its role (uRole,
-- and uFill for what is behind a button's or a field's words)
command ssTheme pLook
   local tCount, i, tControl, tRole
   if pLook is not among the items of "light,dark" then
      put "dark" into pLook
   end if
   put pLook into sLook
   lock screen
   set the backgroundColor of me to ssColor("page")
   put the number of controls of card 1 of me into tCount
   repeat with i = 1 to tCount
      put the long id of control i of card 1 of me into tControl
      put the uRole of tControl into tRole
      if tRole is empty then
         next repeat
      end if
      switch word 1 of tControl
         case "graphic"
            set the backgroundColor of tControl to ssColor(tRole)
            if the uEdge of tControl is not empty then
               set the foregroundColor of tControl to ssColor(the uEdge of tControl)
            end if
            break
         case "field"
            set the textColor of tControl to ssColor(tRole)
            if the uFill of tControl is not empty then
               set the backgroundColor of tControl to ssColor(the uFill of tControl)
               set the borderColor of tControl to ssColor("line")
            end if
            break
         case "button"
            set the textColor of tControl to ssColor(tRole)
            if the uFill of tControl is not empty then
               set the backgroundColor of tControl to ssColor(the uFill of tControl)
               set the borderColor of tControl to ssColor(the uFill of tControl)
            end if
            break
      end switch
   end repeat
   if sLook is "dark" then
      set the label of button "Theme" of me to "Light"
   else
      set the label of button "Theme" of me to "Dark"
   end if
   ssAfterLayout
   unlock screen
   -- what the demo drew took its colours from the look
   if sDemo is not empty then
      ssRestage
   end if
end ssTheme

command ssToggleTheme
   if sLook is "dark" then
      ssTheme "light"
   else
      ssTheme "dark"
   end if
end ssToggleTheme

-- What the stack shows, a line "name=value" each: for the checks
-- (tools/ci/suite_showcase_check.py), through the page's JavaScript
function ssState
   local tState, tDemo, tRows
   put "class=" & ssClass() & return after tState
   put "rect=" & the rect of me & return after tState
   put "demo=" & sDemo & return after tState
   put "look=" & sLook & return after tState
   put "title=" & field "Title" of me & return after tState
   put "sub=" & field "Sub" of me & return after tState
   put "out=" & ssFlat(field "Out" of me) & return after tState
   put "paper=" & ssFlat(ssPaperText()) & return after tState
   put "fps=" & sFps & return after tState
   put "list=" & the visible of group "List" of me & ";" & the rect of group "List" of me & return after tState
   put "pane=" & the visible of group "Demo" of me & ";" & the rect of group "Demo" of me & return after tState
   put "stage=" & ssStageRect() & return after tState
   put "code=" & the visible of field "Code" of me & ";" & the rect of field "Code" of me & return after tState
   put "back=" & the visible of button "Back" of me & ";" & the rect of button "Back" of me & return after tState
   put "codebutton=" & the visible of button "Code Button" of me & ";" & the rect of button "Code Button" of me & return after tState
   put "theme=" & the rect of button "Theme" of me & return after tState
   put "input=" & the visible of group "Input Box" of me & ";" & the rect of field "Input" of me & return after tState
   put "out_rect=" & the rect of field "Out" of me & return after tState
   repeat with tDemo = 1 to 4
      put "act" & tDemo & "=" & the visible of button ("Act" && tDemo) of me & ";" & the rect of button ("Act" && tDemo) of me & ";" & \
            the label of button ("Act" && tDemo) of me & return after tState
   end repeat
   repeat for each item tDemo in kDemos
      put tDemo & ":" & the rect of group ("Row" && tDemo) of group "List" of me & ";" after tRows
   end repeat
   put "rows=" & tRows & return after tState
   put "stagecontrols=" & the number of controls of group "Stage" of me - 1 & return after tState
   if there is an image "View" of me then
      put "view=" & the rect of image "View" of me & return after tState
   end if
   return tState
end ssState

private function ssPaperText
   if there is a field "Paper" of me then
      return the text of field "Paper" of me
   end if
   return empty
end ssPaperText

private function ssFlat pText
   replace return with " / " in pText
   return pText
end ssFlat

-- For the checks: open a demo, press one of its buttons, type
command ssCheckOpen pDemo
   ssOpenDemo pDemo
end ssCheckOpen

command ssCheckAct pNumber
   ssAct pNumber
end ssCheckAct

command ssCheckType pText
   set the text of field "Input" of me to pText
   ssTyped
end ssCheckType

-- =====================================================================
-- Box2Dxt: balls and boxes in a box, drawn with graphics

command ssOpen_box2d
   local tWalls, tW, tH
   put empty into sB2
   put ssStageW() / 12 into sB2["scale"]
   put 12 into tW
   put ssStageH() / sB2["scale"] into tH
   put tW into sB2["w"]
   put tH into sB2["h"]
   put -10 into sB2["gravity"]
   put b2NewWorld(0, -10, true, true) into sB2["world"]
   put b2NewStaticBody(sB2["world"], 0, 0) into tWalls
   get b2AddSegment(tWalls, 0, 0, tW, 0, 0.6, 0.2)
   get b2AddSegment(tWalls, 0, tH, tW, tH, 0.6, 0.2)
   get b2AddSegment(tWalls, 0, 0, 0, tH, 0.6, 0.2)
   get b2AddSegment(tWalls, tW, 0, tW, tH, 0.6, 0.2)
   put 0 into sB2["made"]
   put empty into sB2["list"]
   repeat 8 times
      ssB2Drop 1 + random(100) / 10, tH * 0.5 + random(100) / 100 * tH * 0.4
   end repeat
   ssOut "Tap the stage to drop a shape."
end ssOpen_box2d

command ssClose_box2d
   if sB2["world"] is not empty then
      b2DestroyWorld sB2["world"]
   end if
   put empty into sB2
end ssClose_box2d

-- A ball or a box at pX, pY (metres from the stage's bottom left)
private command ssB2Drop pX, pY
   local tN, tBody, tSize, tKind, tShape, tColor
   -- no more than kMaxBodies: the oldest goes
   if the number of lines of sB2["list"] >= kMaxBodies then
      put line 1 of sB2["list"] into tN
      delete line 1 of sB2["list"]
      b2DestroyBody sB2["body"][tN]
      if there is a graphic ("B" & tN) of me then
         delete graphic ("B" & tN) of me
      end if
   end if
   add 1 to sB2["made"]
   put sB2["made"] into tN
   put (30 + random(30)) / 100 into tSize
   put max(tSize + 0.05, min(sB2["w"] - tSize - 0.05, pX)) into pX
   put max(tSize + 0.05, min(sB2["h"] - tSize - 0.05, pY)) into pY
   put b2NewDynamicBody(sB2["world"], pX, pY) into tBody
   put item random(6) of "#F97316,#0EA5E9,#22C55E,#EAB308,#EC4899,#A855F7" into tColor
   if random(2) is 1 then
      put "ball" into tKind
      get b2AddCircle(tBody, 0, 0, tSize, 1, 0.4, 0.35)
      put ssShape("B" & tN, "oval", tColor) into tShape
      set the width of tShape to round(2 * tSize * sB2["scale"])
      set the height of tShape to round(2 * tSize * sB2["scale"])
   else
      put "box" into tKind
      get b2AddBox(tBody, tSize, tSize, 1, 0.5, 0.15)
      put ssShape("B" & tN, "polygon", tColor) into tShape
   end if
   put tBody into sB2["body"][tN]
   put tKind into sB2["kind"][tN]
   put tSize into sB2["size"][tN]
   put tN & return after sB2["list"]
   ssB2Place tN
end ssB2Drop

-- A shape's graphic where its body is
private command ssB2Place pN
   local tRect, tX, tY, tA, tS, tC, tH, tPoints, tGraphic
   put ssStageRect() into tRect
   put item 1 of tRect + b2BodyX(sB2["body"][pN]) * sB2["scale"] into tX
   put item 4 of tRect - b2BodyY(sB2["body"][pN]) * sB2["scale"] into tY
   put the long id of graphic ("B" & pN) of me into tGraphic
   if sB2["kind"][pN] is "ball" then
      set the loc of tGraphic to round(tX), round(tY)
      exit ssB2Place
   end if
   -- a box: its four corners, turned (the screen's y goes down)
   put b2BodyAngle(sB2["body"][pN]) into tA
   put sB2["size"][pN] * sB2["scale"] into tH
   put sin(tA) * tH into tS
   put cos(tA) * tH into tC
   put round(tX - tC + tS) & comma & round(tY + tS + tC) & return & \
         round(tX + tC + tS) & comma & round(tY - tS + tC) & return & \
         round(tX + tC - tS) & comma & round(tY - tS - tC) & return & \
         round(tX - tC - tS) & comma & round(tY + tS - tC) into tPoints
   set the points of tGraphic to tPoints
end ssB2Place

command ssTick_box2d
   local tN, tStart, tAwake
   put the milliseconds into tStart
   b2Step sB2["world"], 1/60, 4
   lock screen
   put 0 into tAwake
   repeat for each line tN in sB2["list"]
      if b2BodyIsAwake(sB2["body"][tN]) then
         add 1 to tAwake
         ssB2Place tN
      end if
   end repeat
   unlock screen
   if sFrames mod 20 is 0 then
      ssOut the number of lines of sB2["list"] && "shapes," && tAwake && "moving." && ssFpsWords("a step and its drawing took", the milliseconds - tStart) & return & "Tap the stage to drop a shape."
   end if
end ssTick_box2d

command ssPress_box2d pX, pY
   local tRect
   put ssStageRect() into tRect
   ssB2Drop (pX - item 1 of tRect) / sB2["scale"], (item 4 of tRect - pY) / sB2["scale"]
end ssPress_box2d

command ssAct_box2d pNumber
   local tN
   switch pNumber
      case 1
         repeat 5 times
            ssB2Drop 1 + random(100) / 10, sB2["h"] * 0.6 + random(100) / 100 * sB2["h"] * 0.3
         end repeat
         break
      case 2
         repeat for each line tN in sB2["list"]
            b2ApplyImpulse sB2["body"][tN], (random(200) - 100) / 40, (4 + random(60) / 10) * (0 - sB2["gravity"] / 10), true
         end repeat
         break
      case 3
         put 0 - sB2["gravity"] into sB2["gravity"]
         b2SetGravity sB2["world"], 0, sB2["gravity"]
         repeat for each line tN in sB2["list"]
            b2SetAwake sB2["body"][tN], true
         end repeat
         break
      case 4
         repeat for each line tN in sB2["list"]
            b2DestroyBody sB2["body"][tN]
            delete graphic ("B" & tN) of me
         end repeat
         put empty into sB2["list"]
         break
   end switch
end ssAct_box2d

-- =====================================================================
-- Box3Dxt: a tower of boxes, and balls thrown at it, drawn by the
-- library's own renderer into an image

command ssOpen_box3d
   local tSize
   put empty into sB3
   put ssViewSize(420) into tSize
   put item 1 of tSize into sB3["w"]
   put item 2 of tSize into sB3["h"]
   ssView sB3["w"], sB3["h"]
   put 0.7 into sB3["angle"]
   put true into sB3["orbit"]
   ssB3Build
   ssOut "Tap the picture to throw a ball where you tap."
end ssOpen_box3d

private command ssB3Build
   local tFloor, tShape, tLevel, tAcross, tDeep, tBody, tColors, tCount
   if sB3["world"] is not empty then
      b3WorldDestroy sB3["world"]
   end if
   put b3WorldCreate(0, -10, 0, 1) into sB3["world"]
   put b3BodyCreate(sB3["world"], 0, 0, -0.5, 0) into tFloor
   put b3ShapeAddBox(tFloor, 9, 0.5, 9, 0, 0.7, 0) into tShape
   if sLook is "light" then
      b3ShapeSetColor tShape, 196, 201, 222
      b3RenderSetSky 150, 180, 240, 233, 235, 245
   else
      b3ShapeSetColor tShape, 52, 58, 92
      b3RenderSetSky 10, 12, 23, 34, 40, 70
   end if
   -- a pyramid, three boxes by three at the bottom
   put "239,68,68;249,115,22;234,179,8;34,197,94;14,165,233;168,85,247" into tColors
   put 0 into tCount
   set the itemDelimiter to ";"
   repeat with tLevel = 0 to 2
      repeat with tAcross = 0 to 2 - tLevel
         repeat with tDeep = 0 to 2 - tLevel
            put b3BodyCreate(sB3["world"], 2, (tAcross - (2 - tLevel) / 2) * 1.05, 0.5 + tLevel * 1.0, \
                  (tDeep - (2 - tLevel) / 2) * 1.05) into tBody
            put b3ShapeAddBox(tBody, 0.5, 0.5, 0.5, 1, 0.6, 0.05) into tShape
            add 1 to tCount
            set the itemDelimiter to comma
            ssB3Paint tShape, tColors, tCount
            set the itemDelimiter to ";"
         end repeat
      end repeat
   end repeat
   set the itemDelimiter to comma
   put empty into sB3["balls"]
   b3RenderSetLight -0.4, -1, -0.5
end ssB3Build

private command ssB3Paint pShape, pColors, pCount
   local tColor
   set the itemDelimiter to ";"
   put item ((pCount - 1) mod 6 + 1) of pColors into tColor
   set the itemDelimiter to comma
   b3ShapeSetColor pShape, item 1 of tColor, item 2 of tColor, item 3 of tColor
end ssB3Paint

command ssClose_box3d
   if sB3["world"] is not empty then
      b3WorldDestroy sB3["world"]
   end if
   put empty into sB3
end ssClose_box3d

command ssTick_box3d
   local tStart
   put the milliseconds into tStart
   b3WorldStep sB3["world"], 1/60, 4
   if sB3["orbit"] then
      add 0.006 to sB3["angle"]
   end if
   b3RenderSetCamera 11 * sin(sB3["angle"]), 6, 11 * cos(sB3["angle"]), 0, 1.2, 0, 50
   if b3RenderWorld(sB3["world"], sB3["w"], sB3["h"], 0) then
      set the imageData of image "View" of me to b3RenderPixels()
   end if
   if sFrames mod 20 is 0 then
      ssOut b3WorldBodyCount(sB3["world"]) && "bodies," && b3RenderTriangleCount() && "triangles, drawn in software at" && \
            sB3["w"] && "by" && sB3["h"] & "." && ssFpsWords("a step and its picture took", the milliseconds - tStart) & return & "Tap the picture to throw a ball where you tap."
   end if
end ssTick_box3d

-- A ball thrown along the ray through a pixel (empty for the middle)
private command ssB3Throw pX, pY
   local tRay, tBall, tShape, tOld
   put b3RenderRay(pX, pY) into tRay
   if the number of items of tRay < 6 then
      exit ssB3Throw
   end if
   put b3BodyCreate(sB3["world"], 2, item 1 of tRay, item 2 of tRay, item 3 of tRay) into tBall
   put b3ShapeAddSphere(tBall, 0, 0, 0, 0.45, 2, 0.5, 0.2) into tShape
   b3ShapeSetColor tShape, 245, 245, 250
   b3BodySetVelocity tBall, 22 * item 4 of tRay, 22 * item 5 of tRay + 2, 22 * item 6 of tRay
   put tBall & return after sB3["balls"]
   if the number of lines of sB3["balls"] > 8 then
      put line 1 of sB3["balls"] into tOld
      delete line 1 of sB3["balls"]
      b3BodyDestroy tOld
   end if
end ssB3Throw

command ssPress_box3d pX, pY
   local tRect
   put the rect of image "View" of me into tRect
   if pX & comma & pY is within tRect then
      ssB3Throw pX - item 1 of tRect + 0.5, pY - item 2 of tRect + 0.5
   end if
end ssPress_box3d

command ssAct_box3d pNumber
   switch pNumber
      case 1
         ssB3Throw sB3["w"] / 2, sB3["h"] * 0.55
         break
      case 2
         ssB3Build
         break
      case 3
         put not sB3["orbit"] into sB3["orbit"]
         if sB3["orbit"] then
            set the label of button "Act 3" of me to "Orbit: on"
         else
            set the label of button "Act 3" of me to "Orbit: off"
         end if
         break
   end switch
end ssAct_box3d

-- =====================================================================
-- Render3Dxt: three things turning on a floor under two lights, on the
-- graphics card where the browser has WebGL 2

command ssOpen_render3d
   local tSize, tScene, tTexture, tPaint, tNode, tMesh, i, tColors
   put empty into sR3
   put r3SceneCreate() into tScene
   put tScene into sR3["scene"]
   put "cpu" into sR3["renderer"]
   if r3GpuIsAvailable() then
      put "gpu" into sR3["renderer"]
   end if
   r3SceneSetRenderer tScene, sR3["renderer"]
   put ssViewSize(560) into tSize
   if sR3["renderer"] is "cpu" then
      put ssViewSize(400) into tSize
   end if
   put item 1 of tSize into sR3["w"]
   put item 2 of tSize into sR3["h"]
   ssView sR3["w"], sR3["h"]
   if sLook is "light" then
      r3SceneSetBackground tScene, 233, 235, 245
      r3SceneSetAmbient tScene, 44, 46, 56
   else
      r3SceneSetBackground tScene, 10, 12, 23
      r3SceneSetAmbient tScene, 34, 38, 54
   end if
   -- the floor
   put r3MeshPlane(6, 6, 6, 6) into tMesh
   if sLook is "light" then
      put r3TextureChecker(64, 2, 150, 155, 176, 92, 100, 138) into tTexture
   else
      put r3TextureChecker(64, 2, 120, 128, 170, 52, 58, 92) into tTexture
   end if
   put r3MaterialCreate(255, 255, 255) into tPaint
   r3MaterialSetTexture tPaint, tTexture
   put r3NodeCreate(tScene, tMesh) into tNode
   r3NodeSetMaterial tNode, tPaint
   put tMesh & comma & tTexture & comma & tPaint into sR3["floor"]
   -- a box, a ball and a drum
   put "249,115,22;168,85,247;20,184,166" into tColors
   set the itemDelimiter to ";"
   repeat with i = 1 to 3
      switch i
         case 1
            put r3MeshBox(0.7, 0.7, 0.7) into tMesh
            break
         case 2
            put r3MeshSphere(0.85, 28, 18) into tMesh
            break
         case 3
            put r3MeshCylinder(0.65, 0.8, 28) into tMesh
            break
      end switch
      put tMesh into sR3["mesh"][i]
      put ssR3Paint(item i of tColors) into sR3["paint"][i]
      put r3NodeCreate(tScene, tMesh) into sR3["node"][i]
      r3NodeSetMaterial sR3["node"][i], sR3["paint"][i]
   end repeat
   set the itemDelimiter to comma
   put r3LightCreateDirectional(tScene, -0.5, -1, -0.6, 255, 246, 232, 0.7) into sR3["sun"]
   put r3LightCreatePoint(tScene, 0, 2.5, 0, 120, 160, 255, 0.5, 12) into sR3["lamp"]
   r3SceneSetShadowDistance tScene, 30
   put false into sR3["shadows"]
   put false into sR3["bloom"]
   put true into sR3["spin"]
   put 0 into sR3["t"]
   ssR3Labels
end ssOpen_render3d

private function ssR3Paint pColor
   local tPaint
   set the itemDelimiter to comma
   put r3MaterialCreate(item 1 of pColor, item 2 of pColor, item 3 of pColor) into tPaint
   r3MaterialSetSpecular tPaint, 0.7, 48
   return tPaint
end ssR3Paint

private command ssR3Labels
   set the label of button "Act 1" of me to "Draw:" && sR3["renderer"]
   if sR3["shadows"] then
      set the label of button "Act 2" of me to "Shadows: on"
   else
      set the label of button "Act 2" of me to "Shadows: off"
   end if
   if sR3["bloom"] then
      set the label of button "Act 3" of me to "Bloom: on"
   else
      set the label of button "Act 3" of me to "Bloom: off"
   end if
   if sR3["spin"] then
      set the label of button "Act 4" of me to "Spin: on"
   else
      set the label of button "Act 4" of me to "Spin: off"
   end if
end ssR3Labels

command ssClose_render3d
   local i
   if sR3["scene"] is not empty then
      r3SceneDestroy sR3["scene"]
      repeat with i = 1 to 3
         r3MeshDestroy sR3["mesh"][i]
         r3MaterialDestroy sR3["paint"][i]
      end repeat
      r3MeshDestroy item 1 of sR3["floor"]
      r3MaterialDestroy item 3 of sR3["floor"]
      r3TextureDestroy item 2 of sR3["floor"]
   end if
   put empty into sR3
end ssClose_render3d

command ssTick_render3d
   local tStart, i, tA, tHalf, tGpu
   put the milliseconds into tStart
   if sR3["spin"] then
      add 0.02 to sR3["t"]
   end if
   repeat with i = 1 to 3
      -- round the middle, each turning about its own upright
      put sR3["t"] * 0.5 + i * 2 * kPi / 3 into tA
      put sR3["t"] * (0.6 + i * 0.3) / 2 into tHalf
      r3NodeSetTransform sR3["node"][i], 2.1 * sin(tA), 0.9 + 0.25 * sin(sR3["t"] * 1.5 + i), 2.1 * cos(tA), \
            0, sin(tHalf), 0, cos(tHalf)
   end repeat
   r3LightSetPosition sR3["lamp"], 3 * sin(0 - sR3["t"]), 2.2, 3 * cos(0 - sR3["t"])
   r3SceneSetCamera sR3["scene"], 0, 4.2, 7.5, 0, 0.6, 0, 50
   set the imageData of image "View" of me to r3SceneRender(sR3["scene"], sR3["w"], sR3["h"])
   if sFrames mod 20 is 0 then
      if sR3["renderer"] is "gpu" then
         put "on the graphics card (" & line 1 of r3GpuInfo() & ")" into tGpu
      else
         put "on the processor" into tGpu
      end if
      ssOut sR3["w"] && "by" && sR3["h"] && tGpu & "." && ssFpsWords("a picture took", the milliseconds - tStart) & return & "Tap a thing to paint it another colour."
   end if
end ssTick_render3d

command ssPress_render3d pX, pY
   local tRect, tNode, i
   put the rect of image "View" of me into tRect
   if not (pX & comma & pY is within tRect) then
      exit ssPress_render3d
   end if
   put r3ScenePick(sR3["scene"], sR3["w"], sR3["h"], pX - item 1 of tRect, pY - item 2 of tRect) into tNode
   repeat with i = 1 to 3
      if sR3["node"][i] is tNode then
         r3MaterialSetColor sR3["paint"][i], 60 + random(195), 60 + random(195), 60 + random(195)
      end if
   end repeat
end ssPress_render3d

command ssAct_render3d pNumber
   switch pNumber
      case 1
         if sR3["renderer"] is "gpu" then
            put "cpu" into sR3["renderer"]
         else if r3GpuIsAvailable() then
            put "gpu" into sR3["renderer"]
         else
            ssOut "This browser gives no WebGL 2, so the picture is drawn on the processor:" && r3LastError()
         end if
         r3SceneSetRenderer sR3["scene"], sR3["renderer"]
         break
      case 2
         put not sR3["shadows"] into sR3["shadows"]
         r3LightSetCastsShadows sR3["sun"], sR3["shadows"]
         break
      case 3
         put not sR3["bloom"] into sR3["bloom"]
         if sR3["bloom"] then
            r3SceneSetBloom sR3["scene"], 0.8, 0.6, 6
         else
            r3SceneSetBloom sR3["scene"], 0, 1, 1
         end if
         break
      case 4
         put not sR3["spin"] into sR3["spin"]
         break
   end switch
   ssR3Labels
end ssAct_render3d

-- =====================================================================
-- AudioXT: eight pads that play notes, and a scope of what is playing

constant kAuNotes = "261.63,293.66,329.63,392.00,440.00,523.25,587.33,659.25"

command ssOpen_audio
   local tRect, tL, tT, tR, tB, tScopeH, tCols, tRows, i, tW, tH, tPad, tColor, tX, tY, tLabel, tWas
   -- (the sound device is kept while the stage is made again)
   put sAu["engine"] into tWas
   put sAu["shape"] into tLabel
   put empty into sAu
   put tWas into sAu["engine"]
   put tLabel into sAu["shape"]
   if sAu["shape"] is empty then
      put "sine" into sAu["shape"]
   end if
   put ssStageRect() into tRect
   put item 1 of tRect + 10 into tL
   put item 2 of tRect + 10 into tT
   put item 3 of tRect - 10 into tR
   put item 4 of tRect - 10 into tB
   put round((tB - tT) * 0.34) into tScopeH
   -- the scope: a line across the top of the stage
   get ssMake("graphic", "Scope")
   set the style of graphic "Scope" of me to "line"
   set the lineSize of graphic "Scope" of me to 2
   set the foregroundColor of graphic "Scope" of me to ssColor("accent")
   put tL & comma & tT & comma & tR & comma & tT + tScopeH into sAu["scope"]
   set the points of graphic "Scope" of me to tL & comma & tT + tScopeH div 2 & return & tR & comma & tT + tScopeH div 2
   -- the pads: one row of eight, or two of four where it is narrow
   put 8 into tCols
   if tR - tL < 560 then
      put 4 into tCols
   end if
   put 8 div tCols into tRows
   put (tR - tL - (tCols - 1) * 8) / tCols into tW
   put (tB - tT - tScopeH - 10 - (tRows - 1) * 8) / tRows into tH
   repeat with i = 1 to 8
      put item ((i - 1) mod 6 + 1) of "#14B8A6,#0EA5E9,#6366F1,#A855F7,#EC4899,#F97316" into tColor
      put ssShape("Pad" && i, "roundrect", tColor) into tPad
      put tL + ((i - 1) mod tCols) * (tW + 8) into tX
      put tT + tScopeH + 10 + ((i - 1) div tCols) * (tH + 8) into tY
      set the rect of tPad to round(tX), round(tY), round(tX + tW), round(tY + tH)
      put the rect of tPad into sAu["pad"][i]
      put tColor into sAu["color"][i]
   end repeat
   set the label of button "Act 1" of me to "Wave:" && sAu["shape"]
   ssOut "Tap a pad. A browser lets a page make sound only after a tap or a click."
end ssOpen_audio

command ssClose_audio
   if sAu["engine"] is not empty then
      auShutDown
   end if
   put empty into sAu
end ssClose_audio

-- The sound device: opened at the first tap, because a browser holds a
-- page's sound until then
private function ssAuEngine
   if sAu["engine"] is empty or not auEngineIsValid(sAu["engine"]) then
      put auEngineCreate(0, 0, 0) into sAu["engine"]
      if sAu["engine"] is 0 then
         put empty into sAu["engine"]
         throw "no sound device:" && auLastError()
      end if
   end if
   return sAu["engine"]
end ssAuEngine

-- A note that fades away; it is let go a second and a half later
private command ssAuNote pHertz, pAmplitude, pSeconds
   local tNote
   put auSoundTone(ssAuEngine(), sAu["shape"], pHertz, pAmplitude) into tNote
   auSoundStart tNote
   auSoundStopWithFade tNote, pSeconds
   put tNote & comma & the milliseconds + pSeconds * 1000 + 300 & return after sAu["sounds"]
end ssAuNote

command ssPress_audio pX, pY
   local i
   repeat with i = 1 to 8
      if pX & comma & pY is within sAu["pad"][i] then
         ssAuNote item i of kAuNotes, 0.3, 0.9
         set the backgroundColor of graphic ("Pad" && i) of me to "#FFFFFF"
         put the milliseconds + 120 into sAu["lit"][i]
      end if
   end repeat
end ssPress_audio

command ssTick_audio
   local tLine, tKeep, tRect, tPoints, tCount, i, tOut, tMid, tHalf, tStep, tPeak, tArp
   -- the sounds that have faded are let go
   repeat for each line tLine in sAu["sounds"]
      if the milliseconds >= item 2 of tLine then
         auSoundFree item 1 of tLine
      else
         put tLine & return after tKeep
      end if
   end repeat
   put tKeep into sAu["sounds"]
   -- a pad that was tapped has its colour again
   repeat with i = 1 to 8
      if sAu["lit"][i] is not empty and the milliseconds >= sAu["lit"][i] then
         set the backgroundColor of graphic ("Pad" && i) of me to sAu["color"][i]
         put empty into sAu["lit"][i]
      end if
   end repeat
   -- an arpeggio: a note every 110 ms
   if sAu["arp"] is not empty and the milliseconds >= sAu["arpAt"] then
      put sAu["arp"] into tArp
      ssAuNote item (item tArp of "1,3,4,6,8,6,4,3,1") of kAuNotes, 0.25, 0.5
      put the milliseconds + 110 into sAu["arpAt"]
      if tArp >= 9 then
         put empty into sAu["arp"]
      else
         put tArp + 1 into sAu["arp"]
      end if
   end if
   if sAu["engine"] is empty then
      exit ssTick_audio
   end if
   -- the scope
   put auEngineWaveform(sAu["engine"], 64) into tPoints
   put the number of items of tPoints into tCount
   if tCount < 2 then
      exit ssTick_audio
   end if
   put sAu["scope"] into tRect
   put (item 2 of tRect + item 4 of tRect) / 2 into tMid
   put (item 4 of tRect - item 2 of tRect) / 2 into tHalf
   put (item 3 of tRect - item 1 of tRect) / (tCount - 1) into tStep
   repeat with i = 1 to tCount
      put round(item 1 of tRect + (i - 1) * tStep) & comma & round(tMid - item i of tPoints * tHalf) & return after tOut
   end repeat
   set the points of graphic "Scope" of me to tOut
   if sFrames mod 15 is 0 then
      put auEnginePeak(sAu["engine"]) into tPeak
      ssOut auBackendName() && "at" && auEngineSampleRate(sAu["engine"]) && "Hz," && auEngineSoundCount(sAu["engine"]) && \
            "sounds mixing; the meter reads" && format("%.2f", item 1 of tPeak) && "and" && format("%.2f", item 2 of tPeak) & "."
   end if
end ssTick_audio

command ssAct_audio pNumber
   local tNoise, tShapes, tAt
   switch pNumber
      case 1
         put "sine,square,sawtooth,triangle" into tShapes
         put itemOffset(sAu["shape"], tShapes) into tAt
         put item (tAt mod 4 + 1) of tShapes into sAu["shape"]
         set the label of button "Act 1" of me to "Wave:" && sAu["shape"]
         ssAuNote 440, 0.25, 0.5
         break
      case 2
         ssAuNote item 1 of kAuNotes, 0.2, 1.4
         ssAuNote item 3 of kAuNotes, 0.2, 1.4
         ssAuNote item 4 of kAuNotes, 0.2, 1.4
         break
      case 3
         put auSoundNoise(ssAuEngine(), "pink", 0.25) into tNoise
         auSoundStart tNoise
         auSoundStopWithFade tNoise, 0.5
         put tNoise & comma & the milliseconds + 800 & return after sAu["sounds"]
         break
      case 4
         get ssAuEngine()
         put 1 into sAu["arp"]
         put the milliseconds into sAu["arpAt"]
         break
   end switch
end ssAct_audio

-- =====================================================================
-- MidiXT: an octave of keys that send notes to the first MIDI output,
-- and what the first input plays

command ssOpen_midi
   local tRect, tL, tT, tR, tB, tW, i, tKey, tBlack, tWas
   put sMidi into tWas
   put empty into sMidi
   put tWas["out"] into sMidi["out"]
   put tWas["in"] into sMidi["in"]
   put tWas["asked"] into sMidi["asked"]
   put tWas["ports"] into sMidi["ports"]
   put tWas["log"] into sMidi["log"]
   put ssStageRect() into tRect
   put item 1 of tRect + 10 into tL
   put item 2 of tRect + 10 into tT
   put item 3 of tRect - 10 into tR
   put item 4 of tRect - 10 into tB
   put (tR - tL - 11 * 4) / 12 into tW
   put "2,4,7,9,11" into tBlack
   repeat with i = 1 to 12
      if i is among the items of tBlack then
         put ssShape("Key" && i, "roundrect", "#20243A") into tKey
         put "#20243A" into sMidi["color"][i]
      else
         put ssShape("Key" && i, "roundrect", "#F4F5FB") into tKey
         put "#F4F5FB" into sMidi["color"][i]
      end if
      set the roundRadius of tKey to 8
      set the lineSize of tKey to 1
      set the foregroundColor of tKey to ssColor("line")
      if i is among the items of tBlack then
         set the rect of tKey to round(tL + (i - 1) * (tW + 4)), tT, round(tL + (i - 1) * (tW + 4) + tW), round(tT + (tB - tT) * 0.62)
      else
         set the rect of tKey to round(tL + (i - 1) * (tW + 4)), tT, round(tL + (i - 1) * (tW + 4) + tW), tB
      end if
      put the rect of tKey into sMidi["key"][i]
   end repeat
   ssMidiSay
end ssOpen_midi

command ssClose_midi
   if sMidi["in"] is not empty then
      midiClose sMidi["in"]
   end if
   if sMidi["out"] is not empty then
      midiSend sMidi["out"], numToByte(176) & numToByte(123) & numToByte(0)
      midiClose sMidi["out"]
   end if
   put empty into sMidi
end ssClose_midi

private command ssMidiLog pLine
   put pLine & return before sMidi["log"]
   put line 1 to 3 of sMidi["log"] into sMidi["log"]
   ssMidiSay
end ssMidiLog

private command ssMidiSay
   local tHead
   if sMidi["ports"] is not empty then
      put sMidi["ports"] into tHead
   else if sMidi["asked"] then
      put "Waiting for the browser's answer about MIDI ..." into tHead
   else
      put "Tap a key: its MIDI bytes are made and read back. Connect asks the browser for your MIDI devices." into tHead
   end if
   ssOut tHead & return & sMidi["log"]
end ssMidiSay

-- Three bytes sent (where an output is open) and read as MIDI
private command ssMidiSend pStatus, pOne, pTwo
   local tBytes, tEvent, tWhere
   put numToByte(pStatus) & numToByte(pOne) & numToByte(pTwo) into tBytes
   put "made" into tWhere
   if sMidi["out"] is not empty then
      midiSend sMidi["out"], tBytes
      put "sent" into tWhere
   end if
   put midiDecode(tBytes) into tEvent
   ssMidiLog tWhere && ssHex(tBytes) & ":" && tEvent["kind"] & ", channel" && tEvent["channel"] & "," && tEvent["data1"] && tEvent["data2"]
end ssMidiSend

command ssPress_midi pX, pY
   local i
   repeat with i = 1 to 12
      if pX & comma & pY is within sMidi["key"][i] then
         put i into sMidi["down"]
         set the backgroundColor of graphic ("Key" && i) of me to ssColor("accent")
         ssMidiSend 144, 59 + i, 100
      end if
   end repeat
end ssPress_midi

command ssRelease_midi
   local i
   put sMidi["down"] into i
   if i is empty then
      exit ssRelease_midi
   end if
   put empty into sMidi["down"]
   set the backgroundColor of graphic ("Key" && i) of me to sMidi["color"][i]
   ssMidiSend 128, 59 + i, 0
end ssRelease_midi

-- The ports, once the browser has answered: the first of each is opened
private command ssMidiPorts
   local tIns, tOuts, tText
   put midiOutputPorts() into tOuts
   put midiInputPorts() into tIns
   if the number of elements of tOuts is 0 and the number of elements of tIns is 0 then
      if midiLastError() contains "ask again" then
         put true into sMidi["asked"]
         put empty into sMidi["ports"]
      else if midiLastError() is not empty then
         put false into sMidi["asked"]
         put "No MIDI here:" && midiLastError() into sMidi["ports"]
      else
         put false into sMidi["asked"]
         put "MIDI is allowed, and no device is plugged in." into sMidi["ports"]
      end if
      ssMidiSay
      exit ssMidiPorts
   end if
   put false into sMidi["asked"]
   if the number of elements of tOuts > 0 and sMidi["out"] is empty then
      put midiOpenOutput(0) into sMidi["out"]
      if sMidi["out"] is 0 then
         put empty into sMidi["out"]
      end if
   end if
   if the number of elements of tIns > 0 and sMidi["in"] is empty then
      put midiOpenInput(0) into sMidi["in"]
      if sMidi["in"] is 0 then
         put empty into sMidi["in"]
      end if
   end if
   put "Out:" into tText
   if the number of elements of tOuts > 0 then
      put space & tOuts[1] after tText
   else
      put " none" after tText
   end if
   put ". In:" after tText
   if the number of elements of tIns > 0 then
      put space & tIns[1] after tText
   else
      put " none" after tText
   end if
   put tText & "." into sMidi["ports"]
   ssMidiSay
end ssMidiPorts

command ssTick_midi
   local tEvents, tEvent
   -- the browser's answer is waited for, a look every half second
   if sMidi["asked"] and sFrames mod 30 is 0 then
      ssMidiPorts
   end if
   if sMidi["in"] is not empty then
      put midiPoll(sMidi["in"]) into tEvents
      repeat for each element tEvent in tEvents
         ssMidiLog "heard" && ssHex(tEvent["bytes"]) & ":" && tEvent["kind"] & ", channel" && tEvent["channel"] & "," && tEvent["data1"] && tEvent["data2"]
      end repeat
   end if
end ssTick_midi

command ssAct_midi pNumber
   switch pNumber
      case 1
         ssMidiPorts
         break
      case 2
         ssMidiSend 144, 60, 100
         ssMidiSend 144, 64, 100
         ssMidiSend 144, 67, 100
         break
      case 3
         ssMidiSend 176, 123, 0
         break
   end switch
end ssAct_midi

-- =====================================================================
-- GamepadXT: the first controller's sticks and buttons, as it is held

constant kGpButtons = "north,east,south,west,dpup,dpright,dpdown,dpleft,leftshoulder,rightshoulder"

command ssOpen_gamepad
   local tRect, tCx, tCy, tU, tName, tDot, tWas
   put sGp["virtual"] into tWas
   put empty into sGp
   put tWas into sGp["virtual"]
   if not gpStart() then
      throw "the controllers did not start:" && gpLastError()
   end if
   put ssStageRect() into tRect
   put (item 1 of tRect + item 3 of tRect) / 2 into tCx
   put (item 2 of tRect + item 4 of tRect) / 2 into tCy
   -- a unit that fits the pad's drawing, 10 wide and 5 high, in the stage
   put min(ssStageW() / 10.5, ssStageH() / 5.6) into tU
   put tU into sGp["u"]
   -- the body
   get ssShape("Pad Body", "roundrect", ssColor("surface"))
   set the roundRadius of graphic "Pad Body" of me to round(tU * 1.6)
   set the rect of graphic "Pad Body" of me to round(tCx - tU * 5), round(tCy - tU * 2.5), round(tCx + tU * 5), round(tCy + tU * 2.5)
   -- the sticks: a well and a dot in it
   ssGpWell "left", tCx - tU * 1.7, tCy + tU * 0.9
   ssGpWell "right", tCx + tU * 1.7, tCy + tU * 0.9
   -- the buttons: four at the right, four at the left, two on top
   ssGpButton "north", tCx + tU * 3.5, tCy - tU * 1.5, 0.42
   ssGpButton "east", tCx + tU * 4.2, tCy - tU * 0.8, 0.42
   ssGpButton "south", tCx + tU * 3.5, tCy - tU * 0.1, 0.42
   ssGpButton "west", tCx + tU * 2.8, tCy - tU * 0.8, 0.42
   ssGpButton "dpup", tCx - tU * 3.5, tCy - tU * 1.5, 0.36
   ssGpButton "dpright", tCx - tU * 2.8, tCy - tU * 0.8, 0.36
   ssGpButton "dpdown", tCx - tU * 3.5, tCy - tU * 0.1, 0.36
   ssGpButton "dpleft", tCx - tU * 4.2, tCy - tU * 0.8, 0.36
   ssGpButton "leftshoulder", tCx - tU * 1.4, tCy - tU * 1.7, 0.3
   ssGpButton "rightshoulder", tCx + tU * 1.4, tCy - tU * 1.7, 0.3
   set the width of graphic "Btn leftshoulder" of me to round(tU * 1.6)
   set the width of graphic "Btn rightshoulder" of me to round(tU * 1.6)
   put empty into sGp["log"]
   ssOut "Press a button on your controller: a browser shows a page a controller only after that." & return & \
         "No controller? Virtual pad plugs in one made of software."
end ssOpen_gamepad

private command ssGpWell pSide, pX, pY
   local tU
   put sGp["u"] into tU
   get ssShape("Well" && pSide, "oval", ssColor("stage"))
   set the rect of graphic ("Well" && pSide) of me to round(pX - tU), round(pY - tU), round(pX + tU), round(pY + tU)
   get ssShape("Stick" && pSide, "oval", ssColor("accent"))
   set the rect of graphic ("Stick" && pSide) of me to round(pX - tU * 0.45), round(pY - tU * 0.45), round(pX + tU * 0.45), round(pY + tU * 0.45)
   put round(pX) & comma & round(pY) into sGp["home"][pSide]
end ssGpWell

private command ssGpButton pName, pX, pY, pSize
   local tU
   put sGp["u"] into tU
   get ssShape("Btn" && pName, "oval", ssColor("line"))
   set the rect of graphic ("Btn" && pName) of me to round(pX - tU * pSize), round(pY - tU * pSize), round(pX + tU * pSize), round(pY + tU * pSize)
end ssGpButton

command ssClose_gamepad
   if sGp["virtual"] is not empty then
      gpVirtualDetach sGp["virtual"]
   end if
   gpStop
   put empty into sGp
end ssClose_gamepad

command ssTick_gamepad
   local tPad, tSide, tStick, tHome, tName, tEvents, tT, tPressed
   -- the virtual pad plays itself: its sticks go round, its buttons in turn
   if sGp["virtual"] is not empty then
      put the milliseconds / 1000 into tT
      get gpVirtualSetAxis(sGp["virtual"], "leftx", cos(tT * 2))
      get gpVirtualSetAxis(sGp["virtual"], "lefty", sin(tT * 2))
      get gpVirtualSetAxis(sGp["virtual"], "rightx", cos(tT * 3) * 0.6)
      get gpVirtualSetAxis(sGp["virtual"], "righty", sin(tT * 1.3) * 0.9)
      put item (trunc(tT * 2.5) mod 10 + 1) of kGpButtons into tPressed
      if tPressed is not sGp["pressed"] then
         if sGp["pressed"] is not empty then
            get gpVirtualSetButton(sGp["virtual"], sGp["pressed"], false)
         end if
         get gpVirtualSetButton(sGp["virtual"], tPressed, true)
         put tPressed into sGp["pressed"]
      end if
   end if
   get gpPoll()
   put gpEvents() into tEvents
   if tEvents is not empty then
      put tEvents & return before sGp["log"]
      put line 1 to 2 of sGp["log"] into sGp["log"]
   end if
   if gpPadCount() is 0 then
      exit ssTick_gamepad
   end if
   put gpPadAt(0) into tPad
   if tPad is 0 then
      put gpPadAt(1) into tPad
   end if
   repeat for each item tSide in "left,right"
      put gpPadStick(tPad, tSide) into tStick
      put sGp["home"][tSide] into tHome
      set the loc of graphic ("Stick" && tSide) of me to round(item 1 of tHome + item 1 of tStick * sGp["u"] * 0.55), \
            round(item 2 of tHome + item 2 of tStick * sGp["u"] * 0.55)
   end repeat
   repeat for each item tName in kGpButtons
      if gpPadButton(tPad, tName) then
         set the backgroundColor of graphic ("Btn" && tName) of me to ssColor("accent")
      else
         set the backgroundColor of graphic ("Btn" && tName) of me to ssColor("line")
      end if
   end repeat
   if sFrames mod 10 is 0 then
      ssOut gpPadName(tPad) && "(" & gpPadType(tPad) & ")," && gpPadCount() && "connected." & return & sGp["log"]
   end if
end ssTick_gamepad

command ssAct_gamepad pNumber
   local tPad
   switch pNumber
      case 1
         if sGp["virtual"] is empty then
            put gpVirtualAttach("Web Pad") into sGp["virtual"]
         end if
         break
      case 2
         if gpPadCount() is 0 then
            ssOut "No controller to rumble yet."
            exit ssAct_gamepad
         end if
         put gpPadAt(0) into tPad
         if tPad is 0 then
            put gpPadAt(1) into tPad
         end if
         if gpPadRumble(tPad, 0.6, 1, 300) then
            put "rumble,0.6,1,300 ms" & return before sGp["log"]
         else
            put "this controller does not rumble" & return before sGp["log"]
         end if
         break
      case 3
         if sGp["virtual"] is not empty then
            gpVirtualDetach sGp["virtual"]
            put empty into sGp["virtual"]
            put empty into sGp["pressed"]
         end if
         break
   end switch
end ssAct_gamepad

-- =====================================================================
-- DataChannelXT: two peers in this one page, joined as two computers
-- would be, with this script carrying what a server would between them

command ssOpen_datachannel
   local tRect, tL, tT, tR, tB, tName, tField, tMid, tWas
   put sDc into tWas
   put empty into sDc
   -- (a connection made is kept while the stage is made again)
   if tWas["a"] is not empty then
      put tWas into sDc
   end if
   put ssStageRect() into tRect
   put item 1 of tRect + 8 into tL
   put item 2 of tRect + 8 into tT
   put item 3 of tRect - 8 into tR
   put item 4 of tRect - 8 into tB
   repeat for each item tName in "A,B"
      put ssWords("Peer" && tName, empty, 13, "text") into tField
      set the opaque of tField to true
      set the backgroundColor of tField to ssColor("surface")
      set the margins of tField to 10
   end repeat
   -- side by side, or one above the other where it is narrow
   if tR - tL >= 480 then
      put (tL + tR) div 2 into tMid
      set the rect of field "Peer A" of me to tL, tT, tMid - 4, tB
      set the rect of field "Peer B" of me to tMid + 4, tT, tR, tB
   else
      put (tT + tB) div 2 into tMid
      set the rect of field "Peer A" of me to tL, tT, tR, tMid - 4
      set the rect of field "Peer B" of me to tL, tMid + 4, tR, tB
   end if
   if sDc["a"] is empty then
      put "Peer A" & return & "Not connected." into sDc["logA"]
      put "Peer B" & return & "Not connected." into sDc["logB"]
      ssOut "Connect joins the two peers: the same calls join two computers anywhere."
   end if
   ssDcShow
end ssOpen_datachannel

private command ssDcShow
   set the text of field "Peer A" of me to sDc["logA"]
   set the text of field "Peer B" of me to sDc["logB"]
   set the textStyle of line 1 of field "Peer A" of me to "bold"
   set the textStyle of line 1 of field "Peer B" of me to "bold"
end ssDcShow

private command ssDcLog pPeer, pLine
   put return & pLine after sDc["log" & pPeer]
   -- the name and the newest lines
   if the number of lines of sDc["log" & pPeer] > 9 then
      delete line 2 of sDc["log" & pPeer]
   end if
end ssDcLog

private command ssDcHangUp
   if sDc["a"] is not empty then
      get dcClosePeer(sDc["a"])
      get dcClosePeer(sDc["b"])
      dcFreePeer sDc["a"]
      dcFreePeer sDc["b"]
   end if
   put empty into sDc["a"]
   put empty into sDc["b"]
   put empty into sDc["chanA"]
   put empty into sDc["chanB"]
   put false into sDc["open"]
end ssDcHangUp

command ssClose_datachannel
   ssDcHangUp
   put empty into sDc
end ssClose_datachannel

command ssTick_datachannel
   local tEvents, tEvent, tFrom, tTo, tToName, tFromName, tText
   if sDc["a"] is empty then
      exit ssTick_datachannel
   end if
   put dcPoll() into tEvents
   if the number of elements of tEvents is 0 then
      exit ssTick_datachannel
   end if
   repeat for each element tEvent in tEvents
      put tEvent["peer"] into tFrom
      if tEvent["channel"] is not empty and tEvent["channel"] is not 0 and tFrom is empty then
         put dcChannelPeer(tEvent["channel"]) into tFrom
      end if
      if tFrom is sDc["a"] then
         put "A" into tFromName
         put "B" into tToName
         put sDc["b"] into tTo
      else
         put "B" into tFromName
         put "A" into tToName
         put sDc["a"] into tTo
      end if
      switch tEvent["name"]
         case "dcLocalDescription"
         case "dcLocalDescriptionReady"
            -- what a server would carry: this peer's offer or answer
            get dcSetRemoteDescription(tTo, tEvent["sdp"], tEvent["sdpType"])
            ssDcLog tFromName, "made its" && tEvent["sdpType"] && "(" & the number of chars of tEvent["sdp"] && "chars)"
            ssDcLog tToName, "took" && tFromName & "'s" && tEvent["sdpType"]
            break
         case "dcLocalCandidate"
            get dcAddRemoteCandidate(tTo, tEvent["candidate"], tEvent["mid"])
            add 1 to sDc["candidates"]
            break
         case "dcChannelIncoming"
            if tFrom is sDc["b"] and sDc["chanB"] is empty then
               put tEvent["channel"] into sDc["chanB"]
               ssDcLog "B", "was offered the channel" && quote & dcChannelLabel(sDc["chanB"]) & quote
            end if
            break
         case "dcChannelOpen"
            if tEvent["channel"] is sDc["chanA"] then
               put true into sDc["open"]
               ssDcLog "A", "the channel is open (" & sDc["candidates"] && "network paths tried)"
               ssOut "Joined in" && the milliseconds - sDc["began"] && "ms. Type a message and press Send, or Ping."
            else
               ssDcLog "B", "the channel is open"
            end if
            break
         case "dcMessage"
            put tEvent["text"] into tText
            if tEvent["channel"] is sDc["chanB"] then
               -- B answers what it hears
               if tText begins with "ping " then
                  get dcSendText(sDc["chanB"], "pong" && word 2 of tText)
               else
                  ssDcLog "B", "heard:" && tText
                  get dcSendText(sDc["chanB"], "You said" && quote & tText & quote && "(" & the number of chars of tText && "letters)")
               end if
            else if tText begins with "pong " then
               add 1 to sDc["pongs"]
               if sDc["pongs"] >= 20 then
                  ssDcLog "A", "20 pings there and back in" && the milliseconds - word 2 of tText && "ms"
                  ssOut "Twenty messages went to B and twenty came back in" && the milliseconds - word 2 of tText && "ms."
               else
                  get dcSendText(sDc["chanA"], "ping" && word 2 of tText)
               end if
            else
               ssDcLog "A", "heard:" && tText
            end if
            break
      end switch
   end repeat
   ssDcShow
end ssTick_datachannel

command ssAct_datachannel pNumber
   local tText
   switch pNumber
      case 1
         ssDcHangUp
         get dcInit()
         put "Peer A" into sDc["logA"]
         put "Peer B" into sDc["logB"]
         put 0 into sDc["candidates"]
         put the milliseconds into sDc["began"]
         put dcCreatePeer(empty) into sDc["a"]
         put dcCreatePeer(empty) into sDc["b"]
         if sDc["a"] is 0 or sDc["b"] is 0 then
            put empty into sDc["a"]
            throw "no peer:" && dcLastError()
         end if
         put dcCreateChannel(sDc["a"], "chat") into sDc["chanA"]
         ssDcLog "A", "made a channel," && quote & "chat" & quote
         ssOut "Joining ..."
         ssDcShow
         break
      case 2
         if not sDc["open"] then
            ssOut "Press Connect first."
            exit ssAct_datachannel
         end if
         put field "Input" of me into tText
         if tText is empty then
            put "Hello from peer A" into tText
         end if
         get dcSendText(sDc["chanA"], tText)
         ssDcLog "A", "sent:" && tText
         ssDcShow
         break
      case 3
         if not sDc["open"] then
            ssOut "Press Connect first."
            exit ssAct_datachannel
         end if
         put 0 into sDc["pongs"]
         get dcSendText(sDc["chanA"], "ping" && the milliseconds)
         break
      case 4
         ssDcHangUp
         ssDcLog "A", "hung up"
         ssDcLog "B", "hung up"
         ssDcShow
         ssOut "Hung up."
         break
   end switch
end ssAct_datachannel

-- =====================================================================
-- SodiumXT: a message hashed as it is typed, sealed, opened and signed

command ssOpen_sodium
   sxInit
   if sSx["key"] is empty then
      put sxRandomBytes(32) into sSx["key"]
   end if
   if field "Input" of me is empty then
      set the text of field "Input" of me to "Meet me at the old oak at noon."
      set the visible of field "Input Hint" of me to false
   end if
   ssSxShow
   ssOut "Type in the box: the fingerprint follows every letter."
end ssOpen_sodium

command ssClose_sodium
   put empty into sSx
end ssClose_sodium

command ssInput_sodium
   -- what was sealed and signed was another message's
   put empty into sSx["box"]
   put empty into sSx["opened"]
   put empty into sSx["signature"]
   put empty into sSx["verdict"]
   ssSxShow
end ssInput_sodium

private function ssSxMessage
   return textEncode(field "Input" of me, "UTF-8")
end ssSxMessage

private command ssSxShow
   local tHtml
   put ssLine("The message's fingerprint (BLAKE2b, 256 bits)", ssHex(sxHash(ssSxMessage(), 32), 32)) into tHtml
   put ssLine("A secret key, made at random", ssHex(sSx["key"], 32)) after tHtml
   if sSx["box"] is not empty then
      put ssLine("Sealed with the key (XSalsa20-Poly1305)", ssHex(sSx["box"], 44)) after tHtml
   end if
   if sSx["opened"] is not empty then
      put ssLine("Opened with the key", sSx["opened"]) after tHtml
   end if
   if sSx["signature"] is not empty then
      put ssLine("Signed (Ed25519)", ssHex(sSx["signature"], 64)) after tHtml
   end if
   if sSx["verdict"] is not empty then
      put ssLine("Checked", sSx["verdict"]) after tHtml
   end if
   ssPaper tHtml
end ssSxShow

command ssAct_sodium pNumber
   local tPublic, tSecret, tBad, tError, tOpened
   switch pNumber
      case 1
         put sxSecretBox(ssSxMessage(), sSx["key"]) into sSx["box"]
         put empty into sSx["opened"]
         ssOut "Sealed:" && the number of bytes of sSx["box"] && "bytes, 40 more than the message (a nonce and a tag)."
         break
      case 2
         if sSx["box"] is empty then
            ssOut "Press Encrypt first."
            exit ssAct_sodium
         end if
         put textDecode(sxSecretBoxOpen(sSx["box"], sSx["key"]), "UTF-8") into sSx["opened"]
         ssOut "Opened: the key fits, and the box was not touched."
         break
      case 3
         sxSignKeypair tPublic, tSecret
         put tPublic into sSx["public"]
         put sxSignDetached(ssSxMessage(), tSecret) into sSx["signature"]
         if sxSignVerifyDetached(sSx["signature"], ssSxMessage(), tPublic) then
            put "The signature is the key's, and the message is unchanged." into sSx["verdict"]
         else
            put "The signature does not fit." into sSx["verdict"]
         end if
         ssOut "Signed with a new key pair: anyone with the public half can check it."
         break
      case 4
         -- one letter changed: the signature no longer fits, and a box
         -- with one byte changed does not open
         if sSx["signature"] is empty or sSx["box"] is empty then
            ssOut "Press Encrypt and Sign first, then Tamper changes one byte of each."
            exit ssAct_sodium
         end if
         if sxSignVerifyDetached(sSx["signature"], ssSxMessage() & "!", sSx["public"]) then
            put "A changed message still passed: that would be a bug." into sSx["verdict"]
         else
            put "With one letter added, the signature is refused." into sSx["verdict"]
         end if
         put sSx["box"] into tBad
         put numToByte((byteToNum(byte -1 of tBad) + 1) mod 256) into byte -1 of tBad
         put empty into tOpened
         try
            put sxSecretBoxOpen(tBad, sSx["key"]) into tOpened
         catch tError
         end try
         if tOpened is empty then
            put " With one byte of the box changed, it does not open." after sSx["verdict"]
         else
            put " A changed box opened: that would be a bug." after sSx["verdict"]
         end if
         ssOut "Tampered with, and caught both times."
         break
   end switch
   ssSxShow
end ssAct_sodium

-- =====================================================================
-- CoinXT: a wallet's words, and the Bitcoin and Ethereum addresses that
-- follow from them

command ssOpen_coin
   cxCheckABI
   if sCx["words"] is empty then
      ssCxNew
   end if
   ssCxShow
   ssOut "A wallet made here is for looking at: never keep money on keys a web page showed you."
end ssOpen_coin

command ssClose_coin
   put empty into sCx
end ssClose_coin

private command ssCxNew
   put cxMnemonicFromEntropy(randomBytes(16)) into sCx["words"]
   put cxHdFromSeed(cxMnemonicToSeed(sCx["words"], empty)) into sCx["master"]
   put 0 into sCx["index"]
   put empty into sCx["signature"]
end ssCxNew

private command ssCxShow
   local tHtml, tNode, tEth
   put ssLine("Twelve words (BIP-39): the whole wallet", sCx["words"]) into tHtml
   put cxHdDerivePath(sCx["master"], "m/84'/0'/0'/0/" & sCx["index"]) into tNode
   put tNode into sCx["node"]
   put ssLine("Bitcoin address" && sCx["index"] && "(m/84'/0'/0'/0/" & sCx["index"] & ")", cxBtcAddressP2WPKH(tNode["pubkey"])) after tHtml
   put cxHdDerivePath(sCx["master"], "m/44'/60'/0'/0/" & sCx["index"]) into tNode
   put cxEthAddress(tNode["pubkey"]) into tEth
   put ssLine("Ethereum address" && sCx["index"] && "(m/44'/60'/0'/0/" & sCx["index"] & ")", tEth) after tHtml
   if sCx["signature"] is not empty then
      put ssLine("The message, signed by the Bitcoin key (Schnorr, BIP-340)", ssHex(sCx["signature"], 64)) after tHtml
      put ssLine("Checked", sCx["verdict"]) after tHtml
   end if
   ssPaper tHtml
end ssCxShow

command ssInput_coin
   put empty into sCx["signature"]
   ssCxShow
end ssInput_coin

command ssAct_coin pNumber
   local tDigest, tText, tStart
   switch pNumber
      case 1
         put the milliseconds into tStart
         ssCxNew
         ssCxShow
         ssOut "A new wallet, its seed stretched from the words by 2048 rounds of PBKDF2, in" && the milliseconds - tStart && "ms."
         break
      case 2
         add 1 to sCx["index"]
         put empty into sCx["signature"]
         ssCxShow
         ssOut "The same words give every address: number" && sCx["index"] & "."
         break
      case 3
         put field "Input" of me into tText
         if tText is empty then
            put "I own this address" into tText
            set the text of field "Input" of me to tText
            set the visible of field "Input Hint" of me to false
         end if
         put cxSha256(textEncode(tText, "UTF-8")) into tDigest
         put cxSchnorrSign(sCx["node"]["seckey"], tDigest, randomBytes(32)) into sCx["signature"]
         -- (the node shown last is Ethereum's: the Bitcoin key again)
         put cxHdDerivePath(sCx["master"], "m/84'/0'/0'/0/" & sCx["index"]) into sCx["node"]
         put cxSchnorrSign(sCx["node"]["seckey"], tDigest, randomBytes(32)) into sCx["signature"]
         if cxSchnorrVerify(cxXOnlyPubkey(sCx["node"]["seckey"]), tDigest, sCx["signature"]) then
            put "The signature is this key's." into sCx["verdict"]
         else
            put "The signature does not fit." into sCx["verdict"]
         end if
         ssCxShow
         ssOut "Signed and checked."
         break
   end switch
end ssAct_coin

-- =====================================================================
-- BarcodeXT: what is typed as a barcode, and the barcode read back

command ssOpen_barcode
   if sBc["format"] is empty then
      put "QR Code" into sBc["format"]
   end if
   if field "Input" of me is empty then
      set the text of field "Input" of me to "https://openxtalk.org/"
      set the visible of field "Input Hint" of me to false
   end if
   ssBcShow
end ssOpen_barcode

command ssClose_barcode
   put empty into sBc
end ssClose_barcode

command ssInput_barcode
   ssBcShow
end ssInput_barcode

private command ssBcShow
   local tText, tSmall, tScale, tPicture, tFound, tStart
   put field "Input" of me into tText
   if tText is empty then
      put "xTalk" into tText
   end if
   put the milliseconds into tStart
   -- at one pixel a square first, to find the biggest that fits the stage
   put bcCreate(tText, sBc["format"], 1) into tSmall
   if tSmall["width"] is empty then
      ssOut sBc["format"] && "cannot hold that:" && bcLastError()
      exit ssBcShow
   end if
   put max(1, min((ssStageW() - 16) div tSmall["width"], (ssStageH() - 16) div tSmall["height"])) into tScale
   put min(tScale, 12) into tScale
   put bcCreate(tText, sBc["format"], tScale) into tPicture
   lock screen
   ssView tPicture["width"], tPicture["height"]
   set the imageData of image "View" of me to tPicture["imageData"]
   unlock screen
   -- and read back out of its own picture
   put bcRead(tPicture["imageData"], tPicture["width"], tPicture["height"]) into tFound
   if the number of elements of tFound > 0 then
      ssOut "Made and read back in" && the milliseconds - tStart && "ms:" && tFound[1]["format"] & "," && \
            tPicture["width"] && "by" && tPicture["height"] && "pixels." & return & "It says:" && tFound[1]["text"]
   else
      ssOut "Made in" && the milliseconds - tStart && "ms; too small here to read back."
   end if
end ssBcShow

command ssAct_barcode pNumber
   put item pNumber of ssInfoItem("barcode", 5) into sBc["format"]
   ssBcShow
end ssAct_barcode

-- =====================================================================
-- WebPXT: a picture made in script, written as WebP at a quality, and
-- what is read back

command ssOpen_webp
   local tSize
   if sWp["quality"] is empty then
      put 60 into sWp["quality"]
   end if
   put ssViewSize(320) into tSize
   if item 1 of tSize is not sWp["w"] or item 2 of tSize is not sWp["h"] then
      put item 1 of tSize into sWp["w"]
      put item 2 of tSize into sWp["h"]
      put ssWpPicture(sWp["w"], sWp["h"]) into sWp["pixels"]
   end if
   ssView sWp["w"], sWp["h"]
   ssWpShow
end ssOpen_webp

command ssClose_webp
   put empty into sWp
end ssClose_webp

-- pCount pixels of one colour (four bytes a pixel, the first unused)
private function ssWpRun pRed, pGreen, pBlue, pCount
   local tRun, tOut
   if pCount <= 0 then
      return empty
   end if
   put numToByte(255) & numToByte(pRed) & numToByte(pGreen) & numToByte(pBlue) into tRun
   repeat while the number of bytes of tRun < pCount * 4
      put tRun after tRun
   end repeat
   return byte 1 to pCount * 4 of tRun
end ssWpRun

-- A sunset: a sky that fades, a sun, hills in bands, stars. Row by row,
-- in runs of one colour, so that script draws it quickly
private function ssWpPicture pW, pH
   local tData, tY, tF, tRow, tSunX, tSunY, tSunR, tD, tHalf, tHorizon, tBand, tX, tStar, tEdge
   put round(pW * 0.62) into tSunX
   put round(pH * 0.52) into tSunY
   put round(pH * 0.2) into tSunR
   put round(pH * 0.68) into tHorizon
   repeat with tY = 0 to pH - 1
      if tY < tHorizon then
         -- the sky: night blue down to orange
         put tY / tHorizon into tF
         put ssWpRun(round(24 + 230 * tF * tF), round(20 + 120 * tF), round(70 + 40 * (1 - tF)), pW) into tRow
         put abs(tY - tSunY) into tD
         if tD < tSunR then
            put round(sqrt(tSunR * tSunR - tD * tD)) into tHalf
            put ssWpRun(255, 236, round(150 + 60 * tF), 2 * tHalf) into byte (tSunX - tHalf) * 4 + 1 to (tSunX + tHalf) * 4 of tRow
         end if
         if tY mod 7 is 3 and tY < tHorizon * 0.5 then
            put (tY * 37) mod pW into tStar
            put ssWpRun(255, 255, 240, 1) into byte tStar * 4 + 1 to tStar * 4 + 4 of tRow
         end if
      else
         -- the hills: darker bands, each with a slanted edge
         put (tY - tHorizon) div max(1, (pH - tHorizon) div 4) into tBand
         put (tY * 3 + tBand * 61) mod pW into tEdge
         put ssWpRun(40 - tBand * 8, 30 + tBand * 4, 60 - tBand * 10, tEdge) & \
               ssWpRun(60 - tBand * 10, 40 - tBand * 4, 80 - tBand * 14, pW - tEdge) into tRow
      end if
      -- grain: three specks a row, always the same ones, which a lossless
      -- file keeps to the pixel and a lossy one smooths away
      repeat with tX = 1 to 3
         put (tY * 7919 + tX * 104729) mod pW into tStar
         put ssWpRun(90 + (tY * 31 + tX * 57) mod 160, 90 + (tY * 17 + tX * 91) mod 160, 90 + (tY * 53 + tX * 29) mod 160, 1) \
               into byte tStar * 4 + 1 to tStar * 4 + 4 of tRow
      end repeat
      put tRow after tData
   end repeat
   return tData
end ssWpPicture

private command ssWpShow
   local tStart, tFile, tBack, tKind, tRaw, tTook
   put the milliseconds into tStart
   if sWp["quality"] is "lossless" then
      put wpEncodeLossless(sWp["pixels"], empty, sWp["w"], sWp["h"]) into tFile
      put "lossless" into tKind
   else
      put wpEncode(sWp["pixels"], empty, sWp["w"], sWp["h"], sWp["quality"]) into tFile
      put "quality" && sWp["quality"] into tKind
   end if
   put the milliseconds - tStart into tTook
   if tFile is empty then
      ssOut "Not written:" && wpLastError()
      exit ssWpShow
   end if
   put tFile into sWp["file"]
   put wpDecode(tFile) into tBack
   set the imageData of image "View" of me to tBack["imageData"]
   put sWp["w"] * sWp["h"] * 3 into tRaw
   ssOut "WebP," && tKind & ":" && ssThousands(the number of bytes of tFile) && "bytes for" && sWp["w"] && "by" && sWp["h"] && \
         "pixels (" & ssThousands(tRaw) && "bytes unpacked):" && format("%.1f", tRaw / the number of bytes of tFile) && \
         "times smaller. Written in" && tTook && "ms." & return & "The picture shown is the file, read back."
end ssWpShow

command ssAct_webp pNumber
   local tPath
   switch pNumber
      case 1
         if sWp["quality"] is "lossless" then
            put 90 into sWp["quality"]
         else
            put max(0, sWp["quality"] - 20) into sWp["quality"]
         end if
         ssWpShow
         break
      case 2
         if sWp["quality"] is "lossless" then
            put 100 into sWp["quality"]
         else
            put min(100, sWp["quality"] + 20) into sWp["quality"]
         end if
         ssWpShow
         break
      case 3
         put "lossless" into sWp["quality"]
         ssWpShow
         break
      case 4
         put ssSave("sunset.webp", sWp["file"]) into tPath
         if tPath is not empty then
            ssOut "Saved" && tPath & "."
         end if
         break
   end switch
end ssAct_webp

-- A file for the visitor: a download in a browser, a file they choose
-- on a desktop. The path it went to, or empty
private function ssSave pName, pData
   local tPath
   if ssOnWeb() then
      put specialFolderPath("downloads") & slash & pName into tPath
   else
      ask file "Save" && pName && "as" with pName
      if it is empty then
         return empty
      end if
      put it into tPath
   end if
   put pData into URL ("binfile:" & tPath)
   return tPath
end ssSave

-- =====================================================================
-- XlsXT: a table written as an Excel workbook, with a total and a
-- chart, and read back

command ssOpen_xlsx
   local tField
   if sXl["table"] is empty then
      put "Month" & tab & "Units" & tab & "Price" & return & \
            "January" & tab & "12" & tab & "9.5" & return & \
            "February" & tab & "7" & tab & "10.25" & return & \
            "March" & tab & "15" & tab & "9.75" into sXl["table"]
   end if
   ssPaper empty
   put the long id of field "Paper" of me into tField
   set the tabStops of tField to max(90, (ssStageW() - 28) div 3)
   set the textSize of tField to 15
   ssXlShow
   ssOut "Make .xlsx writes this table as a real .xlsx file, then reads the file back."
end ssOpen_xlsx

command ssClose_xlsx
   if sXl["path"] is not empty then
      if there is a file sXl["path"] then
         delete file sXl["path"]
      end if
   end if
   put empty into sXl
end ssClose_xlsx

private command ssXlShow
   local tField
   put the long id of field "Paper" of me into tField
   set the text of tField to sXl["table"]
   set the textStyle of line 1 of tField to "bold"
   set the textColor of tField to ssColor("text")
end ssXlShow

private command ssXlMake
   local tPath, tBook, tSheet, tBold, tRows, tChart, tSum, tLine, tReader, tBack, tCells
   put the temporary folder & "/suite-showcase.xlsx" into tPath
   put xlWorkbookNew(tPath) into tBook
   if tBook is 0 then
      throw "no workbook:" && xlLastError()
   end if
   put xlWorkbookAddSheet(tBook, "Sales") into tSheet
   put xlWorkbookAddFormat(tBook) into tBold
   xlFormatSetBold tBold, true
   put the number of lines of sXl["table"] into tRows
   put xlSheetWriteGrid(tSheet, 1, 1, sXl["table"], "numbers", 0) into tCells
   set the itemDelimiter to tab
   repeat with tLine = 1 to 3
      xlSheetWriteText tSheet, 1, tLine, item tLine of line 1 of sXl["table"], tBold
   end repeat
   put 0 into tSum
   repeat with tLine = 2 to tRows
      add item 2 of line tLine of sXl["table"] to tSum
   end repeat
   set the itemDelimiter to comma
   xlSheetWriteText tSheet, tRows + 1, 1, "Total", tBold
   xlSheetWriteFormulaValue tSheet, tRows + 1, 2, "=SUM(B2:B" & tRows & ")", tSum, 0
   put xlWorkbookAddChart(tBook, "column") into tChart
   get xlChartAddSeries(tChart, xlRangeFormula("Sales", 2, 1, tRows, 1), xlRangeFormula("Sales", 2, 2, tRows, 2))
   xlSheetInsertChart tSheet, 2, 5, tChart, 1, 1
   if not xlWorkbookClose(tBook) then
      throw "not written:" && xlLastError()
   end if
   put tPath into sXl["path"]
   -- read back
   put xlReadOpen(tPath) into tReader
   if tReader is 0 then
      throw "not read back:" && xlLastError()
   end if
   get xlReadLoad(tReader, 1)
   put xlReadGrid(tReader, 1, 1, 1, tRows, 3) into tBack
   ssOut "Written:" && ssThousands(the number of bytes of URL ("binfile:" & tPath)) && "bytes," && tCells && "cells, a total and a chart." & return & \
         "Read back: sheet" && quote & xlReadSheetName(tReader, 1) & quote & ", B" & tRows + 1 && "is" && \
         xlReadCellFormula(tReader, 1, tRows + 1, 2) && "=" && xlReadCellNumber(tReader, 1, tRows + 1, 2) & \
         "; the table came back" && ssXlSame(tBack is sXl["table"]) & "."
   xlReadClose tReader
end ssXlMake

private function ssXlSame pSame
   if pSame then
      return "the same"
   end if
   return "changed"
end ssXlSame

command ssAct_xlsx pNumber
   local tPath, tMonths
   switch pNumber
      case 1
         ssXlMake
         break
      case 2
         put "April,May,June,July,August,September,October,November,December" into tMonths
         if the number of lines of sXl["table"] - 3 > the number of items of tMonths then
            ssOut "That is the whole year."
            exit ssAct_xlsx
         end if
         put return & item (the number of lines of sXl["table"] - 3) of tMonths & tab & 5 + random(15) & tab & \
               (36 + random(8)) / 4 after sXl["table"]
         -- (the file made before is not this table any more)
         if sXl["path"] is not empty and there is a file sXl["path"] then
            delete file sXl["path"]
         end if
         put empty into sXl["path"]
         ssXlShow
         break
      case 3
         if sXl["path"] is empty then
            ssXlMake
         end if
         put ssSave("suite-showcase.xlsx", URL ("binfile:" & sXl["path"])) into tPath
         if tPath is not empty then
            ssOut "Saved" && tPath & ": open it in Excel, Numbers or LibreOffice."
         end if
         break
   end switch
end ssAct_xlsx

-- =====================================================================
-- SpellXT: what is typed checked as it is typed, the words the dictionary
-- does not have marked, and what each may have been. The extension brings
-- no dictionary (a stack downloads the one it needs), and this stack
-- fetches nothing, so the demo writes a small one of its own

command ssOpen_spell
   if sSp["speller"] is empty then
      put ssSpOpen() into sSp["speller"]
   end if
   if field "Input" of me is empty then
      set the text of field "Input" of me to ssSpSample()
      set the visible of field "Input Hint" of me to false
   end if
   ssSpShow empty
end ssOpen_spell

command ssClose_spell
   if sSp["speller"] is not empty then
      spellClose sSp["speller"]
   end if
   put empty into sSp
end ssClose_spell

command ssInput_spell
   ssSpShow empty
end ssInput_spell

private function ssSpSample
   return "I beleive the quick brwon fox recieved a leter from my freind."
end ssSpSample

-- The demo's dictionary: common words, each with the letters of the
-- endings it takes (ssSpRules)
private function ssSpWords
   local tWords
   put "a I the an and or but if then else of to in on at by for with from up down out over under into onto " into tWords
   put "off as is am are was were be been being it its he she they them his her hers their theirs you your " after tWords
   put "yours we us our ours my mine me him this that these those there here who whom whose which what when " after tWords
   put "where why how not no yes so too very just only also even still yet again ever never always often " after tWords
   put "sometimes soon now today tomorrow yesterday can could will would shall should may might must do does " after tWords
   put "did done doing have has had having all any both each every few many more most much some such one two " after tWords
   put "three four five six seven eight nine ten first second/S third last next other/S another same own " after tWords
   put "than because while until before after since about above across against along among around behind " after tWords
   put "below beneath beside between beyond during except inside near/RT outside past through toward towards " after tWords
   put "upon without don't can't won't isn't didn't doesn't I'm I've you're we're they're it's that's let's " after tWords
   put "word/S letter/S text/S sentence/S book/SDG page/S line/SDG list/SDG stack/SDG card/S field/S " after tWords
   put "button/S script/S computer/S program/S mouse mice key/S screen/S window/S picture/S color/SDG " after tWords
   put "colour/SDG number/SDG name/SDG file/SDG folder/S message/S mistake/S dictionary/S language/S " after tWords
   put "question/S answer/SDG idea/S thing/S people person/S man men woman women child children friend/SL " after tWords
   put "family/S dog/S cat/S fox/S horse/S bird/S fish/S tree/S flower/S garden/S house/S home/S door/S " after tWords
   put "room/S table/S chair/S street/S road/S town/S city/S country/S world/S school/S teacher/S student/S " after tWords
   put "job/S office/S day/S week/SL month/SL year/SL hour/S minute/S morning/S evening/S night/S summer/S " after tWords
   put "winter/S autumn/S time/S weather rain/SDG snow/SDG wind/S sun/S moon/S star/S sky/S sea/S river/S " after tWords
   put "mountain/S island/S food/S bread water milk tea/S coffee/S apple/S cake/S dinner/S lunch/S " after tWords
   put "breakfast/S music song/S game/S ball/S web internet browser/S email/S library/S address/SDG " after tWords
   put "calendar/S government/S restaurant/S neighbor/S neighbour/S look/SDG call/SDG ask/SDG need/SDG " after tWords
   put "want/SDG like/SDG love/SDG live/SDG move/SDG walk/SDG talk/SDG jump/SDG start/SDG open/SDG close/SDG " after tWords
   put "help/SDG learn/SDG show/SDG turn/SDG use/SDG change/SDG receive/SDG believe/SDG achieve/SDG type/SDG " after tWords
   put "check/SDG correct/SDGL add/SDG wait/SDG watch/SDG wash/SDG try/SDG carry/SDG study/SDG visit/SDG " after tWords
   put "happen/SDG remember/SDG finish/SDG hope/SDG thank/SDG play/SDGR work/SDGR spell/SDGR paint/SDGR " after tWords
   put "build/SGR built cook/SDG travel/S go goes went gone going come comes came coming get gets got " after tWords
   put "getting make makes made making take takes took taken taking give gives gave given giving see sees " after tWords
   put "saw seen seeing know knows knew known knowing think thinks thought thinking say says said saying " after tWords
   put "tell tells told telling find finds found finding read reads reading write writes wrote written " after tWords
   put "writing run runs ran running sit sits sat sitting put puts putting let lets eat eats ate eaten " after tWords
   put "eating drink drinks drank drinking sleep sleeps slept sleeping buy buys bought buying bring brings " after tWords
   put "brought bringing send sends sent sending speak speaks spoke spoken speaking hear hears heard hearing " after tWords
   put "begin begins began begun beginning keep keeps kept keeping leave leaves left leaving meet meets met " after tWords
   put "meeting stop stops stopped stopping occur occurs occurred good better best bad worse worst big " after tWords
   put "bigger biggest small/RT great/RTL little old/RT new/RT young/RT long/RT short/RTL high/RTL low/RT " after tWords
   put "quick/RTL slow/RTL fast/RT lazy lazily easy easily easier happy happily happier sad/L hard/RT " after tWords
   put "soft/RTL light/SRTL dark/RT bright/RTL warm/RTL cold/RT hot red blue green yellow black white brown " after tWords
   put "grey gray orange pink purple right/L wrong/L true truly false full empty ready sure/L free/L " after tWords
   put "nice/RTL beautiful/L different/L important/L separate/L definite/L necessary interesting strange/RTL " after tWords
   put "simple simply possible possibly real/L weird kind/RTL large/RT box/S hello please sorry welcome goodbye xTalk " after tWords
   put "OpenXTalk HyperCard LiveCode Hunspell English " after tWords
   return tWords
end ssSpWords

-- The endings: S for a plural (or "he walks"), D for the past, G for
-- -ing, R and T for -er and -est, L for -ly. Then the letters a word is
-- tried with, and the mix-ups that are tried first
private function ssSpRules
   local tRules
   put "SET UTF-8" & return & "TRY esianrtolcdugmphbyfvkwzxjq'" & return into tRules
   put "REP 4" & return & "REP ie ei" & return & "REP ei ie" & return & "REP f ph" & return & "REP a e" & return after tRules
   put "SFX S Y 4" & return & "SFX S y ies [^aeiou]y" & return & "SFX S 0 s [aeiou]y" & return after tRules
   put "SFX S 0 es [sxzh]" & return & "SFX S 0 s [^sxzhy]" & return after tRules
   put "SFX D Y 4" & return & "SFX D 0 d e" & return & "SFX D y ied [^aeiou]y" & return after tRules
   put "SFX D 0 ed [aeiou]y" & return & "SFX D 0 ed [^ey]" & return after tRules
   put "SFX G Y 2" & return & "SFX G e ing e" & return & "SFX G 0 ing [^e]" & return after tRules
   put "SFX R Y 2" & return & "SFX R 0 r e" & return & "SFX R 0 er [^e]" & return after tRules
   put "SFX T Y 2" & return & "SFX T 0 st e" & return & "SFX T 0 est [^e]" & return after tRules
   put "SFX L Y 1" & return & "SFX L 0 ly ." & return after tRules
   return tRules
end ssSpRules

-- A dictionary is two files, its rules and its words (their number
-- first); once it is open they are not needed any more
private function ssSpOpen
   local tPath, tWords, tSpeller, tError
   put the temporary folder & "/suite-showcase" into tPath
   put ssSpWords() into tWords
   put the number of words of tWords into sSp["size"]
   replace space with return in tWords
   put textEncode(ssSpRules(), "UTF-8") into URL ("binfile:" & tPath & ".aff")
   put textEncode(sSp["size"] & return & tWords, "UTF-8") into URL ("binfile:" & tPath & ".dic")
   put spellOpen(tPath & ".aff", tPath & ".dic") into tSpeller
   put spellLastError() into tError
   delete file tPath & ".aff"
   delete file tPath & ".dic"
   if tSpeller is 0 then
      throw "the dictionary did not open:" && tError
   end if
   return tSpeller
end ssSpOpen

-- The text with the words that are not in the dictionary marked, and
-- under it what each may have been. pDone is what a button did
private command ssSpShow pDone
   local tText, tMarks, tMark, tHtml, tAt, tWord, tSeen, tStart, tLines, tTook
   put field "Input" of me into tText
   put the milliseconds into tStart
   -- a line for each word: its first and its last char
   put spellCheckText(sSp["speller"], tText) into tMarks
   put 1 into tAt
   put 0 into tLines
   repeat for each line tMark in tMarks
      put char (item 1 of tMark) to (item 2 of tMark) of tText into tWord
      put ssHtml(char tAt to (item 1 of tMark - 1) of tText) after tHtml
      put "<u><font color=" & quote & "#EF4444" & quote & ">" & ssHtml(tWord) & "</font></u>" after tHtml
      put item 2 of tMark + 1 into tAt
      -- (the stage has room for about five)
      if tLines < 5 and tWord is not among the lines of tSeen then
         put tWord & return after tSeen
         add 1 to tLines
      end if
   end repeat
   put "<p><font size=" & quote & "18" & quote & ">" & tHtml & ssHtml(char tAt to -1 of tText) & "</font></p><p></p>" into tHtml
   repeat for each line tWord in tSeen
      put ssSpMeant(tWord) after tHtml
   end repeat
   put the milliseconds - tStart into tTook
   if tMarks is empty then
      put "<p><b>Every word is in the dictionary.</b></p>" after tHtml
   end if
   ssPaper tHtml
   if pDone is empty then
      put "Checked in" && tTook && "ms:" && the number of lines of tMarks && "of" && the number of trueWords of tText && \
            "words marked." into pDone
   end if
   ssOut pDone & return & "The dictionary is this demo's own, of" && sSp["size"] && "words and their endings. A stack downloads a real one."
end ssSpShow

private function ssSpMeant pWord
   local tMeant
   put line 1 to 4 of spellSuggest(sSp["speller"], pWord) into tMeant
   if tMeant is empty then
      put "no word like it" into tMeant
   end if
   replace return with ", " in tMeant
   return "<p><b>" & ssHtml(pWord) & "</b>: <font color=" & quote & ssColor("accent") & quote & ">" & ssHtml(tMeant) & "</font></p>"
end ssSpMeant

command ssAct_spell pNumber
   local tText, tMarks, tMark, tWord, tMeant, tDone, i
   put field "Input" of me into tText
   put spellCheckText(sSp["speller"], tText) into tMarks
   switch pNumber
      case 1
         -- from the last to the first, so that the places of the others hold
         repeat with i = the number of lines of tMarks down to 1
            put line i of tMarks into tMark
            put char (item 1 of tMark) to (item 2 of tMark) of tText into tWord
            put line 1 of spellSuggest(sSp["speller"], tWord) into tMeant
            if tMeant is not empty then
               put tMeant into char (item 1 of tMark) to (item 2 of tMark) of tText
               put ", " & tMeant before tDone
            end if
         end repeat
         if tDone is empty then
            put ", nothing" into tDone
         end if
         set the text of field "Input" of me to tText
         set the visible of field "Input Hint" of me to tText is empty
         ssSpShow "Corrected:" && char 3 to -1 of tDone & "."
         break
      case 2
         repeat for each line tMark in tMarks
            put char (item 1 of tMark) to (item 2 of tMark) of tText into tWord
            if spellAddWord(sSp["speller"], tWord) then
               put ", " & tWord after tDone
            end if
         end repeat
         if tDone is empty then
            put ", nothing new" into tDone
         end if
         ssSpShow "Learned:" && char 3 to -1 of tDone & "."
         break
      case 3
         spellClose sSp["speller"]
         put empty into sSp["speller"]
         put ssSpOpen() into sSp["speller"]
         set the text of field "Input" of me to ssSpSample()
         set the visible of field "Input Hint" of me to false
         ssSpShow empty
         break
   end switch
end ssAct_spell
