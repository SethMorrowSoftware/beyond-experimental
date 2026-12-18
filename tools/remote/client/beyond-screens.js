/*
 * beyond-screens.js: the screen player for a web page. It draws the
 * screens a Beyond Remote server describes and sends back what the user
 * entered, as the stack player (tools/remote/player/
 * remote-player.livecodescript) does in a window.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 OXT-Beyond contributors
 *
 * This one file is under the MIT licence (the LICENSE file beside it), not
 * the GPL of OXT-Beyond, so that it can go into a web page under any
 * licence. It was written for that and holds no code of the OXT-Beyond
 * engine, its web engine or its IDE; keep it so (tools/ci/tests/
 * test_remote_kit.py checks what it can).
 *
 *   <link rel="stylesheet" href="beyond-screens.css">
 *   <div id="app"></div>
 *   <script src="beyond-remote.js"></script>
 *   <script src="beyond-screens.js"></script>
 *   <script>
 *     var remote = BeyondRemote.connect('remote.lc');
 *     BeyondScreens.play(document.getElementById('app'), remote, 'screenStart');
 *   </script>
 *
 * What the server sends is DATA, and this player keeps it so, under the
 * rules of the stack player (tools/remote/README.md, "Screens the server
 * describes"):
 *
 *   - it runs nothing it is sent. No text of the server's becomes HTML,
 *     a script, a style, an address or the name of an element or an
 *     attribute: every text goes in as textContent or as an input's
 *     value, and markup shows as it was written;
 *   - it makes only the elements written out in draw(), with only the
 *     attributes written out there. The ids are its own, never a name of
 *     the server's; a picture is shown from a data: address this file
 *     writes, of a PNG, JPEG or GIF that its first bytes say it is;
 *   - a screen it does not understand whole is refused whole, with the
 *     stack player's reasons, and the screen before it stays;
 *   - a button can only call a handler of the server by name, with the
 *     values of this screen's controls. Which handlers can be called is
 *     the server's own list (remoteExpose).
 *
 * The one difference from the stack player: a password is typed into a
 * password box of the page (a browser's own way to ask for one, which
 * password managers know), where the stack player asks in a dialog.
 */
