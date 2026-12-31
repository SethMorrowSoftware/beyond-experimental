/*                                                              -*-Javascript-*-

Copyright (C) 2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */


mergeInto(LibraryManager.library, {

    // Blits the contents of the given RGBA buffer to the specified
    // location on the main HTML5 canvas
    OXTEmscriptenBlitToWindowCanvas__deps: ['$LiveCodeDC'],
    OXTEmscriptenBlitToWindowCanvas: function(p_window_id, p_rgba_buffer, p_x, p_y, p_w, p_h) {
        // OXT-Beyond: an empty region has nothing to draw, and ImageData
        // throws for a width or height of 0, which stopped the engine (the
        // IDE's Message Box opened one); a window that has gone has no
        // canvas to draw on
        if (!(p_w > 0 && p_h > 0)) {
            return;
        }

        // Get the window canvas
        var canvas = LiveCodeDC.getWindowCanvas(p_window_id);
        if (!canvas) {
            return;
        }

        // Create and get a 2D rendering context for the canvas
        var context = canvas.getContext('2d');
        if (!context) {
            return;
        }

        // Turn the buffer into an ImageData object
        var byteCount = p_w * p_h * 4;
        var dataArray = new Uint8ClampedArray(Module.HEAPU8.buffer, p_rgba_buffer, byteCount);
        var imageData = new ImageData(dataArray, p_w, p_h);

        // And now draw that image data
        context.putImageData(imageData, p_x, p_y);
    }

})
