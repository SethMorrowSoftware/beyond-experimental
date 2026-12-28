script "stack_revSearch_group_id_1160"
-- Stack file: ide/Toolset/palettes/revsearch.rev
-- Object: stack "revSearch" > card (id 1002) > group "Tabs" (id 1160)
-- Made from the stack by tools/oxt/stack-scripts.sh; the stack holds
-- the script that runs, so change it there, not here.

global gREVFinalResult

-- OXT-Beyond: the column that is chosen (the hilitedButtonName of this
-- group) has an arrow after its heading, the others their word alone
command markSortedColumn
  local tName, tHeading, tChosen
  put the hilitedButtonName of me into tChosen
  repeat for each item tName in "Type,Name,Card,Stack"
    put tName into tHeading
    if tName is tChosen then put space & numToCodepoint(9650) after tHeading
    set the label of button tName of me to tHeading
  end repeat
end markSortedColumn

on mouseUp
  local tHilited
  if the owner of the target is not me then exit mouseUp
  
  put the hilitedText of fld "stack" of stack "revSearch" into tHilited
  
  -- OXT-Beyond: an arrow at the column that the results are sorted by
  if the short name of the target is among the items of "type,name,card,stack" then
    set the hilitedButtonName of me to the short name of the target
    markSortedColumn
  end if
  
  set the itemDelimiter to tab
  if the short name of the target is "type" then sort lines of gREVFinalResult by item 1 of each
  if the short name of the target is "name" then sort lines of gREVFinalResult by item 2 of each
  if the short name of the target is "card" then sort lines of gREVFinalResult by item 3 of each
  if the short name of the target is "stack" then sort lines of gREVFinalResult by item 4 of each
  
  lock screen
  
  put empty into fld "type" of stack "revSearch"
  put empty into fld "name" of stack "revSearch"
  put empty into fld "card" of stack "revSearch"
  put empty into fld "stack" of stack "revSearch"
  
  repeat for each line l in gREVFinalResult
    put item 1 of l & cr after fld "type" of stack "revSearch"
    put item 2 of l & cr after fld "name" of stack "revSearch"
    put item 3 of l & cr after fld "card" of stack "revSearch"
    put item 4 of l & tab & item 5 of l & cr after fld "stack" of stack "revSearch"
  end repeat
  
  set the hilitedLines of fld "stack" of stack "revSearch" to lineOffSet(tHilited,the text of fld "stack" of stack "revSearch")
  put the hilitedLines of fld "stack" of stack "revSearch" into tHilited
  set the hilitedLines of fld "type" of stack "revSearch" to tHilited
  set the hilitedLines of fld "name" of stack "revSearch" to tHilited
  set the hilitedLines of fld "card" of stack "revSearch" to tHilited
  unlock screen
  
end mouseUp
