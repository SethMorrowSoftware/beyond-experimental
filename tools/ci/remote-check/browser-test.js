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

    await page.click('#ask');
    let quote = await text(page, 'quote');
    check('a quote', quote === '250 in gold: 2374.24 (9.50 each)', quote);

    await page.click('#askLoyal');
    let said = await text(page, 'quote', quote);
    check('the loyalty price is refused before sign-in', said === 'Sign in first.', said);

    await page.fill('#password', 'wrong');
    await page.click('#signIn');
    said = await text(page, 'who', 'Not signed in.');
    check('a wrong password', said === 'That name and password do not match.', said);

    await page.fill('#password', 'lovelace-1843');
    await page.click('#signIn');
    said = await text(page, 'who', said);
    check('sign in', said === 'Signed in as ada.', said);

    await page.fill('#quantity', '10');
    await page.selectOption('#finish', 'plain');
    await page.click('#askLoyal');
    quote = await text(page, 'quote', 'Sign in first.');
    check('the loyalty price', quote === '10 in plain: 51.81 (5.18 each), for ada', quote);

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
    quote = await text(page, 'quote');
    // (the reload put the form back: 250 in gold, at the loyalty price)
    check('the visitor is still signed in after it', quote === '250 in gold: 2136.82 (8.55 each), for ada', quote);

    await page.click('#signOut');
    said = await text(page, 'who', 'Signed in as ada.');
    check('sign out', said === 'Not signed in.', said);
    await page.click('#askLoyal');
    said = await text(page, 'quote', quote);
    check('the loyalty price is refused after sign-out', said === 'Sign in first.', said);
    check('the page had no script error', errors.length === 0, errors.join(' | '));
  } finally {
    await browser.close();
  }
}

main().catch((e) => check('run', false, e && e.stack ? e.stack : e)).then(() => console.log('DONE'));
