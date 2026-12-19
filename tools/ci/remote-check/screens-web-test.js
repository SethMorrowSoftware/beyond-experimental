// Beyond Remote: the web screen player (tools/remote/client/
// beyond-screens.js) against the screens sample and the hostile server of
// the stack player's test (tools/ci/remote_check.py runs it with node:
// argv[2] the sample's remote.lc, argv[3] the hostile page, argv[4]
// beyond-remote.js, argv[5] beyond-screens.js).
//
// node has no page, so the player draws into a document of this file's
// own: one that keeps every element made, every attribute and every
// property set, and refuses what the player must never use (HTML, a
// handler of an event as an attribute, a style, an address but a
// picture's data). What the player makes is then held to a list.
//
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const path = require('path');
const sampleUrl = process.argv[2];
const hostileUrl = process.argv[3];
const BeyondRemote = require(path.resolve(process.argv[4]));
const BeyondScreens = require(path.resolve(process.argv[5]));

function check(name, ok, why) {
  console.log(ok ? 'PASS web player: ' + name : 'FAIL web player: ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

// ---- a document that keeps what is done to it

const TAGS = new Set(['div', 'h1', 'h2', 'p', 'form', 'label', 'input', 'textarea', 'select', 'option', 'button',
  'fieldset', 'legend', 'span', 'table', 'thead', 'tbody', 'tr', 'th', 'td', 'img']);
const ATTRIBUTES = new Set(['tabindex', 'novalidate', 'role', 'aria-live', 'aria-busy', 'aria-describedby', 'aria-invalid',
  'aria-labelledby', 'aria-hidden', 'aria-label', 'data-name', 'data-label', 'for', 'scope']);
const PROPERTIES = new Set(['className', 'id', 'type', 'value', 'checked', 'textContent', 'hidden', 'size', 'rows', 'name',
  'alt', 'title', 'src', 'selectedIndex']);
const broken = [];

class FakeText {
  constructor(text) { this.text = text; this.parentNode = null; this.nodeType = 3; }
  get textContent() { return this.text; }
}

class FakeElement {
  constructor(doc, tag) {
    this.ownerDocument = doc;
    this.tagName = tag.toUpperCase();
    this.childNodes = [];
    this.attributes = new Map();
    this.listeners = {};
    this.parentNode = null;
    this.nodeType = 1;
    this.props = {};
  }
  get firstChild() { return this.childNodes[0] || null; }
  get children() { return this.childNodes.filter((n) => n.nodeType === 1); }
  appendChild(node) { return this.insertBefore(node, null); }
  insertBefore(node, before) {
    if (node.parentNode) node.parentNode.removeChild(node);
    const at = before ? this.childNodes.indexOf(before) : -1;
    if (at < 0) this.childNodes.push(node); else this.childNodes.splice(at, 0, node);
    node.parentNode = this;
    return node;
  }
  removeChild(node) {
    const at = this.childNodes.indexOf(node);
    if (at < 0) throw new Error('not a child');
    this.childNodes.splice(at, 1);
    node.parentNode = null;
    return node;
  }
  setAttribute(name, value) {
    if (!ATTRIBUTES.has(name)) broken.push('attribute ' + name);
    this.attributes.set(name, String(value));
  }
  getAttribute(name) { return this.attributes.has(name) ? this.attributes.get(name) : null; }
  removeAttribute(name) { this.attributes.delete(name); }
  addEventListener(type, fn) { (this.listeners[type] = this.listeners[type] || []).push(fn); }
  dispatch(type, extra) {
    const event = Object.assign({ type, target: this, defaultPrevented: false,
      preventDefault() { this.defaultPrevented = true; } }, extra || {});
    for (let at = this; at; at = at.parentNode) {
      for (const fn of (at.listeners && at.listeners[type]) || []) fn.call(at, event);
    }
    return event;
  }
  focus() { this.ownerDocument.activeElement = this; }
  get textContent() { return this.childNodes.map((n) => n.textContent).join(''); }
  set textContent(value) {
    for (const node of this.childNodes) node.parentNode = null;
    this.childNodes = [new FakeText(String(value))];
    this.childNodes[0].parentNode = this;
  }
}

function fakeDocument() {
  const doc = { title: '', activeElement: null, made: [] };
  doc.createElement = function (tag) {
    if (!TAGS.has(tag)) broken.push('element ' + tag);
    const made = new FakeElement(doc, tag);
    doc.made.push(made);
    return new Proxy(made, {
      set(target, prop, value, receiver) {
        if (typeof prop === 'string' && !PROPERTIES.has(prop) && !['childNodes', 'parentNode'].includes(prop)) {
          broken.push('property ' + prop);
        }
        if (prop === 'src' && !/^data:image\/(png|jpeg|gif);base64,[A-Za-z0-9+/]+=*$/.test(value)) broken.push('src ' + String(value).slice(0, 40));
        if (typeof prop === 'string' && PROPERTIES.has(prop) && prop !== 'textContent') target.props[prop] = value;
        return Reflect.set(target, prop, value, receiver);
      }
    });
  };
  doc.root = new Proxy(new FakeElement(doc, 'div'), {});
  return doc;
}

// The tree as text: to see that a refused screen changed nothing.
function tree(node) {
  if (node.nodeType === 3) return JSON.stringify(node.text);
  const props = Object.keys(node.props).sort().map((k) => k + '=' + JSON.stringify(node.props[k])).join(' ');
  const attrs = Array.from(node.attributes).sort().map(([k, v]) => k + '=' + JSON.stringify(v)).join(' ');
  return '<' + node.tagName + ' ' + props + ' ' + attrs + '>' + node.childNodes.map(tree).join('') + '</>';
}

function all(node, out) {
  out = out || [];
  if (node.nodeType === 1) {
    out.push(node);
    for (const child of node.childNodes) all(child, out);
  }
  return out;
}

function byName(doc, name) {
  return all(doc.root).find((n) => n.getAttribute('data-name') === name) || null;
}

function inputOf(doc, name) {
  const box = byName(doc, name);
  return box ? all(box).find((n) => ['INPUT', 'TEXTAREA', 'SELECT'].includes(n.tagName)) || null : null;
}

// ---- a connection whose calls are counted

function connection(url) {
  const sent = [];
  const remote = BeyondRemote.connect(url, {
    fetch(address, init) {
      sent.push(JSON.parse(init.body));
      return fetch(address, init);
    }
  });
  return { remote, sent };
}

function wait(ms) { return new Promise((resolve) => setTimeout(resolve, ms)); }

async function main() {
  // ---- what is refused, without a server
  const ok = { screens: 1, title: 'T', controls: [{ type: 'label', name: 'one', text: 'x' }] };
  check('a plain screen is shown', BeyondScreens.problem(ok) === '', BeyondScreens.problem(ok));
  check('keys and kinds in another case are the same keys and kinds, as to the stack player',
    BeyondScreens.problem({ Screens: 1, CONTROLS: [{ TYPE: 'Label', Name: 'one' }] }) === '',
    BeyondScreens.problem({ Screens: 1, CONTROLS: [{ TYPE: 'Label', Name: 'one' }] }));
  check('a key given twice in two cases is refused',
    /twice/.test(BeyondScreens.problem({ screens: 1, title: 'a', Title: 'b', message: 'x' })), '');
  check('"__proto__" is a key it does not know, never a way into the object',
    /does not know: __proto__/.test(BeyondScreens.problem(JSON.parse('{"screens":1,"message":"x","__proto__":{"controls":[]}}'))),
    BeyondScreens.problem(JSON.parse('{"screens":1,"message":"x","__proto__":{"controls":[]}}')));
  check('a control named "constructor" or "toString" is a name like any other',
    BeyondScreens.problem({ screens: 1, controls: [{ type: 'field', name: 'constructor' }, { type: 'field', name: 'toString' }] }) === '', '');
  check('a set of "constructor" with no such control is refused',
    /not on the screen: constructor/.test(BeyondScreens.problem({ screens: 1, set: { constructor: 'x' } })), '');
  check('an empty list of controls is no list, as to the stack player',
    BeyondScreens.problem({ screens: 1, controls: [] }) === 'its controls are not a list.', BeyondScreens.problem({ screens: 1, controls: [] }));
  check('version "1" as a text is version 1', BeyondScreens.problem({ screens: '1', message: 'x' }) === '', '');
  check('version 2 is refused', /version 1/.test(BeyondScreens.problem({ screens: 2, message: 'x' })), '');
  check('a name of the stack player\'s own (rp_) is refused in any case',
    /plain name/.test(BeyondScreens.problem({ screens: 1, controls: [{ type: 'label', name: 'RP_status' }] })), '');
  check('an image of SVG, which can hold script, is refused',
    /not a PNG, JPEG or GIF/.test(BeyondScreens.problem({ screens: 1, controls: [{ type: 'image', name: 'p',
      data: Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" onload="alert(1)"/>').toString('base64') }] })), '');

  // a picture's data with line breaks in it, as base64 often has, is shown
  // from an address the player wrote, with none
  const pictureDoc = fakeDocument();
  const shower = BeyondScreens.play(pictureDoc.root, { call() { return Promise.resolve(null); } }, null);
  const png = 'iVBORw0KGgoAAAANSUhEUgAAAAQAAAACCAIAAADwyuo0AAAAEElEQVR4nGPQz38LRwzIHACaogxZ17skDAAAAABJRU5ErkJggg==';
  const why = shower.show({ screens: 1, controls: [{ type: 'image', name: 'pic', data: png.slice(0, 20) + '\r\n' + png.slice(20, 50) + '\n ' + png.slice(50) }] });
  const shownPicture = all(pictureDoc.root).find((n) => n.tagName === 'IMG');
  check('a picture\'s data with line breaks is shown from an address of its own bytes, written by the player',
    why === '' && shownPicture && shownPicture.src === 'data:image/png;base64,' + png, why + ' ' + (shownPicture && shownPicture.src));

  // a first heading that says the title again is shown once, under the
  // title; one that says something else, or is not first, is shown; and
  // where the title is not drawn as a heading, the heading is the one seen
  const twinDoc = fakeDocument();
  const twin = BeyondScreens.play(twinDoc.root, { call() { return Promise.resolve(null); } }, null);
  const twinScreen = (title, top) => ({ screens: 1, title, controls: [{ type: 'heading', name: 'top', text: top },
    { type: 'heading', name: 'second', text: title }] });
  twin.show(twinScreen('Write to us', 'Write to us'));
  const titleOf = (d) => all(d.root).find((n) => n.className === 'bs-title');
  check('a first heading that repeats the title is not shown a second time',
    byName(twinDoc, 'top').hidden === true && titleOf(twinDoc).hidden === false && titleOf(twinDoc).textContent === 'Write to us'
    && !byName(twinDoc, 'second').hidden && JSON.stringify(twin.controls()) === '["top","second"]', String(byName(twinDoc, 'top').hidden));
  twin.show({ screens: 1, set: { top: 'Thank you' } });
  check('and is shown once it is set to other words', !byName(twinDoc, 'top').hidden && byName(twinDoc, 'top').textContent === 'Thank you', '');
  twin.show(twinScreen('Print shop', 'Welcome to the print shop'));
  check('a first heading of its own words is shown under the title', !byName(twinDoc, 'top').hidden, '');
  const bareDoc = fakeDocument();
  BeyondScreens.play(bareDoc.root, { call() { return Promise.resolve(null); } }, null, { title: 'document' })
    .show(twinScreen('Write to us', 'Write to us'));
  check('with the title in the page\'s title, the heading is the one shown', !byName(bareDoc, 'top').hidden && bareDoc.title === 'Write to us', '');

  // ---- the hostile server
  const doc = fakeDocument();
  const { remote, sent } = connection(hostileUrl);
  let shown = 0;
  const player = BeyondScreens.play(doc.root, remote, 'plain', { onShow() { shown++; } });
  for (let i = 0; i < 100 && shown < 1; i++) await wait(50);
  check('its plain screen is drawn', JSON.stringify(player.controls()) === '["one","go"]' && player.value('one') === 'one'
    && doc.root.textContent.startsWith('Hostile'), JSON.stringify(player.controls()) + ' ' + doc.root.textContent);
  const before = tree(doc.root.childNodes[0].childNodes[1]);
  const cases = ('version,no-version,kind,widget,script-key,behavior-key,html-key,rect-key,top-key,kind-list,key-list,top-key-list,'
    + 'name-line,name-space,name-quote,name-own,name-number,name-long,name-twice,name-list,call-words,call-on-label,call-list,'
    + 'send-stranger,send-label,text-list,text-long,button-lines,many,choices-on-button,choice-lines,choice-list,controls-text,'
    + 'control-text,set-stranger,set-unknown,set-list,nothing,not-a-screen,number,radio-none,radio-many,table-no-columns,'
    + 'table-many-columns,table-tab,table-wide-row,table-row-text,columns-on-field,image-not-picture,image-not-base64,image-none,'
    + 'image-big,data-on-label,hint-on-button,error-lines,errors-on-label,errors-unknown,errors-text,set-image,set-start').split(',');
  const notRefused = [];
  for (const which of cases) {
    await player.ask('hostile', { which });
    const said = player.status();
    if (!said.startsWith('The server sent a screen this player will not show:') || tree(doc.root.childNodes[0].childNodes[1]) !== before
        || said.length > 200) {
      notRefused.push(which + ' (' + said.slice(0, 80) + ')');
    }
  }
  check('each of the ' + cases.length + ' screens the stack player refuses is refused, and the screen before it stays',
    notRefused.length === 0, notRefused.join('; '));
  await player.ask('hostile', { which: 'throws' });
  check('an error of the server\'s own shows nothing of it',
    player.status() !== '' && !player.status().includes('kSecretOfTheServer') && tree(doc.root.childNodes[0].childNodes[1]) === before,
    player.status());

  // markup is text
  await player.ask('hostile', { which: 'markup' });
  const markup = '<a href="http://example.org/">click</a> <b>bold</b> &amp; <script>x</script>';
  check('markup is shown as it was written', player.value('one') === markup && byName(doc, 'one').textContent === markup
    && inputOf(doc, 'typed').value === '<p>go stack "x"</p>', player.value('one'));
  check('no element was made of it', !all(doc.root).some((n) => ['A', 'B', 'SCRIPT'].includes(n.tagName)), '');
  const pick = inputOf(doc, 'pick');
  check('a list\'s lines are lines, whatever they start with', pick && pick.tagName === 'SELECT'
    && pick.children.map((o) => o.textContent).join('|') === '(disabled?|-|!c checked/Q|tag' && pick.selectedIndex === 1,
    pick && pick.children.map((o) => o.textContent).join('|'));
  check('a button\'s text is its text and a title that reads like script is a title',
    byName(doc, 'go').textContent === '&Go/Q|quit' && doc.root.childNodes[0].childNodes[0].textContent === 'the script of me', '');
  let count = sent.length;
  await player.press('go');
  check('a press sends the fields and lists of the screen and nothing else',
    sent.length === count + 1 && JSON.stringify(sent[sent.length - 1].params) === JSON.stringify([{ typed: '<p>go stack "x"</p>', pick: '-' }])
    && player.value('one') === 'pick=-;typed=<p>go stack "x"</p>;', JSON.stringify(sent[sent.length - 1]) + ' ' + player.value('one'));

  // the newer kinds
  await player.ask('hostile', { which: 'kinds' });
  check('a screen of the newer kinds is drawn', JSON.stringify(player.controls()) === '["one","two","typed","finish","prices","pic","go"]',
    JSON.stringify(player.controls()) + ' ' + player.status());
  check('a radio control shows its choices, the one given chosen', player.value('finish') === 'gold'
    && all(byName(doc, 'finish')).filter((n) => n.tagName === 'INPUT' && n.type === 'radio').length === 3, player.value('finish'));
  const table = all(byName(doc, 'prices')).find((n) => n.tagName === 'TABLE');
  check('a table shows its headings and rows, the row given chosen', player.value('prices') === 2 && table
    && table.textContent === 'QtyEachTotal1012.5125100<b>9.50</b>', table && table.textContent);
  // (a table of fewer than four columns is drawn as it always was; of
  // four or more it is given a second class, by which the stylesheet
  // makes a card of each row on a phone, each cell under its heading)
  const labels = table ? all(table).filter((n) => n.tagName === 'TD' && n.getAttribute('data-label') !== null)
    .map((n) => n.getAttribute('data-label')) : [];
  check('a table of three columns keeps its one class, and each cell knows its heading',
    table && table.className === 'bs-table' && labels.join(',') === 'Qty,Each,Total,Qty,Each,Total', (table && table.className) + ' ' + labels.join(','));
  const img = all(byName(doc, 'pic')).find((n) => n.tagName === 'IMG');
  check('an image is drawn from its data, as a PNG of its own address', img && img.src.startsWith('data:image/png;base64,iVBORw0KGgo')
    && img.alt === 'Four blue dots', img && img.src.slice(0, 40));
  const typed = inputOf(doc, 'typed');
  const hint = all(byName(doc, 'typed')).find((n) => n.className === 'bs-hint');
  check('a hint is shown under its control, and the control is described by it', hint && hint.textContent === 'From 1 to 10000.'
    && typed.getAttribute('aria-describedby') === hint.id && typed.value === '12', hint && hint.textContent);
  const tableError = all(byName(doc, 'prices')).find((n) => n.className === 'bs-error');
  check('an error is shown under its control', tableError && tableError.textContent === 'Pick a row.'
    && table.getAttribute('aria-invalid') === 'true', tableError && tableError.textContent);
  // the user chooses another radio button and the first row, and types
  const radios = all(byName(doc, 'finish')).filter((n) => n.tagName === 'INPUT');
  radios[0].checked = true; radios[1].checked = false;
  radios[0].dispatch('change');
  const rows = all(table).filter((n) => n.tagName === 'TR').slice(1);
  rows[0].dispatch('click');
  typed.value = '0';
  check('a click on a row chooses it, and only it', player.value('prices') === 1 && rows[0].className === 'bs-chosen'
    && rows[1].className === '', String(player.value('prices')));
  count = sent.length;
  await player.press('go');
  check('a press sends the radio\'s choice and the table\'s row',
    JSON.stringify(sent[sent.length - 1].params) === JSON.stringify([{ typed: '0', finish: 'plain', prices: 1 }]),
    JSON.stringify(sent[sent.length - 1].params));
  await player.ask('hostile', { which: 'kinds' });
  typed.value = '';
  inputOf(doc, 'typed').value = '0';
  all(byName(doc, 'finish')).filter((n) => n.tagName === 'INPUT')[0].checked = true;
  all(byName(doc, 'finish')).filter((n) => n.tagName === 'INPUT')[1].checked = false;
  await player.ask('hostile', { which: 'errors' });
  const typedError = all(byName(doc, 'typed')).find((n) => n.className === 'bs-error');
  check('an answer of errors alone puts them beside the controls named', typedError
    && typedError.textContent === 'Enter a number from 1 to 10000.' && player.status() === 'Check the quantity.'
    && inputOf(doc, 'typed').getAttribute('aria-describedby').split(' ').includes(typedError.id), player.status());
  check('and takes away those of the others', !all(byName(doc, 'prices')).some((n) => n.className === 'bs-error')
    && all(byName(doc, 'prices')).find((n) => n.tagName === 'TABLE').getAttribute('aria-invalid') === null, '');
  check('and keeps what the user entered', player.value('typed') === '0' && player.value('finish') === 'plain'
    && player.value('prices') === 2, JSON.stringify(player.values()));

  // Return in a one-line field presses the first button with a call; a
  // second press while the answer is waited for sends nothing
  count = sent.length;
  const enter = inputOf(doc, 'typed').dispatch('keydown', { key: 'Enter' });
  const again = player.press('go');
  await again;
  for (let i = 0; i < 100 && player.status().startsWith('Waiting'); i++) await wait(50);
  check('Return in a field presses the first button that calls, and a second press while it waits sends nothing',
    enter.defaultPrevented && sent.length === count + 1, (sent.length - count) + ' calls');

  // what the player made, held to its list
  check('it made only the elements, attributes and properties of its list, and every picture is a data: address of a picture',
    broken.length === 0, broken.join(', '));
  check('no element of the page was given a name of the server\'s for an id',
    !all(doc.root).some((n) => typeof n.id === 'string' && n.id !== '' && !/^bs\d+-[0-9a-z-]+$/.test(n.id)), '');

  // ---- the sample, as a user would use it
  const doc2 = fakeDocument();
  const sample = connection(sampleUrl);
  let shown2 = 0;
  const order = BeyondScreens.play(doc2.root, sample.remote, 'screenStart', { onShow() { shown2++; } });
  for (let i = 0; i < 100 && shown2 < 1; i++) await wait(50);
  check('the sample\'s order form is drawn', JSON.stringify(order.controls()) === '["top","quantity","finish","loyal","total","quote","details","shop"]'
    && order.value('quantity') === '250' && order.value('finish') === 'plain' && order.value('loyal') === false,
    JSON.stringify(order.controls()) + ' ' + JSON.stringify(order.values()));
  inputOf(doc2, 'finish').selectedIndex = 2;
  await order.press('quote');
  check('a press of Quote shows the price the server worked out', order.value('total') === 'Total: 616.78'
    && order.value('finish') === 'gold', order.value('total') + ' ' + order.status());
  await order.press('shop');
  check('a button leads to another screen, and the title is the new screen\'s', order.controls().includes('catalogue')
    || doc2.root.childNodes[0].childNodes[0].textContent === 'Print shop', JSON.stringify(order.controls()));
  check('the new screen\'s title is where a reader of the screen is put', doc2.activeElement === doc2.root.childNodes[0].childNodes[0], '');
  order.close();
  check('close takes the player out of the page', doc2.root.childNodes.length === 0, '');
  check('and the sample\'s screens too were drawn with only what the list has', broken.length === 0, broken.join(', '));
  console.log('DONE');
}

main().catch((error) => {
  console.log('FAIL web player: the test ran: ' + (error && error.stack || error));
  console.log('DONE');
});
