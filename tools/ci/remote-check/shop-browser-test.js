// Beyond Remote: the fifth sample's page (tools/remote/sample/shop) in a
// real browser, used as a customer would use it: pick, go to the
// payment provider's page, pay or not, come back
// (tools/ci/remote_check.py runs it with node when Playwright and its
// browser are there; argv[2] is the port of a try-out server on
// 127.0.0.1 that serves a deployment of the sample, set up against the
// kit's stand-in for a provider, which is not Stripe; argv[3] is the
// browser: chromium, firefox or webkit).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const port = process.argv[2];
const kind = process.argv[3] || 'chromium';
const site = 'http://127.0.0.1:' + port + '/';

function check(name, ok, why) {
  console.log(ok ? 'PASS shop page ' + name : 'FAIL shop page ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

async function main() {
  const playwright = require('playwright');
  const browser = await playwright[kind].launch();
  const errors = [];
  const asked = [];
  try {
    const context = await browser.newContext();
    const page = await context.newPage();
    page.on('pageerror', (e) => errors.push(String(e)));
    page.on('request', (r) => asked.push(r.url()));

    async function text(id, wanted) {
      // the text of an element once it is what is waited for (or what it was)
      try {
        await page.waitForFunction(([i, w]) => new RegExp(w).test(document.getElementById(i).textContent), [id, wanted], { timeout: 30000 });
      } catch (e) { /* the check that follows says what was there */ }
      return page.textContent('#' + id);
    }
    async function pick(counts) {
      for (const item of Object.keys(counts)) {
        await page.fill('input[data-item="' + item + '"]', String(counts[item]));
      }
    }
    async function toProvider() {
      await Promise.all([page.waitForURL(/\/pay\/cs_test_[0-9a-f]+$/, { timeout: 30000 }), page.click('#pay')]);
      return page.url();
    }
    async function press(what) {
      await Promise.all([page.waitForURL((u) => String(u).indexOf(site) === 0, { timeout: 30000 }),
        page.click('button[value="' + what + '"]')]);
      return page.url();
    }

    // ---- the shop
    await page.goto(site);
    await page.waitForSelector('#items tr', { timeout: 30000 });
    let rows = await page.$$eval('#items tr', (r) => r.map((x) => x.cells[0].textContent + ' ' + x.cells[1].textContent));
    check('what is for sale is what the server says, with its prices',
      rows.join(' | ') === 'Mug 9.00 EUR | Notebook 6.50 EUR | Poster 15.00 EUR', rows.join(' | '));
    check('nothing picked, nothing to pay', (await page.textContent('#total')) === '0.00 EUR' && await page.isDisabled('#pay'),
      await page.textContent('#total'));
    await pick({ mug: 2, poster: 1 });
    check('the sum is shown as things are picked', (await page.textContent('#total')) === '33.00 EUR' && !(await page.isDisabled('#pay')),
      await page.textContent('#total'));

    // ---- paid
    let pay = await toProvider();
    let shown = await page.textContent('body');
    check('"Go and pay" leads to the provider\'s page, which shows the order and its sum',
      /2 × Mug/.test(shown) && /33\.00 EUR/.test(shown) && pay.indexOf(site) !== 0, pay + ' ' + shown.slice(0, 200));
    let back = await press('pay');
    const order = (/[?&]order=([0-9a-f]{32})$/.exec(back) || [])[1];
    check('paying there leads back to the shop, to the order', order !== undefined, back);
    let status = await text('status', '^Paid$');
    check('the order is shown as paid, as the server says', status === 'Paid' && (await page.textContent('#orderSaid')) === 'Thank you. The payment arrived.',
      status + ' / ' + await page.textContent('#orderSaid'));
    rows = await page.$$eval('#lines tr', (r) => r.map((x) => x.cells[0].textContent + ' ' + x.cells[1].textContent));
    check('its badge and its sum are shown', await page.isVisible('#status') && await page.isVisible('#sum'), '');
    check('with its lines and its sum', rows.join(' | ') === '2 × Mug 18.00 EUR | 1 × Poster 15.00 EUR'
      && (await page.textContent('#orderTotal')) === '33.00 EUR', rows.join(' | ') + ' ' + await page.textContent('#orderTotal'));
    await page.reload();
    status = await text('status', '^Paid$');
    check('the page\'s address finds the order again', status === 'Paid' && !(await page.isVisible('#shop')), status);
    await page.click('#again');
    await page.waitForSelector('#items tr', { timeout: 30000 });
    check('"Back to the shop" shows the shop, with the order out of the address',
      await page.isVisible('#shop') && !(await page.isVisible('#order')) && page.url() === site, page.url());

    // ---- gone back without paying
    await pick({ notebook: 3 });
    pay = await toProvider();
    back = await press('back');
    status = await text('orderSaid', 'not paid');
    check('a customer who comes back without paying is told that nothing was charged',
      /&back=1$/.test(back) && status === 'This order was not paid. Nothing was charged.'
      && (await page.textContent('#status')) === 'Not paid', back + ' ' + status + ' ' + (await page.textContent('#status')));

    // ---- a payment that arrives later
    await page.click('#again');
    await page.waitForSelector('#items tr', { timeout: 30000 });
    await pick({ poster: 2 });
    pay = await toProvider();
    back = await press('later');
    status = await text('status', 'on its way');
    check('a payment that arrives later is shown as on its way', status === 'The payment is on its way'
      && /can take days/.test(await page.textContent('#orderSaid')), status + ' / ' + await page.textContent('#orderSaid'));
    // (the bank's side, which no customer presses: the stand-in's other page)
    const answer = await context.request.post(pay.replace('/pay/', '/bank/'), { form: { what: 'arrived' } });
    status = await text('status', '^Paid$');
    check('and as paid when the provider says the money arrived, with the page left open', answer.ok() && status === 'Paid', status);

    // ---- what is no order
    await page.goto(site + '?order=' + '0'.repeat(32));
    status = await text('orderSaid', '.');
    check('an order nobody has is said to be none', status === 'There is no such order.' && !(await page.isVisible('#shop')), status);
    check('with no empty badge and no empty sum beside the words', !(await page.isVisible('#status')) && !(await page.isVisible('#sum'))
      && await page.isVisible('#again'), '');
    await page.goto(site + '?order=%3Cb%3Enot-an-id');
    await page.waitForSelector('#items tr', { timeout: 30000 });
    check('an address with what is no order\'s id shows the shop', await page.isVisible('#shop') && !(await page.isVisible('#order')), '');

    // ---- an answer lost on its way: the server made the order and its
    // checkout, and the page never heard. "Go and pay" pressed again is
    // that order (the same key, so the server's answer of the first
    // time), not a second one
    await pick({ mug: 1 });
    let lost = null;
    await page.route('**/remote.lc', async (route) => {
      if (lost === null && /"call":"startOrder"/.test(route.request().postData() || '')) {
        const response = await route.fetch();
        lost = await response.text();
        await route.abort('failed');
      } else {
        await route.continue();
      }
    });
    await page.click('#pay');
    const lostSaid = await text('said', '^(?!One moment\\.\\.\\.$).');
    await page.unroute('**/remote.lc');
    let first;
    try { first = JSON.parse(lost).result.pay; } catch (e) { first = undefined; }
    check('an answer lost on its way is said, and "Go and pay" can be pressed again',
      typeof first === 'string' && lostSaid !== '' && !(await page.isDisabled('#pay')), lostSaid + ' / ' + lost);
    pay = await toProvider();
    check('pressed again, it is the order the lost answer was of, not a second one', pay === first, pay + ' / ' + first);
    back = await press('back');
    status = await text('orderSaid', 'not paid');
    check('and that order is the one shown when the customer comes back', /&back=1$/.test(back)
      && (await page.$$eval('#lines tr', (r) => r.map((x) => x.cells[0].textContent).join(' | '))) === '1 × Mug', back + ' ' + status);

    const strangers = asked.filter((u) => u.indexOf(site) !== 0 && u.indexOf(new URL(pay).origin + '/') !== 0);
    check('the page asked nothing of any site but its own and the provider\'s', strangers.length === 0, strangers.join(' '));
    check('the page had no script error', errors.length === 0, errors.join(' | '));
  } finally {
    await browser.close();
  }
}

main().catch((e) => check('run', false, e && e.stack ? e.stack : e)).then(() => console.log('DONE'));
