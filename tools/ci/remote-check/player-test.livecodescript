script "RemotePlayerTest"
-- Beyond Remote: the screen player, used as a user would and sent what
-- it must refuse (tools/ci/remote_check.py runs it with a standalone
-- engine and -ui). REMOTE_CHECK_URL is the screens sample's page,
-- REMOTE_CHECK_HOSTILE_URL the page of screens-hostile-app,
-- REMOTE_CHECK_REPO the checkout and REMOTE_CHECK_KIT a kit laid out by
-- remote_kit.py make.

constant kPlayer = "BeyondRemotePlayer"

on startup
   local tError
   try
      start using stack ($REMOTE_CHECK_REPO & "/ide-support/revliburl.livecodescript")
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL player run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL player run:" && pError
   emit "DONE"
   quit 1
end errorDialog

command emit pLine
   write pLine & return to stdout
end emit

command check pName, pOk, pWhy
   replace return with " / " in pWhy
   if pOk is true then
      emit "PASS" && pName
   else
      emit "FAIL" && pName & ":" && pWhy
   end if
end check

function said
   return field "rp_status" of stack kPlayer
end said

-- waits until the answer to the last call has come and been shown
command settle
   local tTries
   repeat with tTries = 1 to 600
      wait 50 milliseconds with messages
      dispatch function "rpWaiting" to stack kPlayer
      if the result is false and remotePending() is 0 then exit repeat
   end repeat
end settle

function rpWaitingNow
   dispatch function "rpWaiting" to stack kPlayer
   return the result
end rpWaitingNow

command press pButton
   send "mouseUp" to button pButton of stack kPlayer
   settle
end press

function shown pName
   dispatch function "rpValue" to stack kPlayer with pName
   return the result
end shown

-- the text of a field of the player's, or empty when there is none
function rpText pName
   if there is no field pName of stack kPlayer then return empty
   return the text of field pName of stack kPlayer
end rpText

function drawn
   dispatch function "rpControls" to stack kPlayer
   return the result
end drawn

-- every control of the player's window: none has a script or a behavior
function scriptsOnControls
   local tIndex, tFound
   repeat with tIndex = 1 to the number of controls of stack kPlayer
      if the script of control tIndex of stack kPlayer is not empty or the behavior of control tIndex of stack kPlayer is not empty then
         put the name of control tIndex of stack kPlayer & return after tFound
      end if
   end repeat
   return tFound
end scriptsOnControls

