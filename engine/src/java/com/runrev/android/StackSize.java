/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

package com.runrev.android;

// The size that the stack has on the screen, and which new sizes of the
// engine's view it is given (Engine.onSizeChanged).
//
// The view gets another size when the device is turned, when a foldable is
// opened or closed, when two apps share the screen and the user moves the line
// between them, when a window is dragged larger, and when the keyboard shows or
// goes. LiveCode gave the stack its first size and those of a turn that it had
// asked for itself, so in all the other cases the stack stayed as it was: a part
// of the window stayed empty, or a part of the stack was out of sight. It is
// given every size of its window now, but still not what only the keyboard makes
// of it: a stack is as high as before while the keyboard covers its lower part.
//
// It knows nothing of Android, so that its answers can be tried without a device
// (tools/ci/tests/test_android_stack_size.py).
class StackSize
{
    // What the stack was given last, and the size of the window it was given in
    private int m_width = 0;
    private int m_height = 0;
    private int m_window_width = 0;
    private int m_window_height = 0;
    
    // The keyboard was in front then, and nothing said how high it is, so that
    // the height is what the bars left of the last window
    private boolean m_guessed = false;
    
    void set(int p_width, int p_height, int p_window_width, int p_window_height, boolean p_guessed)
    {
        m_width = p_width;
        m_height = p_height;
        m_window_width = p_window_width;
        m_window_height = p_window_height;
        m_guessed = p_guessed;
    }
    
    // Whether the stack is to get another size, as its view has the size p_width
    // by p_height in a window of p_window_width by p_window_height. p_keyboard:
    // the keyboard shows. p_by_insets: that is what the window's insets say, as
    // they do from Android 11 on; before that the window is measured
    // (Engine.keyboardIsVisible), and may be told of a keyboard too late.
    boolean changes(int p_width, int p_height, int p_window_width, int p_window_height,
                    boolean p_keyboard, boolean p_by_insets)
    {
        // A window that is being put away
        if (p_width <= 0 || p_height <= 0)
            return false;
        
        // The keyboard takes nothing of the width
        if (p_width != m_width || p_window_width != m_window_width)
            return true;
        
        // Nor of the window, but where it is measured: a lower window may be
        // what the keyboard leaves of one
        if (p_window_height != m_window_height &&
            (!p_keyboard || p_by_insets || p_window_height > m_window_height))
            return true;
        
        // The view is never higher than the stack because of a keyboard, so what was
        // taken for the height without it was too low. (A keyboard can be said to
        // show when its window is made anew for another screen and takes nothing: no
        // other size of the view comes when it has gone.)
        if (p_height > m_height)
            return true;
        
        if (p_keyboard || p_height == m_height)
            return false;
        
        // The bars of the system came, went or changed their size, as they also
        // do a moment after a foldable is opened or closed. (A lower
        // stack may again be the work of a keyboard that is on its way.)
        return p_by_insets || m_guessed;
    }
    
    // The height that the stack has without the keyboard, which shows.
    // p_keyboard_height is what it takes of the stack's view, or -1 where nothing
    // says so.
    int heightWithoutKeyboard(int p_height, int p_window_height, int p_keyboard_height)
    {
        if (p_keyboard_height >= 0)
            return p_height + p_keyboard_height;
        
        return Math.max(p_height, p_window_height - (m_window_height - m_height));
    }
    
    // Whether a window of this size is another one than the last, and not the
    // same after a turn: what was known of the space in it is no longer true.
    boolean isOtherWindow(int p_window_width, int p_window_height)
    {
        return !(p_window_width == m_window_width && p_window_height == m_window_height) &&
            !(p_window_width == m_window_height && p_window_height == m_window_width);
    }
}
