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

// Which part of its window a stack that is made for one orientation has on a
// large screen (LiveCodeActivity.ShapeLayout).
//
// Android 17 leaves an app that targets API 37 no orientation of its own there,
// neither the one in its manifest nor the one it asks for later: its window has
// the shape that the device is held in. A portrait stack would get the whole of a
// landscape screen, and what it has lower down than that is high would be out of
// reach. Up to target 36 an app can say in its manifest that it is not ready
// (PROPERTY_COMPAT_ALLOW_RESTRICTED_RESIZABILITY), and Android 16 and 17 then
// stand it upright in the middle of the screen: as high as that is (for landscape
// as wide), in a proportion that the device's maker has set, or else the screen's
// own, with nothing at its sides. This is the same place, so that a stack finds
// what it found there before.
//
// It knows nothing of Android, so that its answers can be tried without a device
// (tools/ci/tests/test_android_stack_shape.py).
class StackShape
{
    // Shapes, with the numbers that android.content.res.Configuration.orientation
    // has for them. A square is portrait, as it is there.
    static final int ANY = 0;
    static final int PORTRAIT = 1;
    static final int LANDSCAPE = 2;
    
    // How wide, in dp, the narrower side of a large screen is at least
    static final int LARGE_SCREEN = 600;
    
    // The least that Android takes for a proportion of its own
    // (AppCompatConfiguration.MIN_FIXED_ORIENTATION_LETTERBOX_ASPECT_RATIO)
    static final float LEAST_PROPORTION = 1.005f;
    
    // How many times as long as wide the stack's part of the window is, or 0 when
    // it has the window's own proportions
    private float m_proportion = 0;
    
    // The window that the stack is in
    private int m_width = 0;
    private int m_height = 0;
    
    // The orientation that the stack asked for last, and the one that it has its
    // place by, both as android.content.pm.ActivityInfo has them
    // (SCREEN_ORIENTATION_...; -1: any). They differ while the window may still
    // turn to what was asked for.
    private int m_asked = -1;
    private int m_placed = -1;
    
    // Whether the window is one in which Android leaves an app no orientation
    private boolean m_any_shape = false;
    
    static boolean isLargeScreen(int p_width, int p_height, float p_density)
    {
        return Math.min(p_width, p_height) >= LARGE_SCREEN * p_density;
    }
    
    static int shapeOf(int p_width, int p_height)
    {
        return p_width > p_height ? LANDSCAPE : PORTRAIT;
    }
    
    // The shape that an orientation of ActivityInfo's asks for
    static int shapeAskedBy(int p_orientation)
    {
        switch (p_orientation)
        {
            case 1:     // SCREEN_ORIENTATION_PORTRAIT
            case 7:     // SCREEN_ORIENTATION_SENSOR_PORTRAIT
            case 9:     // SCREEN_ORIENTATION_REVERSE_PORTRAIT
            case 12:    // SCREEN_ORIENTATION_USER_PORTRAIT
                return PORTRAIT;
            case 0:     // SCREEN_ORIENTATION_LANDSCAPE
            case 6:     // SCREEN_ORIENTATION_SENSOR_LANDSCAPE
            case 8:     // SCREEN_ORIENTATION_REVERSE_LANDSCAPE
            case 11:    // SCREEN_ORIENTATION_USER_LANDSCAPE
                return LANDSCAPE;
        }
        return ANY;
    }
    
    // How many times as long as wide Android makes the place of an app that keeps
    // its orientation on this device
    void setProportion(float p_proportion)
    {
        m_proportion = p_proportion > LEAST_PROPORTION ? p_proportion : 0;
    }
    
    // The stack is in a window of this size. p_any_shape: on a large screen, where
    // Android leaves the app no orientation. In another window than before the
    // stack has its place by what it asked for last.
    void setWindow(int p_width, int p_height, boolean p_any_shape)
    {
        if (p_width == m_width && p_height == m_height && p_any_shape == m_any_shape)
            return;
        m_width = p_width;
        m_height = p_height;
        m_any_shape = p_any_shape;
        m_placed = m_asked;
    }
    
    // The stack asks for another orientation. False when its window has not the
    // shape for that: the window may be about to turn, or the stack is to get
    // another part of it (settle).
    boolean ask(int p_orientation)
    {
        m_asked = p_orientation;
        if (!m_any_shape || partFor(m_asked) == ANY)
            m_placed = m_asked;
        return m_placed == m_asked;
    }
    
    // The window stays as it is: the stack has its place by what it asked for
    void settle()
    {
        m_placed = m_asked;
    }
    
    // The shape of the part of the window that the stack has, or ANY when it has
    // the whole of it
    int shape()
    {
        return partFor(m_placed);
    }
    
    private int partFor(int p_orientation)
    {
        if (!m_any_shape || m_width <= 0 || m_height <= 0 || m_width == m_height)
            return ANY;
        int t_shape = shapeAskedBy(p_orientation);
        return t_shape == shapeOf(m_width, m_height) ? ANY : t_shape;
    }
    
    // How wide the part is, across the window, that is as long as the window's
    // shorter side
    private int across(int p_shorter, int p_longer)
    {
        return Math.round(m_proportion > 0 ? p_shorter / m_proportion : (float)p_shorter * p_shorter / p_longer);
    }
    
    // How far the part that the stack has is from the left and the right side of
    // a window of this size, and how far from its top and bottom. (The window's
    // own size, or what Android gives for it elsewhere, such as its display's.)
    int insetX(int p_width, int p_height)
    {
        if (shape() != PORTRAIT || p_width <= p_height)
            return 0;
        return (p_width - across(p_height, p_width)) / 2;
    }
    
    int insetY(int p_width, int p_height)
    {
        if (shape() != LANDSCAPE || p_height <= p_width)
            return 0;
        return (p_height - across(p_width, p_height)) / 2;
    }
    
    // How the display would have to be turned for the stack to stand in it as it
    // stands in its part: a quarter of a turn from p_rotation, how it is turned
    // (0, 90, 180 or 270 degrees), to the side that the stack asked for. The
    // engine works out from that and from the shape which orientation the stack
    // has and which way the device is held.
    int rotation(int p_rotation)
    {
        int t_first, t_second;
        switch (shape() == ANY ? -1 : m_placed)
        {
            case 1:
            case 7:
            case 12:
                t_first = 0;
                t_second = 90;
                break;
            case 9:
                t_first = 180;
                t_second = 270;
                break;
            case 0:
            case 6:
            case 11:
                t_first = 0;
                t_second = 270;
                break;
            case 8:
                t_first = 90;
                t_second = 180;
                break;
            default:
                return p_rotation;
        }
        return (p_rotation + 90) % 180 == t_first % 180 ? t_first : t_second;
    }
}
