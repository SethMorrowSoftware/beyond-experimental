script "stack_revPreferencesGUI_button_id_1498"
-- Stack file: ide/Toolset/palettes/revpreferencesgui.rev
-- Object: stack "revPreferencesGUI" > card "Compatibility" (id 1015) > group "depbit" (id 1496) > button "test" (id 1498)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mouseup
   send "tCheckDeps" to this card
end mouseup
