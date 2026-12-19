// Beyond Remote: the samples' pages in a real browser, as a visitor on a
// phone and at a desk meets them: nothing wider than the screen, every
// field named, a sign-in that says what happened, a title said once
// (tools/ci/remote_check.py runs it with node when Playwright and its
// browser are there; argv[2] is the browser: chromium, firefox or
// webkit; the rest are name=port, the port of a try-out server on
// 127.0.0.1 that serves a deployment of the sample of that name).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const kind = process.argv[2] || 'chromium';
const ports = {};
for (const pair of process.argv.slice(3)) {
  const at = pair.indexOf('=');
  ports[pair.slice(0, at)] = pair.slice(at + 1);
}
const PAGES = {
  contact: ['index.html', 'owner.html'], keyproxy: ['index.html'], quiz: ['index.html', 'play.html'],
  scores: ['index.html'], screens: ['index.html', 'play.html'], starter: ['index.html'], stock: ['index.html'],
  notes: ['index.html'], members: ['index.html'], shop: ['index.html']
};

function check(name, ok, why) {
  console.log(ok ? 'PASS sample pages ' + name : 'FAIL sample pages ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

// how much wider than the screen the page is, and the fields nobody named
const LOOK = () => {
  const wider = document.documentElement.scrollWidth - document.documentElement.clientWidth;
  const unnamed = [];
  for (const field of document.querySelectorAll('input, select, textarea')) {
    if (field.type === 'hidden' || field.type === 'file' || !field.getClientRects().length) continue;
    const named = (field.labels && field.labels.length) || field.getAttribute('aria-label')
      || field.getAttribute('aria-labelledby');
    if (!named) unnamed.push(field.id || field.name || field.tagName);
  }
  return { wider, unnamed };
};

async function main() {
  const playwright = require('playwright');
  const browser = await playwright[kind].launch();
  try {
    const sizes = [['a phone', 390, 844], ['a desk', 1280, 800]];
    for (const [where, width, height] of sizes) {
      const context = await browser.newContext({ viewport: { width, height } });
      const page = await context.newPage();
      const errors = [];
      page.on('pageerror', (e) => errors.push(String(e)));
      const site = (name, file) => 'http://127.0.0.1:' + ports[name] + '/' + (file || '');
      const text = async (id, wanted) => {
        try {
          await page.waitForFunction(([i, w]) => new RegExp(w).test(document.getElementById(i).textContent), [id, wanted], { timeout: 30000 });
        } catch (e) { /* the check that follows says what was there */ }
        return page.textContent('#' + id);
      };
      const user = 'pg' + kind.slice(0, 3) + width;
      const password = 'only-for-this-check-' + width;

      // ---- every page of every sample given: it fits, and its fields are named
      for (const name of Object.keys(PAGES)) {
        if (!ports[name]) continue;
        for (const file of PAGES[name]) {
          await page.goto(site(name, file));
          await page.waitForLoadState('networkidle');
          const look = await page.evaluate(LOOK);
          check(name + '/' + file + ' on ' + where + ': nothing is wider than the screen, and every field has a name',
            look.wider <= 0 && look.unnamed.length === 0, 'wider by ' + look.wider + ', unnamed: ' + look.unnamed.join(' '));
        }
      }

      // ---- the two samples with a small account form of their own
      for (const name of ['scores', 'keyproxy']) {
        if (!ports[name]) continue;
        await page.goto(site(name));
        await page.waitForLoadState('networkidle');
        await page.fill('#name', 'nobody-' + width);
        await page.fill('#password', 'not-the-password');
        await page.press('#password', 'Enter');
        let said = await text('status', 'match|wrong|not');
        check(name + ' on ' + where + ': Return in the password signs in, and a wrong one is said in words',
          /\S/.test(said) && said !== 'One moment...' && await page.isVisible('#account'), said);
        await page.fill('#name', user);
        await page.fill('#password', password);
        await page.click('#signUp');
        const inside = name === 'scores' ? '#playing' : '#asking';
        await page.waitForSelector(inside, { state: 'visible', timeout: 30000 }).catch(() => {});
        said = await page.textContent('#who');
        check(name + ' on ' + where + ': a new account is signed in, and the page says who', await page.isVisible(inside)
          && !(await page.isVisible('#account')) && said.indexOf(user) >= 0 && !(await page.isVisible('#status')), said);
        let look = await page.evaluate(LOOK);
        check(name + ' on ' + where + ': signed in, it still fits and its fields are named', look.wider <= 0 && look.unnamed.length === 0,
          'wider by ' + look.wider + ', unnamed: ' + look.unnamed.join(' '));
        if (name === 'scores') {
          check('scores on ' + where + ': the hint to sign in is gone and a game can be started',
            !(await page.isVisible('#startHint')) && !(await page.isDisabled('#start')), '');
        }
        await page.click('#signOut');
        await page.waitForSelector('#account', { state: 'visible', timeout: 30000 }).catch(() => {});
        check(name + ' on ' + where + ': signed out, the account form is back', await page.isVisible('#account') && !(await page.isVisible(inside)), '');
      }
      if (ports.scores) {
        await page.goto(site('scores'));
        await page.waitForLoadState('networkidle');
        check('scores on ' + where + ': before a sign-in the page says to sign in to play', await page.isVisible('#startHint')
          && await page.isDisabled('#start'), '');
      }

      // ---- the starter
      if (ports.starter) {
        await page.goto(site('starter'));
        await page.fill('#name', 'Ada');
        await page.click('#hello');
        let said = await text('said', 'Ada');
        check('starter on ' + where + ': the call anyone may make is answered', /Ada/.test(said), said);
        // money is said with two decimals: 3 at 4.50 each was "13.5"
        await page.fill('#quantity', '3');
        await page.click('#price');
        said = await text('said', 'costs');
        check('starter on ' + where + ': a price is said as money is', said === 'That costs 13.50.', said);
        // Return in a one-line field presses the button beside it
        await page.fill('#quantity', '2');
        await page.press('#quantity', 'Enter');
        said = await text('said', '9\\.00');
        check('starter on ' + where + ': Return in a field presses the button beside it', said === 'That costs 9.00.', said);
        // nothing typed is said in words, not as the parameter that was missing
        await page.press('#password', 'Enter');
        said = await text('who', 'Type|Parameter|missing');
        check('starter on ' + where + ': a sign-in with nothing typed is told what to type', said === 'Type your name and your password.', said);
        await page.fill('#user', 'nobody-' + width);
        await page.fill('#password', 'not-the-password');
        // Return in the password box signs in, as on the other pages
        await page.press('#password', 'Enter');
        said = await text('who', 'match|wrong|not ');
        check('starter on ' + where + ': a wrong password is said in words', await page.getAttribute('#who', 'class') === 'error', said);
        await page.fill('#user', user);
        await page.fill('#password', password);
        await page.click('#signUp');
        await page.waitForSelector('#count', { state: 'visible', timeout: 30000 }).catch(() => {});
        await page.click('#count');
        said = await text('who', 'counted');
        check('starter on ' + where + ': an account counts up on the server', /counted to 1/.test(said) && !(await page.isVisible('#door')), said);
      }

      // ---- the stock list with a long name, which once made a phone's page wider than the phone
      if (ports.stock) {
        await page.goto(site('stock'));
        await page.waitForLoadState('networkidle');
        await page.fill('#name', 'A name long enough to need two lines on a phone ' + width);
        // an empty "Each" is not 0.00: it is asked for, and nothing is added
        const each = await page.inputValue('#each');
        const before = await page.$$eval('#items tbody tr', (rows) => rows.length);
        await page.fill('#each', '');
        await page.click('#add');
        const asked = await text('said', 'Say|added|Added|missing');
        check('stock on ' + where + ': an item with no price is asked for one, and is not added',
          asked === 'Say how many there are, and what each costs.' && (await page.$$eval('#items tbody tr', (rows) => rows.length)) === before, asked);
        await page.fill('#each', each);
        await page.click('#add');
        await page.waitForSelector('#items tbody tr', { timeout: 30000 }).catch(() => {});
        const look = await page.evaluate(LOOK);
        const letters = await page.evaluate(() => {
          const cell = document.querySelector('#items td.name');
          return cell ? cell.getBoundingClientRect().width : 0;
        });
        check('stock on ' + where + ': a row with a long name fits, and its name has room to be read',
          look.wider <= 0 && letters >= 180, 'wider by ' + look.wider + ', the name is ' + Math.round(letters) + ' wide');
        const buttons = await page.$$eval('#items td.do button', (all) => all.map((b) => b.getAttribute('aria-label')));
        check('stock on ' + where + ': and the buttons of a row say which item they are for',
          buttons.length >= 3 && buttons.length % 3 === 0 && buttons.every((b) => /^(Take 1|Add 1|Remove): \S/.test(b))
          && buttons.some((b) => /: A name long enough/.test(b)), buttons.join(' | '));
      }

      // ---- the web screen player's pages: a title said once
      for (const [name, file, title] of [['contact', 'index.html', 'Write to us'], ['quiz', 'play.html', 'Class quiz']]) {
        if (!ports[name]) continue;
        await page.goto(site(name, file));
        await page.waitForSelector('.bs-title', { state: 'visible', timeout: 30000 }).catch(() => {});
        const seen = await page.$$eval('.bs-title, .bs-heading', (all) => all.filter((h) => h.getClientRects().length).map((h) => h.textContent));
        check(name + '/' + file + ' on ' + where + ': its title is on the page once', seen.filter((t) => t === title).length === 1, seen.join(' | '));
      }
      if (ports.screens) {
        await page.goto(site('screens', 'play.html'));
        await page.waitForSelector('.bs-title', { state: 'visible', timeout: 30000 }).catch(() => {});
        const seen = await page.$$eval('.bs-title, .bs-heading', (all) => all.filter((h) => h.getClientRects().length).map((h) => h.textContent));
        check('screens/play.html on ' + where + ': a title and a heading of other words are both shown',
          seen.join(' | ') === 'Print shop | Welcome to the print shop', seen.join(' | '));
        const current = await page.$$eval('.starts a[aria-current]', (all) => all.map((a) => a.textContent));
        check('screens/play.html on ' + where + ': the link of what is shown is marked', current.join() === 'The shop tour', current.join());
        await page.goto(site('screens', 'play.html#screenShowcase'));
        await page.waitForSelector('.bs-table', { timeout: 30000 }).catch(() => {});
        const cut = await page.evaluate(() => {
          const box = document.querySelector('.bs-table-box');
          return box ? box.scrollWidth - box.clientWidth : -1;
        });
        check('screens/play.html on ' + where + ': the table of the newer controls shows all its columns', cut === 0, 'cut off by ' + cut);
      }

      check('on ' + where + ': no page had a script error', errors.length === 0, errors.join(' | '));
      await context.close();
    }
  } finally {
    await browser.close();
  }
}

main().catch((e) => {
  console.log('FAIL sample pages the test ran: ' + String(e && e.stack || e).replace(/\s+/g, ' ').slice(0, 400));
}).then(() => console.log('DONE'));
