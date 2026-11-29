/* Copyright (C) 2026 OXT-Beyond contributors.

   This file is part of OXT-Beyond, under the GNU General Public License v3
   (see LICENSE).

   OXT-Beyond's own additions to the highlighter's xTalk language
   (highlight.pack.js), loaded after it by the Dictionary, the guides and
   the user guide builder, so that highlight.pack.js stays the file it was.

   A multi-line text (OXT-Beyond, from an idea of bwmilby's): three quotes that
   end a line open it, and a line whose first other characters are three
   quotes closes it. Without this the language reads the opener's quotes as
   a broken string and leaves the whole example uncoloured; with it the
   body is one string, as the engine reads it, and the code after the
   closing quotes is coloured as code. */
(function () {
	var lc = window.hljs && hljs.getLanguage && hljs.getLanguage('livecode');
	if (!lc || lc.oxtMultilineText) return;
	lc.oxtMultilineText = true;
	// Ahead of the language's own strings, so it is tried first. The
	// language's regular expressions are compiled multi-line, so $ and ^
	// are a line's end and start.
	lc.c.unshift({cN: 'string', b: /"""[ \t]*$/, e: /^[ \t]*"""/, r: 0});
})();
