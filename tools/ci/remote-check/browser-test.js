// Beyond Remote: the sample's web page in a real browser, used as a
// person would, and another site's page trying to use the visitor's
// session (tools/ci/remote_check.py runs it with node when Playwright
// and its browser are there; argv[2] is the port of a try-out server on
// 127.0.0.1, argv[3] the browser: chromium, firefox or webkit).
// "localhost" names the same server and is another site to the browser.
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const port = process.argv[2];
const kind = process.argv[3] || 'chromium';
const site = 'http://127.0.0.1:' + port;
const other = 'http://localhost:' + port;

function check(name, ok, why) {
  console.log(ok ? 'PASS browser ' + name : 'FAIL browser ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

async function text(page, id, not) {
  // the text of an <output> once it is no longer what it was
  await page.waitForFunction(([i, n]) => {
    const t = document.getElementById(i).textContent;
    return t !== '' && t !== n;
  }, [id, not === undefined ? '' : not], { timeout: 30000 });
  return page.textContent('#' + id);
}

async function until(page, id, wanted) {
  // the text of an element once it is what is wanted (the page asks for
  // a price whenever something changes, so an <output> can pass through
  // other texts on its way), or what it was when the wait ran out
  try {
    await page.waitForFunction(([i, w]) => document.getElementById(i).textContent === w, [id, wanted], { timeout: 30000 });
  } catch (e) { /* the check that follows says what was there */ }
  return page.textContent('#' + id);
}

async function main() {
  const playwright = require('playwright');
  const browser = await playwright[kind].launch();
  try {
    const context = await browser.newContext();
    const page = await context.newPage();
    const errors = [];
    page.on('pageerror', (e) => errors.push(String(e)));
    await page.goto(site + '/');
    check('the page opens and says nobody is signed in', (await text(page, 'who')) === 'Not signed in.', await page.textContent('#who'));

    // the page asks for a price by itself, and for the ladder of prices
    let quote = await until(page, 'quote', '250 in gold: 2374.24 (9.50 each)');
    check('the page opens with a quote', quote === '250 in gold: 2374.24 (9.50 each)', quote);
    check('in large figures too', (await page.textContent('#price')) === '2,374.24', await page.textContent('#price'));
    await page.waitForSelector('#ladder tbody tr.here');
    const ladder = await page.$$eval('#ladder tbody tr', (rows) => rows.map((r) => r.cells[0].textContent + '=' + r.cells[2].textContent));
    check('the ladder of prices', ladder.join(' ') === '1=52.64 50=549.40 100=975.20 250=2,374.24 500=4,705.98 1,000=8,254.28 5,000=41,101.40',
      ladder.join(' '));
    check('the row of the quantity is marked', (await page.textContent('#ladder tbody tr.here td')) === '250',
      await page.textContent('#ladder tbody tr.here td'));
    check('nothing for the signed in is on show',
      !(await page.isVisible('#save')) && !(await page.isVisible('#savedCard')) && !(await page.isVisible('#signOut')), '');

    // a row of the ladder is a quote
    await page.click('#ladder tbody tr:nth-child(6)');
    quote = await until(page, 'quote', '1000 in gold: 8254.28 (8.25 each)');
    check('a row of the ladder is quoted', quote === '1000 in gold: 8254.28 (8.25 each)', quote);
    // typing is too, a moment later
    await page.fill('#quantity', '0');
    let said = await until(page, 'quote', 'The quantity must be a whole number from 1 to 100000.');
    check('a quantity the server refuses, as it is typed', said === 'The quantity must be a whole number from 1 to 100000.'
      && (await page.getAttribute('#quote', 'class')) === 'error', said);
    await page.fill('#quantity', '250');
    await until(page, 'quote', '250 in gold: 2374.24 (9.50 each)');

    await page.click('#ask');
    quote = await text(page, 'quote');
    check('a quote', quote === '250 in gold: 2374.24 (9.50 each)', quote);

    await page.click('#askLoyal');
    said = await text(page, 'quote', quote);
    check('the loyalty price is refused before sign-in', said === 'Sign in first.', said);

    await page.fill('#password', 'wrong');
    await page.click('#signIn');
    said = await text(page, 'who', 'Not signed in.');
    check('a wrong password', said === 'That name and password do not match.', said);

    await page.fill('#password', 'lovelace-1843');
    await page.click('#signIn');
    said = await text(page, 'who', said);
    check('sign in', said === 'Signed in as ada.', said);
    check('the password is not left in its box', (await page.inputValue('#password')) === '', '');
    const sent = await page.textContent('#wire');
    check('"On the wire" shows the sign-in and never a password', /signIn\("ada", "\u2022+"\)/.test(sent) && !/lovelace|1843/.test(sent), sent.slice(0, 300));
    // signed in, the price the page shows is the visitor's own
    quote = await until(page, 'quote', '250 in gold: 2136.82 (8.55 each), for ada');
    check('signed in, the price is the loyalty price', quote === '250 in gold: 2136.82 (8.55 each), for ada', quote);
    check('beside the price for everyone', (await page.textContent('#was')) === '2,374.24' && (await page.isVisible('#tag')),
      await page.textContent('#was'));
    said = await until(page, 'accountTier', 'Gold customer, 10% off every quote');
    check('the account, as the server tells it', said === 'Gold customer, 10% off every quote', said);

    await page.fill('#quantity', '10');
    await page.selectOption('#finish', 'plain');
    await page.click('#askLoyal');
    quote = await until(page, 'quote', '10 in plain: 51.81 (5.18 each), for ada');
    check('the loyalty price', quote === '10 in plain: 51.81 (5.18 each), for ada', quote);

    // quotes saved on the server
    const savedRows = () => page.$$eval('#saved tbody tr', (rows) => rows.map((r) => r.cells[0].firstChild.textContent + '=' + r.cells[1].textContent));
    await page.waitForFunction(() => !document.getElementById('savedCard').hidden);
    for (const forget of await page.$$('#saved tbody tr button:nth-of-type(2)')) {
      // (left by a run before this one)
      await page.click('#saved tbody tr button:nth-of-type(2)');
      await page.waitForTimeout(300);
    }
    await page.click('#save');
    await page.waitForFunction(() => document.querySelectorAll('#saved tbody tr').length === 1);
    check('a quote is saved', (await savedRows()).join(' ') === '10 in plain=51.81', (await savedRows()).join(' '));
    await page.selectOption('#finish', 'gold');
    await until(page, 'quote', '10 in gold: 129.49 (12.95 each), for ada');
    await page.click('#save');
    await page.waitForFunction(() => document.querySelectorAll('#saved tbody tr').length === 2);
    check('and another, newest first', (await savedRows()).join(' ') === '10 in gold=129.49 10 in plain=51.81', (await savedRows()).join(' '));

    // the session cookie as the browser holds it
    const cookies = (await context.cookies(site)).filter((c) => c.name === 'LCSESSION');
    check('one session cookie', cookies.length === 1, JSON.stringify(cookies));
    const cookie = cookies[0] || {};
    check('the cookie is HttpOnly and SameSite=Lax', cookie.httpOnly === true && cookie.sameSite === 'Lax', JSON.stringify(cookie));
    const seen = await page.evaluate(() => document.cookie);
    check('a script of the page cannot read it', !/LCSESSION/.test(seen), seen);
    const kept = await page.evaluate(() => JSON.stringify([Object.keys(localStorage), Object.keys(sessionStorage)]));
    check('nothing is kept in the page\'s storage', kept === '[[],[]]', kept);

    // a reload: the session is still the visitor's, the page asks who
    await page.reload();
    said = await text(page, 'who');
    check('still signed in after a reload', said === 'Signed in as ada.', said);
    await page.waitForFunction(() => document.querySelectorAll('#saved tbody tr').length === 2);
    check('the saved quotes are the server\'s: there after a reload', (await savedRows()).join(' ') === '10 in gold=129.49 10 in plain=51.81',
      (await savedRows()).join(' '));
    await page.click('#saved tbody tr:nth-child(2) button:nth-of-type(1)');
    quote = await until(page, 'quote', '10 in plain: 51.81 (5.18 each), for ada');
    check('a saved quote is used again', quote === '10 in plain: 51.81 (5.18 each), for ada', quote);
    await page.click('#saved tbody tr:nth-child(1) button:nth-of-type(2)');
    await page.waitForFunction(() => document.querySelectorAll('#saved tbody tr').length === 1);
    await page.click('#saved tbody tr:nth-child(1) button:nth-of-type(2)');
    await page.waitForFunction(() => document.querySelectorAll('#saved tbody tr').length === 0);
    check('saved quotes are forgotten', (await page.isVisible('#savedNone')) && !(await page.isVisible('#saved')), '');
    await page.fill('#quantity', '250');
    await page.selectOption('#finish', 'gold');
    await until(page, 'quote', '250 in gold: 2136.82 (8.55 each), for ada');

    // "Try to get in": what the page shows of a refusal
    await page.click('#tryCall');
    said = await text(page, 'tried');
    check('a name that is not exposed', said === 'Refused: There is no such call.', said);
    await page.click('#tryError');
    said = await text(page, 'tried', said);
    check('a script error shows a reference and nothing of the script',
      /^The script failed, and all the server says is: The server could not complete the call\. Reference [0-9a-f]+\. The details went to its log\.$/.test(said), said);
    await page.click('#tryFile');
    said = await text(page, 'tried', said);
    check('the page and the script file are not handed out', /^remote\.lc gives 405; \S+ gives 40[34]\./.test(said), said);
    // "On the wire": every call, and never the password
    const wire = await page.textContent('#wire');
    check('the calls are shown as they are made', /\u2192 loyaltyQuote\(250, "gold"\)/.test(wire) && /\u2190 404 no_such_call/.test(wire), wire.slice(0, 300));

    // another site's page, open in the same browser with the same cookies
    const evil = await context.newPage();
    await evil.goto(other + '/index.html');
    const tried = await evil.evaluate(async (address) => {
      const out = {};
      const attempt = async (name, init) => {
        try {
          const r = await fetch(address, init);
          out[name] = r.type + ' ' + r.status + ' ' + (r.type === 'opaque' ? '' : await r.text());
        } catch (e) {
          out[name] = 'refused: ' + e.name;
        }
      };
      const body = JSON.stringify({ v: 1, call: 'loyaltyQuote', params: [10, 'plain'] });
      // as the client would: the header makes the browser ask the server first
      await attempt('call', { method: 'POST', credentials: 'include', body,
        headers: { 'Content-Type': 'application/json', 'X-Beyond-Remote': '1' } });
      // without the header, as a form could post
      await attempt('plain', { method: 'POST', credentials: 'include', mode: 'no-cors', body,
        headers: { 'Content-Type': 'text/plain' } });
      await attempt('signOut', { method: 'POST', credentials: 'include', mode: 'no-cors',
        body: JSON.stringify({ v: 1, call: 'signOut' }), headers: { 'Content-Type': 'text/plain' } });
      await attempt('hello', { method: 'POST', credentials: 'include', body: JSON.stringify({ v: 1, call: 'remote.hello' }),
        headers: { 'Content-Type': 'application/json', 'X-Beyond-Remote': '1' } });
      return out;
    }, site + '/remote.lc');
    check('another site\'s page cannot make a call', tried.call === 'refused: TypeError', JSON.stringify(tried));
    check('nor learn who is signed in', tried.hello === 'refused: TypeError', JSON.stringify(tried));
    check('a plain post from it reads nothing', /^opaque 0/.test(tried.plain) && /^opaque 0/.test(tried.signOut), JSON.stringify(tried));
    const leaked = JSON.stringify(tried);
    check('nothing of the answer reached it', !/51\.81|ada|csrf/.test(leaked), leaked);
    await evil.close();

    // and the plain posts did nothing: the visitor is still signed in
    await page.click('#askLoyal');
    quote = await until(page, 'quote', '250 in gold: 2136.82 (8.55 each), for ada');
    check('the visitor is still signed in after it', quote === '250 in gold: 2136.82 (8.55 each), for ada', quote);

    await page.click('#signOut');
    said = await text(page, 'who', 'Signed in as ada.');
    check('sign out', said === 'Not signed in.', said);
    quote = await until(page, 'quote', '250 in gold: 2374.24 (9.50 each)');
    check('signed out, the price is the one for everyone again', quote === '250 in gold: 2374.24 (9.50 each)'
      && !(await page.isVisible('#save')) && !(await page.isVisible('#savedCard')) && !(await page.isVisible('#was')), quote);
    await page.click('#askLoyal');
    said = await text(page, 'quote', quote);
    check('the loyalty price is refused after sign-out', said === 'Sign in first.', said);
    check('the page had no script error', errors.length === 0, errors.join(' | '));

    // A page of another site that the server lists (cross.lc names
    // localhost), in a browser that has no cookie of the server's at
    // all: token mode. And the client as an ES module, there.
    const apart = await browser.newContext();
    try {
      const friend = await apart.newPage();
      const friendErrors = [];
      friend.on('pageerror', (e) => friendErrors.push(String(e)));
      await friend.goto(other + '/friend.html');
      const got = await friend.evaluate(async ([listed, unlisted]) => {
        const out = { tokens: [] };
        const code = (promise) => promise.then(() => 'answered', (e) => e.code);
        try {
          const remote = BeyondRemote.connect(listed, { mode: 'token', onToken: (t) => out.tokens.push(t) });
          out.before = await code(remote.call('loyaltyQuote', 10, 'plain'));
          out.who = await remote.call('signIn', 'ada', 'lovelace-1843');
          out.token = remote.token();
          out.loyal = await remote.call('loyaltyQuote', 10, 'plain');
          out.hello = (await remote.hello()).user;
          out.again = (await BeyondRemote.connect(listed, { mode: 'token', token: out.token }).hello()).user;
          // several calls in one request, and a key of the browser's own random numbers
          out.keys = [BeyondRemote.newKey(), BeyondRemote.newKey()];
          out.several = (await remote.batch([['quoteFor', 1, 'gold'], ['loyaltyQuote', 10, 'plain'], ['noSuchCall'],
            { call: 'quoteFor', params: [2, 'gold'], once: out.keys[0] }]))
            .map((one) => (one.status === 'fulfilled' ? (one.value.customer || one.value.finish) : one.reason.code + ' ' + one.reason.status));
          // the page of a site the server does not list is refused, token or no token
          out.unlisted = await code(BeyondRemote.connect(unlisted, { mode: 'token', token: out.token }).call('quoteFor', 1, 'gold'));
          // and a connection that asks for cookies here has none to send
          out.cookieMode = await code(BeyondRemote.connect(listed, { credentials: 'include' }).call('loyaltyQuote', 10, 'plain'));
          out.cookie = document.cookie;
          const module = await import('./beyond-remote.mjs');
          out.module = Object.keys(module).sort().join(',');
          out.moduleCall = (await module.connect(listed, { mode: 'token', token: out.token }).call('loyaltyQuote', 10, 'plain')).customer;
          out.moduleError = await module.connect(listed, { mode: 'token' }).call('loyaltyQuote', 10, 'plain')
            .then(() => 'answered', (e) => String(e instanceof module.RemoteError) + ' ' + e.code);
          out.signOut = await remote.call('signOut');
          out.after = await code(remote.call('loyaltyQuote', 10, 'plain'));
          out.left = remote.token();
        } catch (e) {
          out.error = String(e && e.stack || e);
        }
        return out;
      }, [site + '/cross.lc', site + '/remote.lc']);
      check('token mode: a listed site\'s page signs in for a token', !got.error && got.before === 'sign_in' && got.who === 'ada'
        && /^[0-9a-f]{64}$/.test(got.token || '') && got.tokens[0] === got.token, JSON.stringify(got));
      check('token mode: and calls as its user, from this connection and from one given the token',
        got.loyal && got.loyal.customer === 'ada' && got.loyal.total === 51.81 && got.hello === 'ada' && got.again === 'ada', JSON.stringify(got));
      check('token mode: a site the server does not list is refused all the same', got.unlisted === 'network', JSON.stringify(got.unlisted));
      check('token mode: the token is no session: a call by cookie from the same page is nobody\'s', got.cookieMode === 'sign_in', got.cookieMode);
      const kept = await apart.cookies();
      check('token mode: the sign-in was by token alone',
        got.cookie === '' && kept.filter((c) => c.value && /ada/.test(JSON.stringify(c))).length === 0, JSON.stringify(kept));
      check('several calls in one request: each has its own answer',
        JSON.stringify(got.several) === JSON.stringify(['gold', 'ada', 'no_such_call 404', 'gold']), JSON.stringify(got.several));
      check('a key: made of the browser\'s random numbers', got.keys && /^[0-9a-f]{32}$/.test(got.keys[0]) && got.keys[0] !== got.keys[1],
        JSON.stringify(got.keys));
      check('the module in a browser: its exports', got.module === 'RemoteError,connect,default,fileBlob,fileBytes,fileParam,newKey,protocol', got.module);
      check('the module in a browser: a call, and an error of its own kind', got.moduleCall === 'ada' && got.moduleError === 'true sign_in',
        got.moduleCall + ' ' + got.moduleError);
      check('token mode: sign-out ends the token, and the next refusal forgets it',
        got.signOut === true && got.after === 'sign_in' && got.left === null && got.tokens[got.tokens.length - 1] === null, JSON.stringify(got));
      check('the other site\'s page had no script error', friendErrors.length === 0, friendErrors.join(' | '));
    } finally {
      await apart.close();
    }

    // Links to files (remoteFileLink; repeat.lc of the check keeps a
    // picture of two pixels by three and a page of HTML, and links
    // them): a picture shows where a call cannot go, and a page that a
    // user sent is saved by the browser, never shown as a page of the
    // site.
    const links = await browser.newContext({ acceptDownloads: true });
    try {
      const linked = await links.newPage();
      const linkErrors = [];
      linked.on('pageerror', (e) => linkErrors.push(String(e)));
      await linked.goto(site + '/');
      const made = await linked.evaluate(async (wantSound) => {
        const out = {};
        try {
          const remote = BeyondRemote.connect('repeat.lc');
          const image = new Image();
          image.id = 'linked';
          image.src = remote.linkUrl(await remote.call('pictureLink', 60));
          document.body.appendChild(image);
          await image.decode();
          out.size = image.naturalWidth + 'x' + image.naturalHeight;
          out.picture = new URL(image.src, location.href).href;
          out.saved = new URL(remote.linkUrl(await remote.call('pictureLink', 60, true)), location.href).href;
          out.page = new URL(remote.linkUrl(await remote.call('pageLink')), location.href).href;
          const response = await fetch(out.page);
          out.fetched = response.status + ' ' + response.headers.get('content-type');
          // the same in a frame of this page: nothing of it becomes a
          // document here
          const frame = document.createElement('iframe');
          frame.id = 'framed';
          frame.src = out.page;
          document.body.appendChild(frame);
          await new Promise((resolve) => setTimeout(resolve, 1500));
          try { out.framed = frame.contentDocument ? frame.contentDocument.title : 'no document'; } catch (e) { out.framed = 'closed to the page'; }
          out.cookie = document.cookie;
          // sound, which the browser asks for in parts as it likes
          if (wantSound) {
            const sound = new Audio();
            sound.preload = 'auto';
            sound.src = remote.linkUrl(await remote.call('soundLink'));
            out.sound = await new Promise((resolve) => {
              sound.oncanplaythrough = () => resolve('plays ' + sound.duration.toFixed(2));
              sound.onerror = () => resolve('error ' + (sound.error && sound.error.code));
              setTimeout(() => resolve('nothing in time'), 15000);
            });
          }
        } catch (e) {
          out.error = String(e && e.stack || e);
        }
        return out;
      }, kind === 'chromium');
      check('a link: a picture shows in an <img>, with no call and no script of the page fetching it',
        !made.error && made.size === '2x3', JSON.stringify(made));
      if (kind === 'chromium') check('a link: sound plays in an <audio>', made.sound === 'plays 0.05', made.sound);
      else console.log('NOTE ' + kind + ': a link: sound in an <audio> is tried in chromium alone; not checked here (not a pass)');
      check('a link: a page a user sent, put in a frame, is no page there',
        made.framed !== 'the script ran' && made.framed !== 'a page', JSON.stringify(made.framed));
      check('a link: and read by the page\'s own fetch it is bytes to be saved', made.fetched === '200 application/octet-stream', made.fetched);
      // followed as an address of its own: the picture is a picture...
      await linked.goto(made.picture);
      const shown = await linked.evaluate(() => document.contentType + ' ' + (document.images.length ? document.images[0].naturalWidth : 'none'));
      check('a link: followed by itself, a picture is shown as a picture', shown === 'image/png 2', shown);
      // ...and the page and the picture to be saved are downloads
      for (const [name, address, wanted] of [['a page a user sent', made.page, 'a page.html'], ['a picture made to be saved', made.saved, 'file.png']]) {
        await linked.goto(site + '/');
        const waiting = linked.waitForEvent('download', { timeout: 30000 }).catch((e) => e);
        await linked.goto(address).catch(() => null);   // (a download is no navigation: goto says so by failing)
        const download = await waiting;
        const title = await linked.title();
        const saved = download && typeof download.suggestedFilename === 'function';
        // (WebKit as Playwright drives it does not always tell of a
        // download begun by an address alone; where it tells of none,
        // that is said, and the row after this one still holds)
        if (kind === 'webkit' && !saved) {
          console.log('NOTE webkit: a link: ' + name + ' saved under its name: webkit told of no download; not checked here (not a pass)');
        } else {
          check('a link: followed by itself, ' + name + ' is saved by the browser under its name',
            saved && download.suggestedFilename() === wanted,
            download && download.suggestedFilename ? download.suggestedFilename() : String(download));
        }
        check('a link: and ' + name + ' never became the page', title !== 'the script ran' && title !== 'a page', title);
      }
      check('a link: the page that used them had no script error', linkErrors.length === 0, linkErrors.join(' | '));
    } finally {
      await links.close();
    }

    // Uploads (u.lc of the check: its handlers say what arrived): a file
    // sent as it is, told as it goes, stopped, and sent by a signed-in
    // user, with the session's cookie and token, by XMLHttpRequest.
    const ups = await browser.newContext();
    // hop.lc: the question whether uploads are taken goes on to u.lc, and
    // anything else is answered with a redirect to u.lc
    const hops = [];
    await ups.route('**/hop.lc', async (route) => {
      const body = route.request().postDataBuffer() || Buffer.alloc(0);
      if (body.includes('"remote.hello"')) {
        hops.push('asked');
        await route.continue({ url: site + '/u.lc' });
      } else {
        hops.push('redirected');
        await route.fulfill({ status: 307, headers: { Location: site + '/u.lc' }, body: '' });
      }
    });
    try {
      const uploading = await ups.newPage();
      const upErrors = [];
      uploading.on('pageerror', (e) => upErrors.push(String(e)));
      await uploading.goto(site + '/');
      const went = await uploading.evaluate(async () => {
        const out = {};
        const hex = async (bytes) => Array.from(new Uint8Array(await crypto.subtle.digest('SHA-1', bytes)))
          .map((b) => b.toString(16).padStart(2, '0')).join('');
        try {
          const remote = BeyondRemote.connect('u.lc');
          const bytes = new Uint8Array(2500000);
          for (let i = 0; i < bytes.length; i += 65536) crypto.getRandomValues(bytes.subarray(i, i + 65536));
          // stopped while the connection still asks whether the server
          // takes uploads: the signal came before XMLHttpRequest listened
          // for it, and nothing is sent after the question
          const was = await remote.call('runs');
          const early = new AbortController();
          const asked = remote.upload('takeFile', ['stopped while asked', new Blob([bytes.subarray(0, 1000)])], { signal: early.signal });
          early.abort();
          try {
            await asked;
            out.early = 'not stopped';
          } catch (e) {
            out.early = e.name + ' ' + e.code;
          }
          out.earlyRan = (await remote.call('runs')) - was;
          const told = [];
          const said = await remote.upload('takeFile', ['in a browser', new Blob([bytes]), 'a note'],
            { onProgress: (sent, total) => told.push([sent, total]) });
          out.whole = said.size === bytes.length && said.sha1 === (await hex(bytes)) && said.label === 'in a browser' && said.note === 'a note';
          out.told = told.length;
          out.rising = told.every((t, n) => t[1] === bytes.length && t[0] > 0 && t[0] <= t[1] && (n === 0 || t[0] > told[n - 1][0]));
          out.last = JSON.stringify(told[told.length - 1]);
          const stop = new AbortController();
          try {
            await remote.upload('takeFile', ['stopped', new Blob([bytes])], { signal: stop.signal, onProgress: () => stop.abort() });
            out.stopped = 'not stopped';
          } catch (e) {
            out.stopped = e.name + ' ' + e.code;
          }
          // in token mode the file goes by fetch, which never sends a
          // token on to where a redirect leads: told once, at the end
          const tokens = BeyondRemote.connect('u.lc', { mode: 'token' });
          const once = [];
          const byFetch = await tokens.upload('takeFile', ['by fetch', new Blob([bytes])], { onProgress: (sent, total) => once.push([sent, total]) });
          out.token = (byFetch.sha1 === (await hex(bytes))) + ' ' + JSON.stringify(once);
          // and so it is not led on by a redirect: hop.lc is u.lc for the
          // connection's question whether uploads are taken, and then
          // answers its upload with a redirect to u.lc (ups.route below)
          const hop = BeyondRemote.connect('hop.lc', { mode: 'token' });
          try {
            await hop.upload('takeFile', ['led on', new Blob([bytes.subarray(0, 1000)])]);
            out.hop = 'it went where the redirect led';
          } catch (e) {
            out.hop = e.name + ' ' + e.code;
          }
          await remote.call('signUp', 'lin', 'the-browser-user-1');
          await remote.call('signIn', 'lin', 'the-browser-user-1');
          const mine = await remote.upload('myUpload', [bytes.subarray(0, 50000)]);
          out.mine = mine.user + ' ' + (mine.sha1 === (await hex(bytes.subarray(0, 50000))));
        } catch (e) {
          out.error = String(e && e.code) + ' ' + String(e && e.message);
        }
        return out;
      });
      check('an upload: a file of 2500000 bytes arrives whole', went.whole === true, JSON.stringify(went));
      check('an upload: onProgress is told as it goes, rising, and last the whole',
        went.rising === true && went.told >= 1 && went.last === '[2500000,2500000]', JSON.stringify(went));
      check('an upload: a signal stops it', went.stopped === 'RemoteError aborted', went.stopped);
      check('an upload: stopped while the connection asks whether uploads are taken, it is not sent',
        went.early === 'RemoteError aborted' && went.earlyRan === 0, JSON.stringify([went.early, went.earlyRan]));
      check('an upload: in token mode it goes by fetch, told once when it has gone', went.token === 'true [[2500000,2500000]]', went.token);
      check('an upload: in token mode it is not led on by a redirect, and says so',
        went.hop === 'RemoteError redirect' && JSON.stringify(hops) === '["asked","redirected"]', went.hop + ' ' + JSON.stringify(hops));
      check('an upload: a signed-in user\'s, sent with the session', went.mine === 'lin true', went.mine);

      // Slowed by the browser's own throttling to 800000 bytes a second,
      // a file of 2500000 takes three seconds: onProgress is told as it
      // goes, and a connection's timeout of a second and a half is how
      // long nothing may move, not how long the whole may take
      // (the throttling is Chromium's own, through its debugging
      // protocol; Firefox and WebKit have no such thing to ask)
      if (kind !== 'chromium') {
        console.log('NOTE ' + kind + ': an upload slowed down is tried in chromium alone, whose throttling it uses; not checked here (not a pass)');
        check('an upload: the page had no script error', upErrors.length === 0, upErrors.join(' | '));
        return;
      }
      const slow = await ups.newPage();
      slow.on('pageerror', (e) => upErrors.push(String(e)));
      await slow.goto(site + '/');
      const cdp = await ups.newCDPSession(slow);
      await cdp.send('Network.enable');
      await cdp.send('Network.emulateNetworkConditions',
        { offline: false, latency: 0, downloadThroughput: -1, uploadThroughput: 800000 });
      const slowed = await slow.evaluate(async () => {
        const remote = BeyondRemote.connect('u.lc', { timeout: 1500 });
        const bytes = new Uint8Array(2500000).fill(7);
        const told = [];
        const began = Date.now();
        try {
          const said = await remote.upload('takeFile', ['slowly', new Blob([bytes])],
            { onProgress: (sent, total) => told.push([sent, total]) });
          return { size: said.size, told: told, took: Date.now() - began };
        } catch (e) {
          return { error: e.code, told: told, took: Date.now() - began };
        }
      });
      const slowSaid = JSON.stringify({ size: slowed.size, error: slowed.error, took: slowed.took, told: slowed.told.length,
        last: slowed.told[slowed.told.length - 1] });
      check('an upload slowed down: it arrives whole, though it took longer than the timeout',
        slowed.size === 2500000 && slowed.took > 1500, slowSaid);
      check('an upload slowed down: onProgress is told as it goes, rising, and last the whole',
        slowed.told.length >= 3 && slowed.told.every((t, n) => t[1] === 2500000 && t[0] > 0 && (n === 0 || t[0] > slowed.told[n - 1][0]))
          && JSON.stringify(slowed.told[slowed.told.length - 1]) === '[2500000,2500000]', slowSaid);
      check('an upload: the page had no script error', upErrors.length === 0, upErrors.join(' | '));
    } finally {
      await ups.close();
    }
  } finally {
    await browser.close();
  }
}

main().catch((e) => check('run', false, e && e.stack ? e.stack : e)).then(() => console.log('DONE'));
