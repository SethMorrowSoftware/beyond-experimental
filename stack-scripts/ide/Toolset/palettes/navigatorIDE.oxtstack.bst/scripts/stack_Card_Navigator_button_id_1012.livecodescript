script "stack_Card_Navigator_button_id_1012"
-- Stack file: ide/Toolset/palettes/navigatorIDE.oxtstack
-- Object: stack "Card Navigator" > card (id 1002) > group "navbtns" (id 1016) > button "Forward 1" (id 1012)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mousedown
   local tStack
   put cd fld "stackName" into tStack
   try
      go forward 1 of stack tStack
   catch e
   end try
end mousedown
