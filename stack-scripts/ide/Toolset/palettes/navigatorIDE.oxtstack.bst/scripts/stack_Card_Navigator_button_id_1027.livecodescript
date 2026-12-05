script "stack_Card_Navigator_button_id_1027"
-- Stack file: ide/Toolset/palettes/navigatorIDE.oxtstack
-- Object: stack "Card Navigator" > card (id 1002) > group "navbtns" (id 1016) > button "New Card" (id 1027)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

on mousedown
   local tStack
   put cd fld "stackName" into tStack
   try
    new card in stack tStack
   catch e
   end try
end mousedown