(function (root) {
  'use strict';

  var SCREENS = 1;
  var TYPES = ['heading', 'label', 'field', 'area', 'password', 'checkbox', 'list', 'button', 'radio', 'table', 'image'];
  var INPUT_TYPES = ['field', 'area', 'password', 'checkbox', 'list', 'radio', 'table'];
  var SCREEN_KEYS = ['screens', 'title', 'controls', 'set', 'message', 'errors'];
  var CONTROL_KEYS = ['type', 'name', 'text', 'label', 'value', 'choices', 'call', 'send', 'columns', 'rows', 'data', 'hint', 'error'];
  var MAX_CONTROLS = 200;
  var MAX_TEXT = 20000;
  var MAX_LINE = 300;
  var MAX_CHOICES = 500;
  var MAX_COLUMNS = 12;
  var MAX_RADIOS = 20;
  var MAX_IMAGE_DATA = 524288;
  // A second press while an answer is waited for sends nothing, for so long.
  var PATIENCE = 30000;
  var NAME = /^[A-Za-z][A-Za-z0-9_]{0,39}$/;
  var CALL = /^[A-Za-z][A-Za-z0-9_]{0,63}$/;
  var BASE64 = /^[A-Za-z0-9+\/=\r\n ]+$/;
  var BASE64_DIGITS = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
  // (the ids this file gives elements: a number of its own for each player)
  var players = 0;

  function has(object, key) {
    return Object.prototype.hasOwnProperty.call(object, key);
  }

  // A map with no keys but those put in it ("__proto__" and "constructor"
  // are names like any other in it)
  function map() {
    return Object.create(null);
  }

  function isObject(value) {
    return value !== null && typeof value === 'object';
  }

  // What the stack player's engine calls an array: a JSON object or list
  // with something in it. An empty one is an empty text there.
  function isArray(value) {
    if (Array.isArray(value)) return value.length > 0;
    return isObject(value) && Object.keys(value).length > 0;
  }

  // The keys of an array as the engine has them: a list's are 1, 2, 3...
  function keysOf(value) {
    var keys = [], i;
    if (Array.isArray(value)) {
      for (i = 1; i <= value.length; i++) keys.push(String(i));
      return keys;
    }
    return isObject(value) ? Object.keys(value) : [];
  }

  function count(value) {
    return isArray(value) ? keysOf(value).length : 0;
  }

  // The element of an array by its key (a list's from 1).
  function element(value, key) {
    if (Array.isArray(value)) {
      key = String(key);
      return /^[1-9][0-9]*$/.test(key) && Number(key) <= value.length ? value[Number(key) - 1] : undefined;
    }
    return isObject(value) && has(value, String(key)) ? value[String(key)] : undefined;
  }

  // The keys of an object, found whatever their case, as the engine finds
  // them; null when two of them are one key to the engine.
  function folded(value) {
    var out = map(), keys = keysOf(value), i, lower;
    for (i = 0; i < keys.length; i++) {
      lower = keys[i].toLowerCase();
      if (has(out, lower)) return null;
      out[lower] = { key: keys[i], value: element(value, keys[i]) };
    }
    return out;
  }

  // A value as a text, or null for one that is not a text (an array with
  // something in it). Nothing, null and an empty array are empty.
  function text(value) {
    if (value === undefined || value === null) return '';
    if (typeof value === 'string') return value;
    if (typeof value === 'number' || typeof value === 'boolean') return String(value);
    return isArray(value) ? null : '';
  }

  function length(value) {
    var n = 0, i, c;
    for (i = 0; i < value.length; i++) {
      c = value.charCodeAt(i);
      if (c < 0xdc00 || c > 0xdfff) n++;     // (a pair of surrogates is one character)
    }
    return n;
  }

  // A text (empty is one): not an array, not too long, with no character
  // that is not text, and on one line when it must be.
  function textOk(value, most, oneLine) {
    var t = text(value);
    if (t === null || length(t) > most || t.indexOf('\u0000') >= 0) return false;
    return !(oneLine && (t.indexOf('\n') >= 0 || t.indexOf('\r') >= 0));
  }

  function nameOk(value) {
    var t = text(value);
    return t !== null && NAME.test(t) && t.slice(0, 3).toLowerCase() !== 'rp_';
  }

  function callOk(value) {
    var t = text(value);
    return t !== null && CALL.test(t);
  }

  function cellOk(value) {
    return textOk(value, MAX_LINE, true) && text(value).indexOf('\t') < 0;
  }

  // The start of something of the server's, to name in a refusal.
  function shortly(value) {
    var t = text(value);
    if (t === null) return '(a list)';
    t = t.replace(/[\r\n]/g, ' ');
    return length(t) > 40 ? Array.from(t).slice(0, 40).join('') + '...' : t;
  }

  function among(value, list) {
    var t = text(value);
    return t !== null && list.indexOf(t.toLowerCase()) >= 0;
  }

  function isOne(value) {
    if (typeof value === 'number') return value === SCREENS;
    if (typeof value !== 'string' || !/^\s*[+]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?\s*$/.test(value)) return false;
    return Number(value) === SCREENS;
  }

  function isTrue(value) {
    return value === true || (typeof value === 'string' && value.toLowerCase() === 'true');
  }

  // The bytes base64 text holds, as a binary string; as forgiving as the
  // engine's base64Decode: what is not of base64 is passed over.
  function fromBase64(value) {
    var out = '', bits = 0, have = 0, i, digit;
    for (i = 0; i < value.length; i++) {
      digit = BASE64_DIGITS.indexOf(value.charAt(i));
      if (digit < 0) continue;
      bits = (bits << 6) | digit;
      have += 6;
      if (have >= 8) {
        have -= 8;
        out += String.fromCharCode((bits >> have) & 255);
      }
    }
    return out;
  }

  function toBase64(bytes) {
    var out = '', i, n;
    for (i = 0; i < bytes.length; i += 3) {
      n = (bytes.charCodeAt(i) << 16) | ((i + 1 < bytes.length ? bytes.charCodeAt(i + 1) : 0) << 8)
        | (i + 2 < bytes.length ? bytes.charCodeAt(i + 2) : 0);
      out += BASE64_DIGITS.charAt((n >> 18) & 63) + BASE64_DIGITS.charAt((n >> 12) & 63)
        + (i + 1 < bytes.length ? BASE64_DIGITS.charAt((n >> 6) & 63) : '=')
        + (i + 2 < bytes.length ? BASE64_DIGITS.charAt(n & 63) : '=');
    }
    return out;
  }

  // The kind of picture its first bytes say it is, or empty.
  function pictureType(bytes) {
    if (bytes.slice(0, 8) === '\x89PNG\r\n\x1a\n') return 'image/png';
    if (bytes.slice(0, 3) === '\xff\xd8\xff') return 'image/jpeg';
    if (bytes.slice(0, 4) === 'GIF8') return 'image/gif';
    return '';
  }

  /*
   * What is refused. read(screen, shown) looks at all of a screen before
   * any of it is drawn: { why } for one this player does not show (why
   * is the stack player's reason), or { screen } with what it shows.
   * shown is the kinds of the controls on the screen now, by their names
   * in lower case; the names "set" and "errors" give are of the screen
   * they come with, or of that one.
   */
  function read(value, shown) {
    var why = { why: '' }, out, s, i, j, c, list, names = map(), kinds, n, type, lower, choices, send, entry, key;
    function no(reason) { why.why = reason; return why; }
    if (!isObject(value) || Array.isArray(value)) return no('it is not a screen.');
    s = folded(value);
    if (!s) return no('it names something twice.');
    if (!has(s, 'screens') || !isOne(s.screens.value)) return no('it is not a screen of version ' + SCREENS + '.');
    for (key in s) {
      if (has(s, key) && SCREEN_KEYS.indexOf(key) < 0) return no('it has something this player does not know: ' + shortly(s[key].key));
    }
    out = { title: '', message: '', controls: null, set: null, errors: null };
    if (has(s, 'title')) {
      if (!textOk(s.title.value, MAX_LINE, true)) return no('its title is not one line of text.');
      out.title = text(s.title.value);
    }
    if (has(s, 'message')) {
      if (!textOk(s.message.value, MAX_TEXT, false)) return no('its message is not a text.');
      out.message = text(s.message.value);
    }
    if (has(s, 'controls')) {
      var given = s.controls.value;
      if (!isArray(given)) return no('its controls are not a list.');
      n = count(given);
      if (n > MAX_CONTROLS) return no('it has more than ' + MAX_CONTROLS + ' controls.');
      out.controls = [];
      for (i = 1; i <= n; i++) {
        entry = element(given, i);
        if (!isArray(entry)) return no('its controls are not a list of controls.');
        c = folded(entry);
        if (!c) return no('a control names something twice.');
        for (key in c) {
          if (has(c, key) && CONTROL_KEYS.indexOf(key) < 0) return no('a control has something this player does not know: ' + shortly(c[key].key));
        }
        type = has(c, 'type') ? c.type.value : undefined;
        if (text(type) === null || text(type) === '' || !among(type, TYPES)) {
          return no('it has a kind of control this player does not know: ' + shortly(type));
        }
        type = text(type).toLowerCase();
        var name = has(c, 'name') ? c.name.value : undefined;
        if (!nameOk(name)) return no("a control's name is not a plain name: " + shortly(name));
        name = text(name);
        lower = name.toLowerCase();
        if (has(names, lower)) return no('two controls are named ' + name + '.');
        names[lower] = type;
        var get = function (k) { return has(c, k) ? c[k].value : undefined; };
        if (!textOk(get('text'), MAX_TEXT, type !== 'label' && type !== 'area')) return no('the text of ' + name + ' is not a text this player shows.');
        if (!textOk(get('label'), MAX_LINE, true)) return no('the label of ' + name + ' is not one line of text.');
        if (type === 'area' && !textOk(get('value'), MAX_TEXT, false)) return no('the value of ' + name + ' is not a text.');
        if (type !== 'area' && !textOk(get('value'), MAX_LINE, true)) return no('the value of ' + name + ' is not one line of text.');
        if (type === 'radio' && count(get('choices')) < 1) return no(name + ' has no choices.');
        choices = [];
        if (has(c, 'choices')) {
          if (type !== 'list' && type !== 'radio') return no(name + ' has choices and is not a list.');
          list = get('choices');
          if (type === 'radio' && (!isArray(list) || count(list) > MAX_RADIOS)) return no('the choices of ' + name + ' are not a list of at most ' + MAX_RADIOS + '.');
          if (!isArray(list) || count(list) > MAX_CHOICES) return no('the choices of ' + name + ' are not a list of at most ' + MAX_CHOICES + '.');
          for (j = 1; j <= count(list); j++) {
            entry = element(list, j);
            if (entry === undefined || text(entry) === '' || !textOk(entry, MAX_LINE, true)) return no('a choice of ' + name + ' is not one line of text.');
            choices.push(text(entry));
          }
        }
        if (has(c, 'call')) {
          if (type !== 'button') return no(name + ' names a call and is not a button.');
          if (!callOk(get('call'))) return no('the call of ' + name + ' is not the name of a handler.');
        }
        send = null;
        if (has(c, 'send')) {
          if (type !== 'button') return no(name + ' lists values to send and is not a button.');
          list = get('send');
          if (!isArray(list) || count(list) > MAX_CONTROLS) return no('what ' + name + ' sends is not a list of names.');
          send = keysOf(list).map(function (k) { return element(list, k); });
        }
        if (has(c, 'hint') || has(c, 'error')) {
          if (INPUT_TYPES.indexOf(type) < 0) return no(name + ' has a hint or an error and takes no value.');
          if (!textOk(get('hint'), MAX_LINE, true)) return no('the hint of ' + name + ' is not one line of text.');
          if (!textOk(get('error'), MAX_LINE, true)) return no('the error of ' + name + ' is not one line of text.');
        }
        var table = readTable(c, type, name);
        if (table.why) return no(table.why);
        var picture = readPicture(c, type, name);
        if (picture.why) return no(picture.why);
        out.controls.push({
          type: type, name: name, text: text(get('text')), label: text(get('label')), value: get('value'),
          choices: choices, call: has(c, 'call') ? text(get('call')) : '', send: send,
          columns: table.columns, rows: table.rows, picture: picture.src,
          hint: text(get('hint')), error: text(get('error'))
        });
      }
      // what a button sends are input controls of this same screen
      for (i = 0; i < out.controls.length; i++) {
        send = out.controls[i].send;
        if (!send) continue;
        for (j = 0; j < send.length; j++) {
          if (text(send[j]) === null || !has(names, text(send[j]).toLowerCase())
              || INPUT_TYPES.indexOf(names[text(send[j]).toLowerCase()]) < 0) {
            return no('a button sends the value of something that is not a field, area, password, checkbox or list of its screen.');
          }
          send[j] = text(send[j]);
        }
      }
    }
    kinds = out.controls ? names : (shown || map());
    if (has(s, 'set')) {
      list = s.set.value;
      if (!isArray(list)) return no('what it changes is not a list of names.');
      c = folded(list);
      if (!c) return no('it changes a control twice.');
      out.set = [];
      for (key in c) {
        if (!has(c, key)) continue;
        if (!has(kinds, key)) return no('it changes a control that is not on the screen: ' + shortly(c[key].key));
        if (kinds[key] === 'image') return no('it changes an image, which only a new screen can do: ' + shortly(c[key].key));
        if (!textOk(c[key].value, MAX_TEXT, kinds[key] !== 'label' && kinds[key] !== 'area')) {
          return no('the new text of ' + c[key].key + ' is not a text this player shows.');
        }
        out.set.push({ name: key, value: c[key].value });
      }
    }
    if (has(s, 'errors')) {
      list = s.errors.value;
      if (!isArray(list)) return no('its errors are not a list of names.');
      c = folded(list);
      if (!c) return no('it puts two errors beside one control.');
      out.errors = map();
      for (key in c) {
        if (!has(c, key)) continue;
        if (!has(kinds, key) || INPUT_TYPES.indexOf(kinds[key]) < 0) return no('it puts an error beside something that takes no value: ' + shortly(c[key].key));
        if (!textOk(c[key].value, MAX_LINE, true)) return no('the error of ' + c[key].key + ' is not one line of text.');
        out.errors[key] = text(c[key].value);
      }
    }
    if (!out.controls && !out.set && !out.errors && out.message === '') return no('it has nothing to show.');
    return { screen: out };
  }

  // A table's columns and rows ("columns": a list of one-line headings,
  // "rows": a list of rows, each a list of one-line cells, no more than
  // there are columns; no cell has a tab).
  function readTable(c, type, name) {
    var columns, rows, n, i, j, row, keys, cells;
    if (type !== 'table') {
      if (has(c, 'columns') || has(c, 'rows')) return { why: name + ' has columns or rows and is not a table.' };
      return {};
    }
    columns = has(c, 'columns') ? c.columns.value : undefined;
    if (!isArray(columns)) return { why: 'the columns of ' + name + ' are not a list.' };
    n = count(columns);
    if (n < 1 || n > MAX_COLUMNS) return { why: name + ' has not from 1 to ' + MAX_COLUMNS + ' columns.' };
    var headings = [];
    for (i = 1; i <= n; i++) {
      if (!cellOk(element(columns, i))) return { why: 'a column of ' + name + ' is not one line of text.' };
      headings.push(text(element(columns, i)));
    }
    rows = has(c, 'rows') ? c.rows.value : undefined;
    if (has(c, 'rows') && !isArray(rows) && text(rows) !== '') return { why: 'the rows of ' + name + ' are not a list.' };
    if (count(rows) > MAX_CHOICES) return { why: name + ' has more than ' + MAX_CHOICES + ' rows.' };
    var out = [];
    for (i = 1; i <= count(rows); i++) {
      row = element(rows, i);
      if (!isArray(row) || count(row) > n) return { why: 'a row of ' + name + ' is not a list of at most ' + n + ' cells.' };
      keys = keysOf(row);
      cells = [];
      for (j = 0; j < n; j++) cells.push('');
      for (j = 0; j < keys.length; j++) {
        if (!/^[0-9]+$/.test(keys[j]) || Number(keys[j]) < 1 || Number(keys[j]) > n || !cellOk(element(row, keys[j]))) {
          return { why: 'a cell of ' + name + ' is not one line of text.' };
        }
        cells[Number(keys[j]) - 1] = text(element(row, keys[j]));
      }
      out.push(cells);
    }
    return { columns: headings, rows: out };
  }

  // An image's "data": a PNG, JPEG or GIF picture in base64, and nothing
  // else. What it shows is the data: address of the picture's own bytes,
  // written here.
  function readPicture(c, type, name) {
    var data, bytes, kind;
    if (type !== 'image') {
      if (has(c, 'data')) return { why: name + ' has data and is not an image.' };
      return {};
    }
    data = has(c, 'data') ? text(c.data.value) : '';
    if (data === null || data === '') return { why: 'the image ' + name + ' has no data.' };
    if (data.length > MAX_IMAGE_DATA) return { why: 'the image ' + name + ' is too big.' };
    if (!BASE64.test(data)) return { why: 'the data of ' + name + ' is not base64.' };
    if (!textOk(has(c, 'text') ? c.text.value : undefined, MAX_LINE, true)) return { why: 'the text of ' + name + ' is not one line of text.' };
    bytes = fromBase64(data);
    kind = pictureType(bytes);
    if (!kind) return { why: 'the data of ' + name + ' is not a PNG, JPEG or GIF picture.' };
    return { src: 'data:' + kind + ';base64,' + toBase64(bytes) };
  }

  /*
   * problem(screen): empty for a screen this player shows; if not, why
   * it does not. The names "set" and "errors" give are taken to be of a
   * screen with no controls (a screen that sets something needs one
   * shown: player.problem(screen) asks about the one it shows).
   */
  function problem(screen, shown) {
    return read(screen, shown).why || '';
  }

  /*
   * play(element, remote, start, options): asks remote (a connection of
   * beyond-remote.js: BeyondRemote.connect) for the screen the handler
   * start returns, draws it inside element, and from then on answers
   * the user's presses. Gives back the player:
   *
   *   player.ask(call, values)  calls a handler of the server and shows
   *                             its answer (a promise of the answer)
   *   player.show(screen)       shows a screen given here; empty, or why
   *                             it was refused (the screen before stays)
   *   player.press(name)        presses a button of the screen
   *   player.value(name)        what a control of the screen holds now
   *   player.values()           those of every control that takes one
   *   player.controls()         the names of the screen's controls, in order
   *   player.problem(screen)    why a screen would be refused here, or empty
   *   player.status()           the status line's text
   *   player.close()            takes the player out of the page
   *
   * options: title: 'heading' (the default: the screen's title at the
   *            top of the player), 'document' (the page's title) or
   *            'none'
   *          onShow: function (player), called after each answer shown
   */
  function play(where, remote, start, options) {
    options = options || {};
    if (!where || typeof where.appendChild !== 'function' || !where.ownerDocument) {
      throw new TypeError('BeyondScreens.play: the first parameter is the element to draw in');
    }
    if (!remote || typeof remote.call !== 'function') {
      throw new TypeError('BeyondScreens.play: the second parameter is a connection (BeyondRemote.connect)');
    }
    if (start !== null && start !== undefined && !callOk(start)) {
      throw new TypeError("BeyondScreens.play: the first handler is a handler's name");
    }
    var titleTo = options.title === undefined ? 'heading' : options.title;
    if (titleTo !== 'heading' && titleTo !== 'document' && titleTo !== 'none') {
      throw new TypeError("BeyondScreens.play: title is 'heading', 'document' or 'none'");
    }
    var doc = where.ownerDocument;
    var prefix = 'bs' + (++players) + '-';
    var controls = map();       // by name in lower case: { type, name, ... the elements }
    var order = [];             // the names, in the order drawn
    var asked = 0, askedAt = 0, waiting = false, closed = false, drawnOnce = false;

    function make(tag, className) {
      var made = doc.createElement(tag);
      if (className) made.className = className;
      return made;
    }

    function clear(node) {
      while (node.firstChild) node.removeChild(node.firstChild);
    }

    var box = make('div', 'bs-player');
    var heading = make('h1', 'bs-title');
    heading.setAttribute('tabindex', '-1');
    var form = make('form', 'bs-screen');
    form.setAttribute('novalidate', '');
    var status = make('div', 'bs-status');
    status.setAttribute('role', 'status');
    status.setAttribute('aria-live', 'polite');
    if (titleTo === 'heading') box.appendChild(heading);
    box.appendChild(form);
    box.appendChild(status);
    where.appendChild(box);
    heading.hidden = true;
    form.addEventListener('submit', function (event) {
      event.preventDefault();
      pressPrimary();
    });

    function say(words, kind) {
      status.textContent = words || '';
      status.className = 'bs-status' + (kind ? ' bs-' + kind : '');
    }

    function setTitle(words) {
      if (titleTo === 'heading') {
        heading.textContent = words;
        heading.hidden = words === '';
      } else if (titleTo === 'document') {
        doc.title = words;
      }
    }

    // A small text under a control: its error or its hint.
    function note(control, kind, words) {
      var made = make('div', 'bs-' + kind);
      made.id = prefix + control.index + '-' + kind;
      made.textContent = words;
      control[kind] = made;
      control.box.insertBefore(made, kind === 'error' && control.hint ? control.hint : null);
      describe(control);
    }

    function describe(control) {
      var ids = [];
      if (control.error) ids.push(control.error.id);
      if (control.hint) ids.push(control.hint.id);
      var target = control.described || control.focus;
      if (!target) return;
      if (ids.length) target.setAttribute('aria-describedby', ids.join(' '));
      else target.removeAttribute('aria-describedby');
      if (control.error) target.setAttribute('aria-invalid', 'true');
      else target.removeAttribute('aria-invalid');
    }

    function setError(control, words) {
      if (control.error) {
        control.box.removeChild(control.error);
        control.error = null;
      }
      if (words) note(control, 'error', words);
      else describe(control);
    }

    // The label over a control (for those that have one).
    function labelFor(control, id, words, forInput) {
      if (words === '') return null;
      var made = make(forInput ? 'label' : 'div', 'bs-label');
      made.id = prefix + control.index + '-label';
      if (forInput) made.setAttribute('for', id);
      made.textContent = words;
      control.box.appendChild(made);
      return made;
    }

    function draw(screen) {
      var i, row = null, primary = false;
      clear(form);
      controls = map();
      order = [];
      setTitle(screen.title);
      for (i = 0; i < screen.controls.length; i++) {
        var c = screen.controls[i];
        var control = { type: c.type, name: c.name, index: i, choices: c.choices, rows: c.rows ? c.rows.length : 0 };
        var id = prefix + i;
        controls[c.name.toLowerCase()] = control;
        order.push(c.name);
        if (c.type === 'button') {
          var button = make('button', 'bs-button');
          button.type = 'button';
          button.textContent = c.text;
          button.setAttribute('data-name', c.name);
          control.element = control.focus = button;
          control.call = c.call;
          control.send = c.send;
          if (!primary && c.call !== '') {
            primary = true;
            control.primary = true;
            button.className = 'bs-button bs-primary';
          }
          (function (name) {
            button.addEventListener('click', function () { press(name); });
          })(c.name);
          // buttons one after another stand in a row
          if (!row) {
            row = make('div', 'bs-buttons');
            form.appendChild(row);
          }
          row.appendChild(button);
          continue;
        }
        row = null;
        control.box = make('div', 'bs-control bs-kind-' + c.type);
        control.box.setAttribute('data-name', c.name);
        form.appendChild(control.box);
        switch (c.type) {
          case 'heading':
            control.element = make('h2', 'bs-heading');
            control.element.textContent = c.text;
            control.box.appendChild(control.element);
            // a first heading that says the title again, word for word,
            // under the title: said once (the stack player's title is
            // its window's, so there the heading is the only one seen)
            control.twin = i === 0 && titleTo === 'heading' && screen.title !== '';
            if (control.twin) control.box.hidden = c.text === screen.title;
            break;
          case 'label':
            control.element = make('p', 'bs-text');
            control.element.textContent = c.text;
            control.box.appendChild(control.element);
            break;
          case 'field':
          case 'password':
            labelFor(control, id, c.label, true);
            control.element = control.focus = make('input', 'bs-input');
            control.element.type = c.type === 'password' ? 'password' : 'text';
            control.element.id = id;
            // (a password is never given to the page by the server's screen,
            // as the stack player shows none; "set" can give one)
            control.element.value = c.type === 'password' ? '' : firstLine(text(c.value));
            control.element.addEventListener('keydown', function (event) {
              if (event.key === 'Enter' && !event.isComposing) {
                event.preventDefault();
                pressPrimary();
              }
            });
            control.box.appendChild(control.element);
            break;
          case 'area':
            labelFor(control, id, c.label, true);
            control.element = control.focus = make('textarea', 'bs-input');
            control.element.id = id;
            control.element.rows = 5;
            control.element.value = text(c.value);
            control.box.appendChild(control.element);
            break;
          case 'checkbox':
            var holder = make('label', 'bs-check');
            control.element = control.focus = make('input', 'bs-checkbox');
            control.element.type = 'checkbox';
            control.element.id = id;
            control.element.checked = isTrue(c.value);
            var words = make('span', 'bs-check-text');
            words.textContent = c.text;
            holder.appendChild(control.element);
            holder.appendChild(words);
            control.box.appendChild(holder);
            break;
          case 'list':
            labelFor(control, id, c.label, true);
            control.element = control.focus = make('select', 'bs-list');
            control.element.id = id;
            // (a list box, never a drop-down: it can have no line chosen)
            control.element.size = Math.max(2, Math.min(c.choices.length, 8));
            for (var j = 0; j < c.choices.length; j++) {
              var option = make('option');
              option.textContent = c.choices[j];
              option.value = String(j + 1);
              control.element.appendChild(option);
            }
            control.box.appendChild(control.element);
            setValue(control, c.value);
            break;
          case 'radio':
            control.element = make('fieldset', 'bs-radios');
            if (c.label !== '') {
              var legend = make('legend', 'bs-label');
              legend.textContent = c.label;
              control.element.appendChild(legend);
            }
            control.radios = [];
            for (var k = 0; k < c.choices.length; k++) {
              var choice = make('label', 'bs-check');
              var radio = make('input', 'bs-radio');
              radio.type = 'radio';
              radio.name = id;
              radio.id = id + '-' + (k + 1);
              radio.value = String(k + 1);
              var said = make('span', 'bs-check-text');
              said.textContent = c.choices[k];
              choice.appendChild(radio);
              choice.appendChild(said);
              control.element.appendChild(choice);
              control.radios.push(radio);
            }
            control.focus = control.radios[0];
            control.described = control.element;
            control.box.appendChild(control.element);
            setValue(control, c.value);
            break;
          case 'table':
            var caption = labelFor(control, id, c.label, false);
            var scroll = make('div', c.columns.length >= 4 ? 'bs-table-box bs-table-box-wide' : 'bs-table-box');
            // (a table of four columns or more is too wide for a phone:
            // there the stylesheet makes a card of each row, with the
            // column's name, data-label, before each of its cells)
            var grid = make('table', c.columns.length >= 4 ? 'bs-table bs-table-wide' : 'bs-table');
            grid.id = id;
            if (caption) grid.setAttribute('aria-labelledby', caption.id);
            var head = make('thead'), line = make('tr'), cell;
            cell = make('th', 'bs-pick');
            cell.setAttribute('aria-hidden', 'true');
            line.appendChild(cell);
            for (var m = 0; m < c.columns.length; m++) {
              cell = make('th');
              cell.setAttribute('scope', 'col');
              cell.textContent = c.columns[m];
              line.appendChild(cell);
            }
            head.appendChild(line);
            grid.appendChild(head);
            var body = make('tbody');
            control.radios = [];
            for (var r = 0; r < c.rows.length; r++) {
              line = make('tr');
              cell = make('td', 'bs-pick');
              var pick = make('input', 'bs-radio');
              pick.type = 'radio';
              pick.name = id;
              pick.id = id + '-' + (r + 1);
              pick.value = String(r + 1);
              pick.setAttribute('aria-label', 'Row ' + (r + 1) + ': ' + c.rows[r].join(', '));
              cell.appendChild(pick);
              line.appendChild(cell);
              for (var q = 0; q < c.columns.length; q++) {
                cell = make('td');
                cell.setAttribute('data-label', c.columns[q]);
                cell.textContent = c.rows[r][q];
                line.appendChild(cell);
              }
              (function (mine, picked, tableRow) {
                // a click anywhere on the row chooses it
                tableRow.addEventListener('click', function () {
                  choose(mine, picked);
                });
                picked.addEventListener('change', function () { markRows(mine); });
              })(control, pick, line);
              body.appendChild(line);
              control.radios.push(pick);
            }
            grid.appendChild(body);
            scroll.appendChild(grid);
            control.element = control.described = grid;
            control.focus = control.radios[0] || null;
            control.box.appendChild(scroll);
            setValue(control, c.value);
            break;
          case 'image':
            labelFor(control, id, c.label, false);
            control.element = make('img', 'bs-image');
            control.element.alt = c.text;
            if (c.text !== '') control.element.title = c.text;
            control.element.src = c.picture;
            control.box.appendChild(control.element);
            break;
        }
        if (c.error !== '') note(control, 'error', c.error);
        if (c.hint !== '') note(control, 'hint', c.hint);
      }
    }

    function firstLine(words) {
      return words.split(/\r\n|\r|\n/)[0];
    }

    // One radio button of a control chosen, and the others not (as a
    // browser keeps them; said here, not left to it)
    function choose(control, picked) {
      for (var i = 0; i < control.radios.length; i++) control.radios[i].checked = control.radios[i] === picked;
      if (control.type === 'table') markRows(control);
    }

    function markRows(control) {
      for (var i = 0; i < control.radios.length; i++) {
        var line = control.radios[i].parentNode && control.radios[i].parentNode.parentNode;
        if (line) line.className = control.radios[i].checked ? 'bs-chosen' : '';
      }
    }

    // Puts a value into a control of the screen, as the user could (and
    // for "set": a heading's, a label's or a button's text).
    function setValue(control, value) {
      var words = text(value), i;
      if (words === null) return;
      switch (control.type) {
        case 'heading':
        case 'label':
          control.element.textContent = words;
          if (control.twin) control.box.hidden = words === heading.textContent;
          break;
        case 'area':
        case 'password':
          control.element.value = words;
          break;
        case 'field':
          control.element.value = firstLine(words);
          break;
        case 'button':
          control.element.textContent = firstLine(words);
          break;
        case 'list':
          control.element.selectedIndex = -1;
          if (words !== '') {
            for (i = 0; i < control.choices.length; i++) {
              if (control.choices[i].toLowerCase() === words.toLowerCase()) {
                control.element.selectedIndex = i;
                break;
              }
            }
          }
          break;
        case 'checkbox':
          control.element.checked = isTrue(value);
          break;
        case 'radio':
          for (i = 0; i < control.radios.length; i++) control.radios[i].checked = false;
          if (words !== '') {
            for (i = 0; i < control.choices.length; i++) {
              if (control.choices[i].toLowerCase() === words.toLowerCase()) {
                control.radios[i].checked = true;
                break;
              }
            }
          }
          break;
        case 'table':
          for (i = 0; i < control.radios.length; i++) control.radios[i].checked = false;
          if (/^\s*[0-9]+\s*$/.test(words) && Number(words) >= 1 && Number(words) <= control.radios.length) {
            control.radios[Number(words) - 1].checked = true;
          }
          markRows(control);
          break;
      }
    }

    // What a control of the screen holds now.
    function valueOf(control) {
      var i;
      switch (control.type) {
        case 'field':
        case 'area':
        case 'password':
          return control.element.value;
        case 'heading':
        case 'label':
        case 'button':
          return control.element.textContent;
        case 'list':
          i = control.element.selectedIndex;
          return i >= 0 && i < control.choices.length ? control.choices[i] : '';
        case 'checkbox':
          return control.element.checked === true;
        case 'radio':
          for (i = 0; i < control.radios.length; i++) if (control.radios[i].checked) return control.choices[i];
          return '';
        case 'table':
          for (i = 0; i < control.radios.length; i++) if (control.radios[i].checked) return i + 1;
          return '';
      }
      return '';
    }

    function find(name) {
      var t = text(name);
      return t !== null && has(controls, t.toLowerCase()) ? controls[t.toLowerCase()] : null;
    }

    function shownKinds() {
      var kinds = map(), key;
      for (key in controls) if (has(controls, key)) kinds[key] = controls[key].type;
      return kinds;
    }

    // Shows what a server's answer describes, or says why it cannot.
    function show(value) {
      if (closed) return 'the player is closed.';
      var got = read(value, shownKinds()), screen = got.screen, i, key;
      if (!screen) {
        say('The server sent a screen this player will not show: ' + got.why, 'bad');
        return got.why;
      }
      var errors = screen.errors;
      if (screen.controls) {
        if (errors) {
          for (i = 0; i < screen.controls.length; i++) {
            key = screen.controls[i].name.toLowerCase();
            screen.controls[i].error = has(errors, key) ? errors[key] : '';
          }
        }
        draw(screen);
        if (drawnOnce) {
          // (a new screen: where a reader of the screen is put)
          var first = titleTo === 'heading' && screen.title !== '' ? heading : null;
          if (first && typeof first.focus === 'function') first.focus({ preventScroll: false });
        }
        drawnOnce = true;
      }
      if (screen.set) {
        for (i = 0; i < screen.set.length; i++) {
          if (has(controls, screen.set[i].name)) setValue(controls[screen.set[i].name], screen.set[i].value);
        }
      }
      if (errors && !screen.controls) {
        // the screen as the user left it, with errors beside the controls
        // named and none beside the others
        for (key in controls) {
          if (!has(controls, key) || !controls[key].box) continue;
          if (INPUT_TYPES.indexOf(controls[key].type) < 0) continue;
          setError(controls[key], has(errors, key) ? errors[key] : '');
        }
      }
      if (screen.message !== '') say(screen.message);
      return '';
    }

    function ask(call, values) {
      if (closed) return Promise.resolve(undefined);
      if (!callOk(call)) {
        say('That is not the name of a handler: ' + shortly(call), 'bad');
        return Promise.resolve(undefined);
      }
      var mine = ++asked;
      askedAt = Date.now();
      waiting = true;
      form.setAttribute('aria-busy', 'true');
      say('Waiting for the server...', 'wait');
      var params = values && Object.keys(values).length ? [values] : [];
      var sent;
      try {
        sent = Promise.resolve(remote.call.apply(remote, [text(call)].concat(params)));
      } catch (error) {
        sent = Promise.reject(error);
      }
      return sent.then(function (answer) {
        if (mine !== asked || closed) return answer;
        waiting = false;
        form.removeAttribute('aria-busy');
        say('');
        show(answer);
        if (typeof options.onShow === 'function') options.onShow(player);
        return answer;
      }, function (error) {
        if (mine !== asked || closed) return undefined;
        waiting = false;
        form.removeAttribute('aria-busy');
        say((error && error.message) || 'The server could not be reached.', 'bad');
        if (typeof options.onShow === 'function') options.onShow(player);
        return undefined;
      });
    }

    // A click on a button of the screen: a button with a call sends the
    // values and waits for what to show next.
    function press(name) {
      var control = find(name), values = {}, i, key, other;
      if (!control || control.type !== 'button' || control.call === '' || closed) return Promise.resolve(undefined);
      // a second click while the answer is waited for sends nothing again
      if (waiting && Date.now() - askedAt < PATIENCE) {
        say('Waiting for the server...', 'wait');
        return Promise.resolve(undefined);
      }
      if (control.send) {
        for (i = 0; i < control.send.length; i++) {
          other = find(control.send[i]);
          if (other) values[other.name] = valueOf(other);
        }
      } else {
        for (key in controls) {
          if (has(controls, key) && INPUT_TYPES.indexOf(controls[key].type) >= 0) values[controls[key].name] = valueOf(controls[key]);
        }
      }
      return ask(control.call, values);
    }

    // Return in a one-line field presses the screen's first button that
    // does something, as a dialog's default button would.
    function pressPrimary() {
      for (var i = 0; i < order.length; i++) {
        var control = find(order[i]);
        if (control && control.primary) return press(control.name);
      }
      return Promise.resolve(undefined);
    }

    var player = {
      ask: ask,
      show: show,
      press: press,
      value: function (name) {
        var control = find(name);
        return control ? valueOf(control) : '';
      },
      values: function () {
        var out = {}, i, control;
        for (i = 0; i < order.length; i++) {
          control = find(order[i]);
          if (INPUT_TYPES.indexOf(control.type) >= 0) out[control.name] = valueOf(control);
        }
        return out;
      },
      controls: function () { return order.slice(); },
      problem: function (screen) { return read(screen, shownKinds()).why || ''; },
      status: function () { return status.textContent; },
      close: function () {
        closed = true;
        if (box.parentNode) box.parentNode.removeChild(box);
      },
      element: box
    };
    if (start !== null && start !== undefined) ask(start);
    return player;
  }

  var api = { play: play, problem: problem, version: SCREENS };
  if (typeof module === 'object' && module.exports) module.exports = api;
  else root.BeyondScreens = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
