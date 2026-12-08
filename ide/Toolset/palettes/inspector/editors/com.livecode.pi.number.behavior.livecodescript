script "com.livecode.pi.number.behavior"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
-- CHANGELOG.md say what changed.

local sMax, sMin, sScrollbarFactor

constant kFieldWidth = 100
constant SLIDER_MAX_WIDTH = 130
constant SLIDER_MIN_WIDTH = 80
constant CONTROL_PADDING = 5
constant kEffectiveTextColor = "100,100,100"
constant kEffectiveTextColorDark = "170,170,170"
constant kConflictedFieldColor = "193,201,215"

on editorInitialize
   lock screen
   lock messages
   local tStep
   put editorPropertyGet("max") into sMax
   put editorPropertyGet("min") into sMin
   put editorPropertyGet("step") into tStep
   put 1 into sScrollbarFactor
   if tStep is a number then
      set the lineinc of scrollbar "twiddle" of me to tStep
      set the visible of scrollbar "twiddle" of me to true
   else
      set the visible of scrollbar "twiddle" of me to false
   end if
   
   if sMax is a number and sMin is a number and sMax > sMin then
      if tStep is a number then
         repeat while the floor of tStep is not tStep
            multiply tStep by 10
            multiply sScrollbarFactor by 10
         end repeat
      end if
      
      put sScrollbarFactor * sMax into field 1 of me
      set the visible of scrollbar "slider" of me to true
      set the endvalue of scrollbar "slider"of me to sScrollbarFactor * sMax
      set the startvalue of scrollbar "slider" of me to sScrollbarFactor * sMin
   else
      set the visible of scrollbar "slider" of me to false
   end if
   unlock messages
   unlock screen
   set the editorMaxWidth of me to 0
end editorInitialize

getProp editorMinWidth
   local tWidth
   add kFieldWidth to tWidth
   if the visible of scrollbar "slider" of me is true then
      add SLIDER_MIN_WIDTH to tWidth
      add CONTROL_PADDING to tWidth
   end if
   if the visible of scrollbar "twiddle" of me is true then
      add the width of scrollbar "twiddle" of me to tWidth
      add CONTROL_PADDING to tWidth
   end if
   return tWidth
end editorMinWidth

on editorUpdate
   lock screen
   local tValue, tEffective, tEnabled, tConflicted
   put the editorValue of me into tValue
   put the editorEnabled of me into tEnabled
   put the editorEffective of me into tEffective
   put the editorConflicted of me into tConflicted
   
   lock messages
   set the thumbposition of scrollbar "slider" of me to sScrollbarFactor * tValue
   set the thumbposition of scrollbar "twiddle" of me to tValue + 0
   -- OXT-Beyond: a read-only editor (a card's size and position, which
   -- are its stack's) disables every field and arrow it has; only the
   -- first field was, so the arrows and the point's y still took input
   -- (xapwing, neville and bwmilby, openxtalk.org p=27364, p=27406)
   set the enabled of field 1 of me to tEnabled
   set the enabled of scrollbar "twiddle" of me to tEnabled
   set the enabled of scrollbar "slider" of me to tEnabled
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
         put tValue + 0 into field 1 of me
      end if
      set the textstyle["italic"] of field 1 of me to true
      set the textcolor of field 1 of me to effectiveTextColor(the long id of field 1 of me)
   else
      set the textstyle of field 1 of me to empty
      set the textcolor of field 1 of me to empty
      put tValue + 0 into field 1 of me
   end if
   if tConflicted then
      put empty into field 1 of me
   end if
   unlock messages
   unlock screen
end editorUpdate

on editorResize
   lock screen
   lock messages
   
   local tLeft, tTop, tBottom
   put the left of me into tLeft
   put the top of me into tTop
   put tTop + the formattedheight of field 1 of me into tBottom
   
   local tFieldWidth
   put max(the formattedWidth of field 1 of me, kFieldWidth) into tFieldWidth
   set the rect of field 1 of me to tLeft,tTop,tLeft+tFieldWidth,tBottom
   add tFieldWidth to tLeft
   
   if the visible of scrollbar "twiddle" of me is true then
      add CONTROL_PADDING to tLeft
      # The twiddle control is visible
      set the rect of scrollbar "twiddle" of me to tLeft,tTop,tLeft + the width of scrollbar "twiddle" of me, tBottom
      add the width of scrollbar "twiddle" of me to tLeft
   end if
   
   if the visible of scrollbar "slider" of me is true then
      add CONTROL_PADDING to tLeft
      # The slider is visible
      local tRemainingWidth
      put the right of me - tLeft into tRemainingWidth
      if tRemainingWidth > SLIDER_MAX_WIDTH then
         put SLIDER_MAX_WIDTH into tRemainingWidth
      end if
      set the width of scrollbar "slider" of me to tRemainingWidth
      set the topleft of scrollbar "slider" of me to tLeft,tTop
   end if
   
   unlock messages
   unlock screen
end editorResize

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

on scrollbarDrag pValue
   if the visible of scrollbar "slider" of me is false then
      exit scrollbarDrag
   end if
   scrollbarValueChanged pValue / sScrollbarFactor
end scrollbarDrag

on scrollbarLineInc
   if the visible of scrollbar "twiddle" of me is false then
      exit scrollbarLineInc
   end if
   scrollbarValueChanged field 1 of me - the lineInc of scrollbar "twiddle" of me
end scrollbarLineInc

on scrollbarLineDec
   if the visible of scrollbar "twiddle" of me is false then
      exit scrollbarLineDec
   end if
   scrollbarValueChanged field 1 of me + the lineInc of scrollbar "twiddle" of me
end scrollbarLineDec

on scrollbarValueChanged pValue
   if pValue is field 1 of me then
      exit scrollbarValueChanged
   end if
   
   if sMin is a number and pValue < sMin then
      put sMin into field 1 of me
   else if sMax is a number and pValue > sMax then
      put sMax into field 1 of me
   else
      put pValue into field 1 of me
   end if
   valueChanged
end scrollbarValueChanged

on valueChanged
   if field 1 of me is a number  then
      lock messages
      set the thumbposition of scrollbar "slider" of me to sScrollbarFactor * field 1 of me
      unlock messages
   end if
   
   set the editorValue of me to field 1 of me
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
