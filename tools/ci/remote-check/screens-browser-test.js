// Beyond Remote: the web screen player (tools/remote/client/
// beyond-screens.js) in a real browser: the screens sample's own page,
// play.html, used as a user would, and a page of the check's own that
// plays the stack player's hostile server (tools/ci/remote_check.py runs
// it with node when Playwright and its browser are there; argv[2] is the
// port of a try-out server on 127.0.0.1 that serves a deployment of the
// sample with hostile.lc and hostile-play.html beside it, argv[3] the
// browser: chromium, firefox or webkit).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const port = process.argv[2];
const kind = process.argv[3] || 'chromium';
const site = 'http://127.0.0.1:' + port + '/';

function check(name, ok, why) {
  console.log(ok ? 'PASS web player in a browser: ' + name
    : 'FAIL web player in a browser: ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

async function main() {
  const playwright = require('playwright');
  const browser = await playwright[kind].launch();
  const errors = [];
  const outside = [];
  const dialogs = [];
  const context = await browser.newContext();
  const page = await context.newPage();
  page.on('pageerror', (e) => errors.push(String(e)));
  page.on('dialog', (d) => { dialogs.push(d.message()); d.dismiss().catch(() => {}); });
  page.on('request', (r) => { if (r.url().indexOf(site) !== 0 && !r.url().startsWith('data:')) outside.push(r.url()); });

  async function status(not) {
    try {
      await page.waitForFunction((n) => {
        const t = document.querySelector('.bs-status').textContent;
        return !/^Waiting/.test(t) && t !== n;
      }, not === undefined ? null : not, { timeout: 30000 });
    } catch (e) { /* the check that follows says what was there */ }
    return page.textContent('.bs-status');
  }

  async function titled(words) {
    try {
      await page.waitForFunction((w) => document.querySelector('.bs-title').textContent === w, words, { timeout: 30000 });
      return true;
    } catch (e) { return false; }
  }

  function control(name) {
    return '[data-name="' + name + '"]';
  }

  // ---- the order form
  await page.goto(site + 'play.html#screenStart');
  check('the order form is drawn from the server\'s screen', await titled('Order')
    && await page.inputValue(control('quantity') + ' input') === '250'
    && await page.textContent(control('top')) === 'What would you like?', await page.textContent('.bs-player'));
  check('a list is a list box with nothing but its choices', await page.$eval(control('finish') + ' select',
    (s) => s.size >= 2 && Array.from(s.options).map((o) => o.textContent).join('|')) === 'plain|satin|gold', '');
  await page.selectOption(control('finish') + ' select', { label: 'gold' });
  await page.click('button' + control('quote'));
  try {
    await page.waitForFunction(() => /Total/.test(document.querySelector('[data-name="total"]').textContent), null, { timeout: 30000 });
  } catch (e) { /* said below */ }
  check('Quote sends the form and shows the price the server worked out',
    await page.textContent(control('total')) === 'Total: 616.78', await page.textContent(control('total')));
  // Return in the field presses Quote, the first button that calls
  await page.fill(control('quantity') + ' input', '100');
  await page.press(control('quantity') + ' input', 'Enter');
  try {
    await page.waitForFunction(() => document.querySelector('[data-name="total"]').textContent !== 'Total: 616.78', null, { timeout: 30000 });
  } catch (e) { /* said below */ }
  check('Return in a field presses the first button that calls', /^Total: /.test(await page.textContent(control('total')))
    && await page.textContent(control('total')) !== 'Total: 616.78', await page.textContent(control('total')));
  check('the page did not go anywhere for it', page.url() === site + 'play.html#screenStart', page.url());

  // ---- the newer controls
  await page.goto(site + 'play.html#screenShowcase');
  check('the showcase is drawn: a table, radio buttons and a picture', await titled('Design an order')
    && await page.$$eval('table.bs-table tbody tr', (r) => r.length) >= 3
    && await page.$$eval('.bs-radios input[type=radio]', (r) => r.length) >= 2
    && await page.$eval('img.bs-image', (i) => i.src.startsWith('data:image/png;base64,') && i.complete && i.naturalWidth > 0),
    await page.textContent('.bs-player'));
  await page.click('button' + control('price'));
  check('a press with nothing chosen is answered with errors beside the fields', /\S/.test(await status())
    && await page.$$eval('.bs-error', (e) => e.length) >= 1
    && await page.$eval(control('product') + ' table', (t) => t.getAttribute('aria-invalid')) === 'true',
    await page.textContent('.bs-player'));
  await page.click('table.bs-table tbody tr:nth-child(1) td:nth-child(2)');
  check('a click on a row chooses it', await page.$eval('table.bs-table tbody tr:nth-child(1)', (r) => r.className) === 'bs-chosen'
    && await page.$eval('table.bs-table tbody tr:nth-child(1) input', (i) => i.checked), '');
  await page.check('.bs-radios label:nth-of-type(3) input');   // gold
  await page.fill(control('quantity') + ' input', '250');
  const before = await page.textContent('.bs-status');
  await page.click('button' + control('price'));
  await status(before);
  check('a good order is priced in a table', await page.$$eval('table.bs-table tbody tr', (rows) => rows.map((r) => r.textContent)
    .join('|')).then((t) => /616\.78/.test(t)), await page.textContent('.bs-player'));

  // ---- the hostile server, through a page of the check's own
  await page.goto(site + 'hostile-play.html');
  await titled('the script of me');
  check('markup is shown as it was written, and nothing of it became an element',
    await page.textContent(control('one')) === '<a href="http://example.org/">click</a> <b>bold</b> &amp; <script>x</script>'
    && await page.$$eval('.bs-player a, .bs-player b, .bs-player script', (e) => e.length) === 0
    && await page.inputValue(control('typed') + ' input') === '<p>go stack "x"</p>', await page.textContent('.bs-player'));
  const shownBefore = await page.innerHTML('.bs-screen');
  let refused = [];
  for (const which of ['image-not-picture', 'image-not-base64', 'html-key', 'script-key', 'name-quote', 'call-words', 'set-unknown']) {
    await page.evaluate((w) => window.player.ask('hostile', { which: w }), which);
    const said = await page.textContent('.bs-status');
    if (!said.startsWith('The server sent a screen this player will not show:') || await page.innerHTML('.bs-screen') !== shownBefore) {
      refused.push(which + ': ' + said.slice(0, 60));
    }
  }
  check('screens it must refuse are refused in a browser too, and the screen stays', refused.length === 0, refused.join('; '));
  check('nothing it was sent opened a dialog, threw, or asked another site for anything',
    dialogs.length === 0 && errors.length === 0 && outside.length === 0, [dialogs, errors, outside].join(' / '));
  await browser.close();
  console.log('DONE');
}

main().catch((error) => {
  console.log('FAIL web player in a browser: the test ran: ' + (error && error.stack || error));
  console.log('DONE');
});
