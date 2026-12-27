script "com.livecode.pi.string.behavior"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
-- CHANGELOG.md say what changed.

constant kEffectiveTextColor = "100,100,100"
constant kEffectiveTextColorDark = "170,170,170"
constant kConflictedFieldColor = "193,201,215"
constant kKindMaxWidth = 260

on editorInitialize
   set the editorMinWidth of me to 25
   set the editorMaxWidth of me to 0
end editorInitialize

on editorUpdate
   lock screen
   local tValue, tEffective, tEnabled, tConflicted
   put the editorValue of me into tValue
   put the editorEnabled of me into tEnabled
   put the editorEffective of me into tEffective
   put the editorConflicted of me into tConflicted
   
   lock messages
   set the locktext of field 1 of me to not tEnabled
   -- OXT-Beyond: the field's own colour first, so that the grey of an
   -- inherited value is chosen for the colour it is drawn on (set after
   -- it, the grey went by the colour of the update before)
   if tConflicted then
      set the backcolor of field 1 of me to kConflictedFieldColor
   else
      set the backcolor of field 1 of me to empty
   end if
   if tEffective is true then
      if the focusedobject is not the long ID of field 1 of me then
         put tValue into field 1 of me
      end if
      set the textcolor of field 1 of me to effectiveTextColor(the long id of field 1 of me)
      set the textstyle["italic"] of field 1 of me to true
   else
      put tValue into field 1 of me
      set the textstyle of field 1 of me to empty
      if not tEnabled then
      	set the textcolor of field 1 of me to "108,108,108"
      else
      	set the textcolor of field 1 of me to empty
      end if
   end if
   
   unlock messages
   
   -- OXT-Beyond: a widget's kind (com.livecode.widget.calendar) can only
   -- be read here, and its end, which tells the kinds apart, was cut off:
   -- the row asks for as much room as it needs, up to kKindMaxWidth
   if editorPropertyGet("property_name") is "kind" then
      set the editorMinWidth of me to \
            max(25, min(kKindMaxWidth, the formattedWidth of field 1 of me))
   end if
   
   unlock screen
end editorUpdate

on openField
   if the editorEffective of me is true then
      lock messages
      put empty into field 1 of me
      # Ensure that when the user types the text is the default color rather than the effective grey
      set the textcolor of field 1 of me to empty
      unlock messages
   end if
end openField

on exitField
   editorUpdate
end exitField

on returnInField
   valueChanged
end returnInField

on enterInField
   valueChanged
end enterInField

on closeField 
   valueChanged
end closeField

on editorResize
   lock screen
   lock messages
   set the height of field 1 of me to the formattedHeight of field 1 of me
   set the width of field 1 of me to the width of me
   set the topleft of field 1 of me to the topleft of me
   unlock messages
   unlock screen
end editorResize

on valueChanged
   set the editorvalue of me to field 1 of me
   updateProperty
end valueChanged

-- OXT-Beyond: the grey of an inherited (effective) value, 100,100,100,
-- cannot be read on the dark appearance's dark controls (richmond62's
-- font menu on rc.6.3); there it is a light grey, chosen by how dark the
-- control it is drawn on is. A colour of the control's own is drawn as it
-- is. Without one these controls (opaque, with a border) are drawn in the
-- theme's colour, whatever colour the Inspector's window has (its
-- background preference). On macOS and Windows that follows the system's
-- appearance, which decides (for a button's or a menu's colour macOS
-- gives scripts a stand-in, controlHighlightColor, rather than the colour
-- it draws). On Linux the GTK theme's is the control's effective colour,
-- unless something the control is in has a colour of its own: then it is
-- the effective colour of a template, which is in nothing.
private function effectiveTextColor pObject
   local tBack, tOwner
   put the backgroundColor of pObject into tBack
   if tBack is empty and the platform is among the items of "MacOS,Win32" then
      if the systemAppearance is "dark" then
         return kEffectiveTextColorDark
      end if
      return kEffectiveTextColor
   end if
   if tBack is empty then
      put the effective backgroundColor of pObject into tBack
      put pObject into tOwner
      repeat while word 1 of tOwner is not "stack"
         put the long id of the owner of tOwner into tOwner
         if the backgroundColor of tOwner is not empty then
            if word 1 of pObject is "field" then
               put the effective backgroundColor of the templateField into tBack
            else
               put the effective backgroundColor of the templateButton into tBack
            end if
            exit repeat
         end if
      end repeat
   end if
   if the number of items of tBack is 3 and item 1 of tBack is an integer then
      if item 1 of tBack + item 2 of tBack + item 3 of tBack < 384 then
         return kEffectiveTextColorDark
      end if
   end if
   return kEffectiveTextColor
end effectiveTextColor
