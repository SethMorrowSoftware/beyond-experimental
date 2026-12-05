script "stack_revStandaloneSettings_button_id_1288"
-- Stack file: ide/Toolset/palettes/standalone settings/revstandalonesettings.8.rev
-- Object: stack "revStandaloneSettings" > card "OS X" (id 1015) > group "OSX" (id 1221) > button "Use None3" (id 1288)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mouseUp
  put empty into fld "documentIconFile"
  send "closeField" to fld "documentIconFile"
end mouseUp