command runChecks
   local tFile, tValues, tBefore, tNames, tCase, tStacks, tPlayerScript, tTotal, tPendingOne, tPendingTwo

   put $REMOTE_CHECK_KIT & "/client/beyond-remote-player.livecodescript" into tFile
   check "player the stack file compiles", there is a stack tFile, the result
   check "player nothing but script before it opens", the number of controls of stack kPlayer is 0, the number of controls of stack kPlayer
   put the script of stack kPlayer into tPlayerScript
   go stack kPlayer
   check "player its own first screen asks for the server", drawn() is ("top" & return & "server" & return & "start" & return & "open") \
         and shown("start") is "screenStart", drawn()
   check "player the two libraries are in use", "com.livecode.library.remoteclient" is among the lines of the stacksInUse, the stacksInUse

   -- an address that is not a web address is not asked
   dispatch "rpSetValue" to stack kPlayer with "server", "file:///etc/passwd"
   press "open"
   check "player an address that is not http is refused", said() contains "https://" and drawn() contains "server", said()
   dispatch "rpSetValue" to stack kPlayer with "server", $REMOTE_CHECK_URL
   dispatch "rpSetValue" to stack kPlayer with "start", "screenStart; quit"
   press "open"
   check "player a start that is not a handler's name is refused", said() contains "not the name of a handler" and drawn() contains "server", said()

   -- a server cannot write into the player's own first screen: its
   -- answer could have put another address and handler there for the
   -- next press of Open (a security review, 2026-12-11)
   remoteConnect $REMOTE_CHECK_HOSTILE_URL, "cookie", "BeyondRemotePlayer"
   put empty into tValues
   put "set-start" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   check "hostile: an answer that changes the player's own first screen is refused", \
         said() begins with "The server sent a screen this player will not show:" \
         and shown("server") is $REMOTE_CHECK_URL and shown("start") is "screenStart; quit" \
         and the label of button "open" of stack kPlayer is not "Continue", said() && "/" && shown("server") && "/" && shown("start")
   dispatch "rpSetValue" to stack kPlayer with "server", $REMOTE_CHECK_URL

   -- the sample, as a user would
   dispatch "rpSetValue" to stack kPlayer with "start", "screenStart"
   press "open"
   check "player the first screen of the sample is drawn", drawn() is ("top" & return & "quantity" & return & "finish" & return & "loyal" & return & "total" & return & "quote" & return & "details" & return & "shop"), drawn() && "/" && said()
   check "player the window has the screen's title", the title of stack kPlayer is "Order", the title of stack kPlayer
   check "player a field holds its value", shown("quantity") is 250, shown("quantity")
   check "player a field has its label above it", there is a field "rp_l_quantity" of stack kPlayer and field "rp_l_quantity" of stack kPlayer is "Quantity", "none"
   check "player a list holds its choices and its value", the text of field "finish" of stack kPlayer is ("plain" & return & "satin" & return & "gold") and shown("finish") is "plain", shown("finish")
   check "player a checkbox is one, and off", the style of button "loyal" of stack kPlayer is "checkbox" and shown("loyal") is false, shown("loyal")
   check "player the buttons have their texts", the label of button "quote" of stack kPlayer is "Quote", the label of button "quote" of stack kPlayer
   check "player everything is inside the window", the bottom of field "rp_status" of stack kPlayer <= the height of stack kPlayer \
         and the right of button "details" of stack kPlayer <= the width of stack kPlayer, the height of stack kPlayer
   -- 2026-12-11 hand test: a scroll bar on a list whose three lines fit, a
   -- checkbox whose focus ring spanned the window, a window that could
   -- not be made wider
   check "player a list whose lines fit has no scroll bar", not the vScrollbar of field "finish" of stack kPlayer, "a scroll bar"
   check "player a checkbox is as wide as its label", \
         the width of button "loyal" of stack kPlayer <= the formattedWidth of button "loyal" of stack kPlayer + 8, \
         the width of button "loyal" of stack kPlayer
   check "player the window can be resized", the resizable of stack kPlayer, "not resizable"
   set the width of stack kPlayer to 640
   send "resizeStack 640," & the height of stack kPlayer to stack kPlayer
   check "player the fields follow the window's width", the right of field "quantity" of stack kPlayer is 624 \
         and the right of field "finish" of stack kPlayer is 624 and the right of field "rp_l_quantity" of stack kPlayer is 624 \
         and the right of field "rp_status" of stack kPlayer is 624 and the width of button "quote" of stack kPlayer < 300, \
         the rect of field "quantity" of stack kPlayer
   set the width of stack kPlayer to 440
   send "resizeStack 440," & the height of stack kPlayer to stack kPlayer
   check "player and back", the right of field "quantity" of stack kPlayer is 424, the rect of field "quantity" of stack kPlayer

   dispatch "rpSetValue" to stack kPlayer with "quantity", "250"
   dispatch "rpSetValue" to stack kPlayer with "finish", "gold"
   press "quote"
   put shown("total") into tTotal
   check "player Quote sends the form and shows the answer", tTotal is "Total: 616.78" and said() is "Quoted for 250 pieces.", tTotal && "/" && said()
   check "player an answer that changes one control leaves the rest", shown("quantity") is 250 and shown("finish") is "gold" and the number of lines of drawn() is 8, drawn()
   set the hilite of button "loyal" of stack kPlayer to true
   press "quote"
   check "player a ticked checkbox is sent as true", shown("total") is "Total: 555.10", shown("total")
   -- Return in a one-line field presses the first button that calls
   dispatch "rpSetValue" to stack kPlayer with "quantity", "300"
   send "returnInField" to field "quantity" of stack kPlayer
   settle
   check "player Return in a field presses the screen's first button", said() is "Quoted for 300 pieces.", said()
   -- a second click while the answer is waited for is not sent again
   send "mouseUp" to button "quote" of stack kPlayer
   put remotePending() into tPendingOne
   send "mouseUp" to button "quote" of stack kPlayer
   put remotePending() & "/" & said() into tPendingTwo
   settle
   check "player a second click while it waits sends nothing more", \
         tPendingTwo is (tPendingOne & "/Waiting for the server...") and said() is "Quoted for 300 pieces.", tPendingOne && tPendingTwo && said()
   dispatch "rpSetValue" to stack kPlayer with "quantity", "250"
   dispatch "rpSetValue" to stack kPlayer with "quantity", "many"
   press "quote"
   check "player what the server says of a bad value is shown", said() contains "whole number" and shown("total") is empty, said() && "/" && shown("total")
   dispatch "rpSetValue" to stack kPlayer with "quantity", "1000"
   press "details"
   check "player a button can bring another screen", drawn() is ("top" & return & "lines" & return & "note" & return & "back") and the title of stack kPlayer is "Order details", drawn() && "/" && said()
   check "player the old screen's controls are gone", there is no field "quantity" of stack kPlayer and there is no button "quote" of stack kPlayer \
         and there is no field "rp_l_quantity" of stack kPlayer, "still there"
   check "player the server's lines are in the list", line 3 of the text of field "lines" of stack kPlayer is "Total: 1861.11", the text of field "lines" of stack kPlayer
   send "returnInField" to field "note" of stack kPlayer
   check "player Return in a text area presses nothing", drawn() is ("top" & return & "lines" & return & "note" & return & "back") and not rpWaitingNow(), drawn()
   dispatch "rpSetValue" to stack kPlayer with "note", "Deliver on" & return & "a Tuesday."
   press "back"
   check "player and the way back, with what an area held", drawn() contains "quantity" and said() contains "(21 characters)", drawn() && "/" && said()
   check "player the sample: no control was given a script", scriptsOnControls() is empty, scriptsOnControls()

   -- the shop tour of the same sample: more screens, a sign-in, a call
   -- only a signed-in user may make
   dispatch "rpAsk" to stack kPlayer with "screenWelcome"
   settle
   check "tour: the welcome screen", the title of stack kPlayer is "Print shop" and drawn() contains "browse" and drawn() contains "signIn" \
         and shown("who") contains "Not signed in", drawn() && "/" && said()
   check "tour: the first button that calls is the primary one, the rest are not", \
         the backgroundColor of button "browse" of stack kPlayer is "47,111,237" and the textColor of button "browse" of stack kPlayer is "255,255,255" \
         and the backgroundColor of button "signIn" of stack kPlayer is empty, the backgroundColor of button "browse" of stack kPlayer
   check "tour: buttons one after another stand in a row", the top of button "signIn" of stack kPlayer is the top of button "browse" of stack kPlayer \
         and the left of button "signIn" of stack kPlayer > the right of button "browse" of stack kPlayer, the rect of button "signIn" of stack kPlayer
   check "tour: the player's own colours", the backgroundColor of stack kPlayer is "245,247,251" and the textColor of stack kPlayer is "27,37,64", the backgroundColor of stack kPlayer
   press "browse"
   check "tour: the catalogue", the title of stack kPlayer is "Catalogue" and the number of lines of the text of field "product" of stack kPlayer is 4 \
         and the backgroundColor of field "product" of stack kPlayer is "255,255,255", the text of field "product" of stack kPlayer
   press "choose"
   check "tour: a choice is needed", said() is "Choose a product first." and the title of stack kPlayer is "Catalogue", said()
   dispatch "rpSetValue" to stack kPlayer with "product", "Enamel pin: hard enamel, 25 mm across"
   press "choose"
   check "tour: the order screen of the product chosen", the title of stack kPlayer is "Order Enamel pin" and shown("product") is "Enamel pin" and shown("quantity") is 250, drawn() && "/" && said()
   dispatch "rpSetValue" to stack kPlayer with "finish", "gold"
   press "update"
   check "tour: the price is the server's, as the order form's", shown("price") is "250 pieces: 2.47 each, 616.78 in all", shown("price") && "/" && said()
   set the hilite of button "rush" of stack kPlayer to true
   press "review"
   check "tour: the review", the title of stack kPlayer is "Review your order" and shown("order") is "250 x Enamel pin, gold finish, rush" \
         and shown("summary") contains "Rush: +92.52" and shown("summary") contains "Total: 709.29", shown("summary")
   check "tour: a list of one choice is one line high", the height of field "order" of stack kPlayer is 26, the height of field "order" of stack kPlayer
   press "change"
   check "tour: Change brings the order back as it was", shown("finish") is "gold" and shown("rush") is true and shown("quantity") is 250, drawn()
   press "review"
   dispatch "rpSetValue" to stack kPlayer with "note", "Deliver on a Tuesday."
   press "place"
   check "tour: the order is placed", the title of stack kPlayer is "Order placed" and shown("done") contains "for 709.29." \
         and shown("done") contains "(21 characters)" and matchText(shown("done"), "^Order PS-[0-9]{6}:"), shown("done")
   dispatch "rpAsk" to stack kPlayer with "screenAccount"
   settle
   check "tour: an account is no one's before a sign-in, and said in red", said() is "Sign in first." \
         and the textColor of field "rp_status" of stack kPlayer is "179,38,30" and the title of stack kPlayer is "Order placed", said()
   dispatch "rpAsk" to stack kPlayer with "screenSignInForm"
   settle
   dispatch "rpSetValue" to stack kPlayer with "name", "ada"
   dispatch "rpSetValue" to stack kPlayer with "password", "not-it"
   press "signIn"
   check "tour: a wrong password", said() is "That name and password do not match." and the title of stack kPlayer is "Sign in", said()
   dispatch "rpSetValue" to stack kPlayer with "password", "lovelace-1843"
   press "signIn"
   check "tour: signed in", shown("who") is "Signed in as ada. Member prices apply." and drawn() contains "account" \
         and said() is "Signed in as ada. Member prices apply to every order." and the textColor of field "rp_status" of stack kPlayer is "27,37,64", said()
   press "account"
   check "tour: the account, the member's prices", the title of stack kPlayer is "Your account" \
         and line 4 of the text of field "ladder" of stack kPlayer is "250 pieces: 1.70 each, 425.36 in all" \
         and line 1 of the text of field "ladder" of stack kPlayer is "1 piece: 39.91 each, 39.91 in all" \
         and not the vScrollbar of field "ladder" of stack kPlayer, the text of field "ladder" of stack kPlayer
   press "signOut"
   check "tour: signed out", said() is "Signed out." and shown("who") contains "Not signed in", said()
   dispatch "rpAsk" to stack kPlayer with "screenAccount"
   settle
   check "tour: and the account is closed again", said() is "Sign in first.", said()
   check "tour: no control was given a script", scriptsOnControls() is empty, scriptsOnControls()

   -- the showcase of the newer controls, on the same sample
   -- (the window is put near the top first: the showcase is the longest
   -- screen, and a window that grew around its middle went off the top)
   set the topLeft of stack kPlayer to 40, 60
   dispatch "rpAsk" to stack kPlayer with "screenShowcase"
   settle
   check "showcase: a long screen leaves the window's title bar on the display", the top of stack kPlayer >= 32 \
         and the top of stack kPlayer <= 60 and the left of stack kPlayer is 40 and the height of stack kPlayer > 500, \
         the rect of stack kPlayer && "/" && the screenRect
   check "showcase: a table, radio buttons, a picture and hints", the title of stack kPlayer is "Design an order" \
         and drawn() contains "product" and drawn() contains "finish" and drawn() contains "picture" \
         and the number of lines of the text of field "product" of stack kPlayer is 4 and shown("finish") is "gold" \
         and the width of image "picture" of stack kPlayer is 112 and there is a field "rp_h_quantity" of stack kPlayer, drawn() && "/" && said()
   dispatch "rpSetValue" to stack kPlayer with "quantity", "0"
   press "price"
   check "showcase: what is wrong is put beside the fields, and what was typed stays", said() is "Please check the order." \
         and field "rp_e_product" of stack kPlayer is "Choose a product in the table." \
         and field "rp_e_quantity" of stack kPlayer is "Enter a whole number from 1 to 100000." \
         and there is no field "rp_e_finish" of stack kPlayer and shown("quantity") is "0" and the title of stack kPlayer is "Design an order", said()
   dispatch "rpSetValue" to stack kPlayer with "product", 1
   dispatch "rpSetValue" to stack kPlayer with "quantity", "250"
   send "mouseUp" to button "rp_o_finish_3" of stack kPlayer
   press "price"
   check "showcase: the server's prices, as a table", the title of stack kPlayer is "Prices: Enamel pin" \
         and shown("summary") contains "Total: 616.78" and line 3 of rpText("ladder") is ("250" & tab & "2.47" & tab & "616.78") \
         and shown("ladder") is 3, the title of stack kPlayer && "/" && rpText("rp_e_product") && rpText("rp_e_quantity") && rpText("rp_e_finish") && shown("product") && shown("quantity") && shown("finish") && "/" && shown("summary") && "/" && rpText("ladder") && "/" && said()
   check "showcase: no control was given a script", scriptsOnControls() is empty, scriptsOnControls()

   -- the hostile server
   remoteConnect $REMOTE_CHECK_HOSTILE_URL, "cookie", "BeyondRemotePlayer"
   dispatch "rpAsk" to stack kPlayer with "plain"
   settle
   check "hostile: its plain screen is drawn", drawn() is ("one" & return & "go") and shown("one") is "one", drawn() && "/" && said()
   -- another stack in the same engine names another server on the
   -- default connection: the player's calls stay on its own
   remoteConnect "http://127.0.0.1:9/remote.lc"
   dispatch "rpAsk" to stack kPlayer with "plain"
   settle
   check "connections: the player keeps its own server when another stack connects", \
         drawn() is ("one" & return & "go") and not (said() contains "could not be reached"), drawn() && "/" && said()
   check "connections: and its calls go on its own connection", remoteConnection() is "BeyondRemotePlayer" \
         and "BeyondRemotePlayer" is among the lines of remoteConnections(), remoteConnection()
   put the number of controls of stack kPlayer into tBefore
   put the stacksInUse into tStacks

   repeat for each item tCase in "version,no-version,kind,widget,script-key,behavior-key,html-key,rect-key,top-key,kind-list,key-list,top-key-list,name-line,name-space,name-quote,name-own,name-number,name-long,name-twice,name-list,call-words,call-on-label,call-list,send-stranger,send-label,text-list,text-long,button-lines,many,choices-on-button,choice-lines,choice-list,controls-text,control-text,set-stranger,set-unknown,set-list,nothing,not-a-screen,number,radio-none,radio-many,table-no-columns,table-many-columns,table-tab,table-wide-row,table-row-text,columns-on-field,image-not-picture,image-not-base64,image-none,image-big,data-on-label,hint-on-button,error-lines,errors-on-label,errors-unknown,errors-text,set-image"
      put empty into tValues
      put tCase into tValues["which"]
      dispatch "rpAsk" to stack kPlayer with "hostile", tValues
      settle
      check "hostile:" && tCase && "is refused and the screen before it stays", \
            said() begins with "The server sent a screen this player will not show:" and drawn() is ("one" & return & "go") \
            and shown("one") is "one" and the number of controls of stack kPlayer is tBefore \
            and the title of stack kPlayer is "Hostile" and the label of button "go" of stack kPlayer is "Go", said() && "/" && drawn()
   end repeat
   check "hostile: the refusals name no more than a start of what was sent", the number of chars of said() < 200, said()

   put empty into tValues
   put "throws" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   check "hostile: an error of the server's own shows nothing of it", not (said() contains "kSecretOfTheServer") and said() is not empty \
         and drawn() is ("one" & return & "go"), said()

   dispatch "rpAsk" to stack kPlayer with "noSuchHandler"
   settle
   check "hostile: a handler that is not exposed draws nothing", drawn() is ("one" & return & "go") and said() is not empty, said()

   -- markup is text
   put empty into tValues
   put "markup" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   check "hostile: markup is shown as it was written", shown("one") is ("<a href=" & quote & "http://example.org/" & quote & ">click</a> <b>bold</b> &amp; <script>x</script>") \
         and shown("typed") is ("<p>go stack " & quote & "x" & quote & "</p>"), shown("one") && "/" && said()
   check "hostile: no part of it became a link or a style", the textStyle of char 1 to -1 of field "one" of stack kPlayer is empty \
         and the linkText of char 1 to -1 of field "one" of stack kPlayer is empty, the htmlText of field "one" of stack kPlayer
   check "hostile: a list's lines are lines, whatever they start with", the number of lines of the text of field "pick" of stack kPlayer is 3 \
         and shown("pick") is "-" and line 3 of the text of field "pick" of stack kPlayer is "!c checked/Q|tag", the text of field "pick" of stack kPlayer
   check "hostile: a button's text is its label and nothing else", the label of button "go" of stack kPlayer is "&Go/Q|quit" \
         and the menuHistory of button "go" of stack kPlayer is 1 and the text of button "go" of stack kPlayer is empty, the label of button "go" of stack kPlayer
   check "hostile: a title that reads like script is a title", the title of stack kPlayer is "the script of me", the title of stack kPlayer

   -- a press sends the values of the screen's input controls, by name
   press "go"
   check "hostile: a press sends the fields and lists of the screen and nothing else", \
         shown("one") is ("pick=-;typed=<p>go stack " & quote & "x" & quote & "</p>;"), shown("one") && "/" && said()

   -- the newer kinds: a choice of radio buttons, a table, an image, and a
   -- hint and an error beside a control
   put empty into tValues
   put "kinds" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   check "kinds: a screen of the newer kinds is drawn", drawn() is ("one" & return & "two" & return & "typed" & return & "finish" \
         & return & "prices" & return & "pic" & return & "go"), drawn() && "/" && said()
   check "kinds: a radio control shows its choices, the one given chosen", shown("finish") is "gold" \
         and the label of button "rp_o_finish_3" of stack kPlayer is "&Go/Q|quit" and the text of button "rp_o_finish_3" of stack kPlayer is empty, shown("finish")
   check "kinds: a table shows its headings and rows, the row given chosen", shown("prices") is 2 \
         and field "rp_t_prices" of stack kPlayer is ("Qty" & tab & "Each" & tab & "Total") \
         and line 2 of field "prices" of stack kPlayer is ("100" & tab & "<b>9.50</b>" & tab) \
         and the textStyle of char 1 to -1 of field "prices" of stack kPlayer is empty, the text of field "prices" of stack kPlayer
   check "kinds: an image is drawn from its data, at its size", the width of image "pic" of stack kPlayer is 4 \
         and the height of image "pic" of stack kPlayer is 2 and the toolTip of image "pic" of stack kPlayer is "Four blue dots", \
         the rect of image "pic" of stack kPlayer
   check "kinds: a hint and an error are shown under their controls", field "rp_h_typed" of stack kPlayer is "From 1 to 10000." \
         and field "rp_e_prices" of stack kPlayer is "Pick a row." and the top of field "rp_h_typed" of stack kPlayer > the bottom of field "typed" of stack kPlayer, \
         "hint/error"
   send "mouseUp" to button "rp_o_finish_1" of stack kPlayer
   check "kinds: a click chooses another radio button, and only it", shown("finish") is "plain" \
         and not the hilite of button "rp_o_finish_2" of stack kPlayer, shown("finish")
   dispatch "rpSetValue" to stack kPlayer with "prices", 1
   dispatch "rpSetValue" to stack kPlayer with "typed", "0"
   press "go"
   check "kinds: a press sends the radio's choice and the table's row", \
         shown("one") is "finish=plain;prices=1;typed=0;", shown("one") && "/" && said()

   put empty into tValues
   put "kinds" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   dispatch "rpSetValue" to stack kPlayer with "typed", "0"
   dispatch "rpSetValue" to stack kPlayer with "finish", "plain"
   put empty into tValues
   put "errors" into tValues["which"]
   dispatch "rpAsk" to stack kPlayer with "hostile", tValues
   settle
   check "errors: an answer of errors alone puts them beside the controls named", \
         field "rp_e_typed" of stack kPlayer is "Enter a number from 1 to 10000." and said() is "Check the quantity.", said()
   check "errors: and takes away those of the others", there is no field "rp_e_prices" of stack kPlayer, "still there"
   check "errors: and keeps what the user entered", shown("typed") is "0" and shown("finish") is "plain" and shown("prices") is 2 \
         and drawn() contains "pic", shown("typed") && shown("finish") && shown("prices")

   check "hostile: no control was ever given a script or a behavior", scriptsOnControls() is empty, scriptsOnControls()
   check "hostile: the player's own script is as it was", the script of stack kPlayer is tPlayerScript, "changed"
   check "hostile: no library came or went", the stacksInUse is tStacks, the stacksInUse
   check "hostile: nothing was put in front or in back", the frontScripts is empty and not (the backScripts contains "Hostile"), the frontScripts && the backScripts
   check "hostile: no file was written by a screen", there is no file "/tmp/owned", "written"
end runChecks
