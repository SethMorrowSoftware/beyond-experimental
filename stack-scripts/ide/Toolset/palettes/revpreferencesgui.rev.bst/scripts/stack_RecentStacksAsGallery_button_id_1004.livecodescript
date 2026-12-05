script "stack_RecentStacksAsGallery_button_id_1004"
-- Stack file: ide/Toolset/palettes/revpreferencesgui.rev
-- Object: stack "revPreferencesGUI" > substack "RecentStacksAsGallery" > card (id 1002) > button "test" (id 1004)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mousedown
   send "opencard" to card 1 of this stack
end mousedown
