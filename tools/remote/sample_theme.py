#!/usr/bin/env python3
"""The look of the samples' pages, carried into each of them.

Every page under tools/remote/sample/*/site/ is one file that asks for
nothing from another site, so that a deployment made from a sample
stands alone. What they share is therefore carried, not linked:

  the theme   tools/remote/sample-theme.css, between the two marker
              comments in the page's <style>
  the mark    OXT-Beyond's small icon (tools/pages/brand/icon.svg), as
              the <img class="mark"> in the page's header
  the icon    the same icon at 32 px, as the page's favicon

Edit the theme here, never in a page:

  python3 tools/remote/sample_theme.py           carry it into every page
  python3 tools/remote/sample_theme.py --check   say which page differs

tools/ci/tests/test_remote_kit.py (SamplePagesLook) runs the check.
"""

import base64
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
BEGIN = '  /* sample theme: begin (carried by tools/remote/sample_theme.py; edit tools/remote/sample-theme.css) */\n'
END = '  /* sample theme: end */\n'
NIGHT = '#0a0f1a'


def _read(*parts, **how):
    with open(os.path.join(*parts), how.get('mode', 'r'), **({} if 'b' in how.get('mode', 'r') else {'encoding': 'utf-8'})) as f:
        return f.read()


def theme():
    return _read(HERE, 'sample-theme.css')


def mark():
    """The small icon for a page's header, as one <img> that holds the
    drawing itself (an <svg> written into the page would bring the
    icon's own <style> and ids into it)."""
    svg = _read(REPO, 'tools', 'pages', 'brand', 'icon.svg', mode='rb')
    return '<img class="mark" alt="" width="40" height="40" src="data:image/svg+xml;base64,%s">' % base64.b64encode(svg).decode('ascii')


def icon():
    png = _read(REPO, 'Installer', 'oxt-beyond', 'branding', 'png', 'oxt-beyond-32.png', mode='rb')
    return '<link rel="icon" type="image/png" href="data:image/png;base64,%s">' % base64.b64encode(png).decode('ascii')


def pages():
    return sorted(glob.glob(os.path.join(HERE, 'sample', '*', 'site', '*.html')))


def dressed(page):
    """The page with the theme, the mark and the icon of today, or a
    ValueError that says what the page lacks."""
    if BEGIN not in page or END not in page:
        raise ValueError('no place for the theme (the two "sample theme" comments in its <style>)')
    page = page[:page.index(BEGIN) + len(BEGIN)] + theme() + page[page.index(END):]
    if len(re.findall(r'<img class="mark"', page)) != 1:
        raise ValueError('not exactly one <img class="mark"> in its header')
    page = re.sub(r'<img class="mark"[^>]*>', lambda found: mark(), page, count=1)
    head = '<meta name="theme-color" content="%s">\n%s\n' % (NIGHT, icon())
    page = re.sub(r'<meta name="theme-color"[^>]*>\n<link rel="icon"[^>]*>\n', '', page)
    scheme = '<meta name="color-scheme" content="light dark">\n'
    if scheme not in page:
        raise ValueError('no <meta name="color-scheme" content="light dark">')
    return page.replace(scheme, scheme + head, 1)


def main(argv):
    check = '--check' in argv
    wrong = 0
    for path in pages():
        name = os.path.relpath(path, HERE)
        with open(path, encoding='utf-8', newline='') as f:
            page = f.read()
        try:
            now = dressed(page)
        except ValueError as e:
            print('%s: %s' % (name, e))
            wrong += 1
            continue
        if now != page:
            if check:
                print('%s: not the theme, the mark or the icon of today' % name)
                wrong += 1
            else:
                with open(path, 'w', encoding='utf-8', newline='') as f:
                    f.write(now)
                print('%s: carried' % name)
    if wrong:
        print('%d page(s) to put right%s' % (wrong, ': run tools/remote/sample_theme.py' if check else ''))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
