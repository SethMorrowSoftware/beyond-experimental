script "stack_revPreferencesGUI_button_id_1526"
-- Stack file: ide/Toolset/palettes/revpreferencesgui.rev
-- Object: stack "revPreferencesGUI" > card "Files & Memory" (id 1007) > button "developerTools" (id 1526)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mousedown
   send "checkMacCustIcon" to button "ismac"
end mousedown
