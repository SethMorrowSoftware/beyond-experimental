script "CoreInterface_EffectiveSizes"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
The effective rect of a stack is its window with the frame. That of a control
is the control with the ring that shows the focus, which is outside of its
rect in some looks; a control without the focus has none. The other words for
an object's place and size (its effective left, width, loc, bottomRight and so
on) are the same rect in other forms, and each can be set.
*/

constant kForms = "left,top,right,bottom,width,height,loc,topLeft,topRight,bottomLeft,bottomRight,rect"

on TestTeardown
   if there is a stack "EffectiveSizes" then delete stack "EffectiveSizes"
end TestTeardown

private command __Make
   create invisible stack "EffectiveSizes"
   set the rect of stack "EffectiveSizes" to 100,120,400,320
   set the defaultStack to "EffectiveSizes"
   create button "button"
   set the rect of button "button" to 10,20,110,45
   create field "field"
   set the rect of field "field" to 10,50,110,95
   create graphic "graphic"
   set the rect of graphic "graphic" to 120,50,180,95
   create group "group"
   create image "image" in group "group"
   set the rect of image "image" to 160,30,190,60
   set the rect of group "group" to 150,20,250,120
end __Make

-- What the forms of a rect are, "form: value" on each line
private function __FormsOf pRect
   local tLeft, tTop, tRight, tBottom
   put item 1 of pRect into tLeft
   put item 2 of pRect into tTop
   put item 3 of pRect into tRight
   put item 4 of pRect into tBottom
   return format("left: %d\ntop: %d\nright: %d\nbottom: %d\nwidth: %d\nheight: %d\n", \
         tLeft, tTop, tRight, tBottom, tRight - tLeft, tBottom - tTop) & \
         format("loc: %d,%d\ntopLeft: %d,%d\ntopRight: %d,%d\nbottomLeft: %d,%d\nbottomRight: %d,%d\nrect: %s\n", \
         tLeft + (tRight - tLeft) div 2, tTop + (tBottom - tTop) div 2, tLeft, tTop, tRight, tTop, \
         tLeft, tBottom, tRight, tBottom, pRect)
end __FormsOf

private function __EffectiveFormsOf pObject
   local tForm, tValue, tForms
   replace "'" with quote in pObject
   repeat for each item tForm in kForms
      do "put the effective" && tForm && "of" && pObject && "into tValue"
      put tForm & ":" && tValue & return after tForms
   end repeat
   return tForms
end __EffectiveFormsOf

-- A stack without a window has no frame
on TestStackWithoutAWindow
   local tRect
   __Make
   put "100,120,400,320" into tRect
   -- (On a phone a stack is as large as the screen, whatever its rect was set to)
   if the platform is among the items of "android,iphone" then
      put the rect of stack "EffectiveSizes" into tRect
   end if
   TestAssertIs "the effective forms", __EffectiveFormsOf("stack 'EffectiveSizes'"), __FormsOf(tRect)
end TestStackWithoutAWindow

on TestStackInAWindow
   TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
   local tEffective, tRect, tFrame, tNew, tSide
   __Make
   go stack "EffectiveSizes"
   show stack "EffectiveSizes"
   wait 200 milliseconds with messages
   TestAssert "the stack has a window", the mode of stack "EffectiveSizes" > 0
   put the effective rect of stack "EffectiveSizes" into tEffective
   put the rect of stack "EffectiveSizes" into tRect
   TestDiagnostic "the rect" && tRect & ", with the frame" && tEffective
   TestAssertIs "the effective forms are those of the effective rect", \
         __EffectiveFormsOf("stack 'EffectiveSizes'"), __FormsOf(tEffective)
   TestAssert "the frame is around the stack", item 1 of tEffective <= item 1 of tRect and \
         item 2 of tEffective <= item 2 of tRect and item 3 of tEffective >= item 3 of tRect and \
         item 4 of tEffective >= item 4 of tRect

   -- Set with its frame, the window has the size that was asked for
   repeat with tSide = 1 to 4
      put item tSide of tEffective - item tSide of tRect into item tSide of tFrame
   end repeat
   set the effective rect of stack "EffectiveSizes" to 150,160,450,420
   wait 200 milliseconds with messages
   put "150,160,450,420" into tNew
   repeat with tSide = 1 to 4
      subtract item tSide of tFrame from item tSide of tNew
   end repeat
   TestAssertIs "the effective rect, once it is set", the effective rect of stack "EffectiveSizes", "150,160,450,420"
   TestAssertIs "the rect without the frame", the rect of stack "EffectiveSizes", tNew
end TestStackInAWindow

on TestControls
   local tObject
   __Make
   repeat for each item tObject in "button,field,graphic,image,group"
      TestAssertIs "the effective forms of a" && tObject, \
            __EffectiveFormsOf(tObject && "'" & tObject & "'"), __FormsOf(the rect of control tObject)
   end repeat
end TestControls

-- Each form set to a value. The width and the height change around the
-- middle, the others move the object
on TestFormsOfAControlSet
   local tKind, tLine, tForm, tValue, tExpected
   __Make
   repeat for each item tKind in "button,field"
      set the lockLoc of control tKind to false
      repeat for each line tLine in \
            "left" & tab & "50" & tab & "50,20,150,60" & return & \
            "top" & tab & "50" & tab & "10,50,110,90" & return & \
            "right" & tab & "150" & tab & "50,20,150,60" & return & \
            "bottom" & tab & "100" & tab & "10,60,110,100" & return & \
            "width" & tab & "60" & tab & "30,20,90,60" & return & \
            "height" & tab & "20" & tab & "10,30,110,50" & return & \
            "loc" & tab & "100,100" & tab & "50,80,150,120" & return & \
            "topLeft" & tab & "5,6" & tab & "5,6,105,46" & return & \
            "topRight" & tab & "205,6" & tab & "105,6,205,46" & return & \
            "bottomLeft" & tab & "5,106" & tab & "5,66,105,106" & return & \
            "bottomRight" & tab & "205,106" & tab & "105,66,205,106" & return & \
            "rect" & tab & "1,2,33,44" & tab & "1,2,33,44"
         set the rect of control tKind to 10,20,110,60
         set the itemDelimiter to tab
         put item 1 of tLine into tForm
         put item 2 of tLine into tValue
         put item 3 of tLine into tExpected
         set the itemDelimiter to comma
         do "set the effective" && tForm && "of control tKind to tValue"
         TestAssertIs "the rect of a" && tKind && "after its effective" && tForm && "is set to" && tValue, \
               the rect of control tKind, tExpected
      end repeat
   end repeat
end TestFormsOfAControlSet
