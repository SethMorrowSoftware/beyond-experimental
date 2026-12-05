script "stack_revStandaloneSettings_button_id_1137"
-- Stack file: ide/Toolset/palettes/standalone settings/revstandalonesettings.8.rev
-- Object: stack "revStandaloneSettings" > card "Windows" (id 1016) > group "Windows" (id 1169) > button "Use None" (id 1137)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mouseUp
  put empty into fld "iconFile"
  send "closeField" to fld "iconFile"
end mouseUp
