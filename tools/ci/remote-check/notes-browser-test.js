// Beyond Remote: the third sample's page (tools/remote/sample/notes) in
// a real browser, used as two people would use it at once: the first to
// make an account, who is the admin, and one more
// (tools/ci/remote_check.py runs it with node when Playwright and its
// browser are there; argv[2] is the port of a try-out server on
// 127.0.0.1 that serves a deployment of the sample with no user yet,
// argv[3] the browser: chromium, firefox or webkit).
// Each check prints "PASS name" or "FAIL name: why"; the last line is DONE.
'use strict';

const port = process.argv[2];
const kind = process.argv[3] || 'chromium';
const site = 'http://127.0.0.1:' + port + '/';

function check(name, ok, why) {
  console.log(ok ? 'PASS notes page ' + name : 'FAIL notes page ' + name + ': ' + String(why).replace(/\s+/g, ' ').slice(0, 300));
}

async function main() {
  const playwright = require('playwright');
  const browser = await playwright[kind].launch();
  const errors = [];
  const outside = [];

  async function visitor() {
    const context = await browser.newContext();
    const page = await context.newPage();
    page.on('pageerror', (e) => errors.push(String(e)));
    // (a backup's download is a blob the page made itself, at its own origin)
    page.on('request', (r) => { if (r.url().indexOf(site) !== 0 && r.url().indexOf('blob:' + site) !== 0) outside.push(r.url()); });
    await page.goto(site);
    await said(page, 'who');
    return page;
  }

  async function said(page, id, not) {
    // the text of an element once it is no longer empty (or what it was)
    try {
      await page.waitForFunction(([i, n]) => {
        const t = document.getElementById(i).textContent;
        return t !== '' && t !== n;
      }, [id, not === undefined ? '' : not], { timeout: 30000 });
    } catch (e) { /* the check that follows says what was there */ }
    return page.textContent('#' + id);
  }

  async function shown(page, selector) {
    try {
      await page.waitForSelector(selector, { timeout: 30000 });
      return true;
    } catch (e) { return false; }
  }

  async function enter(page, name, password, make) {
    if (make) await page.click('#tabUp');
    await page.fill('#name', name);
    await page.fill('#password', password);
    await page.click('#enter');
  }

  try {
    const admin = await visitor();
    check('nobody is signed in at first', !(await admin.isVisible('#notesCard')) && !(await admin.isVisible('#peopleCard'))
      && !(await admin.isVisible('#meCard')), await admin.textContent('#who'));
    // (the sample sends no mail as it comes: what needs a letter says so
    // or is not shown)
    await admin.click('#forgotBox summary');
    await admin.fill('#forgotName', 'root');
    await admin.click('#forgotSend');
    await admin.waitForFunction(() => document.getElementById('forgotSaid').textContent !== '', null, { timeout: 30000 }).catch(() => {});
    check('a server that sends no mail says so to whoever forgot a password',
      /sends no mail/.test(await admin.textContent('#forgotSaid')), await admin.textContent('#forgotSaid'));
    await enter(admin, 'Root', 'first-admin-pw', true);
    check('the first account is made', await shown(admin, '#notesCard:not([hidden])'), await admin.textContent('#who'));
    check('and is not asked for an address it could not use', !(await admin.isVisible('#emailBox')), '');
    let text = await admin.textContent('#meRole');
    check('and is the admin', /admin/i.test(text) && await admin.isVisible('#peopleCard'), text);
    check('the password is not left in its box', (await admin.inputValue('#password')) === '', '');

    await admin.click('#add');
    text = await said(admin, 'said');
    check('an empty note is not sent', text === 'Write something first.' && (await admin.$$('#notes li')).length === 0, text);
    const note = 'Buy more gold leaf.\nAnd <b>silver</b> ☃ \u{1F600}';
    await admin.fill('#text', note);
    await admin.click('#add');
    await shown(admin, '#notes li');
    const first = (e) => e.firstChild.textContent;
    text = await admin.$eval('#notes li .body', first);
    check('a note is kept and shown as text, whole', text === note && (await admin.$$('#notes li b')).length === 0, text);

    const user = await visitor();
    await enter(user, 'grace', 'short', true);
    await user.waitForFunction(() => document.getElementById('who').className === 'error', null, { timeout: 30000 }).catch(() => {});
    text = await user.textContent('#who');
    check('a password too short is refused in the server\'s words', text === 'A password has at least 8 characters.', text);
    await user.fill('#password', 'hopper-1906');
    await user.click('#enter');
    check('a second account is made', await shown(user, '#notesCard:not([hidden])'), await user.textContent('#who'));
    text = await user.textContent('#meRole');
    check('which is no admin and sees no people', !/admin/i.test(text) && !(await user.isVisible('#peopleCard')), text);
    check('nor anyone else\'s notes', (await user.$$('#notes li')).length === 0, '');
    await user.fill('#text', 'mine alone');
    await user.click('#add');
    check('it keeps its own', await shown(user, '#notes li'), await user.textContent('#said'));

    await user.click('#tryPeople');
    text = await said(user, 'tried');
    check('asking for the people is refused by the server', /You may not do that\./.test(text), text);
    await user.click('#tryLong');
    try {
      await user.waitForFunction(() => /2000 characters/.test(document.getElementById('tried').textContent), null, { timeout: 30000 });
    } catch (e) { /* the check says */ }
    text = await user.textContent('#tried');
    check('and so is a note too long', /Parameter 1 must be text of at most 2000 characters\./.test(text), text);
    check('which left the notes as they were', (await user.$$('#notes li')).length === 1, '');

    await admin.reload();
    await shown(admin, '#people tbody tr:nth-child(2)');
    let rows = await admin.$$eval('#people tbody tr', (r) => r.map((x) => x.cells[0].textContent + '=' + x.cells[1].textContent));
    check('the admin sees who there is and how many notes each keeps',
      rows.length === 2 && /^grace.*=1$/.test(rows[0]) && /^root.*admin.*=1$/.test(rows[1]), rows.join(' | '));
    check('and none of their notes', !/mine alone/.test(await admin.textContent('body')), '');
    await shown(admin, '#notes li');
    text = await admin.$eval('#notes li .body', first).catch(() => '');
    check('the admin\'s own notes are still there', text === note, text);

    // what someone else does meanwhile shows when the admin asks again,
    // with no reload (found by hand, 2026-12-12: the count stayed as it
    // was when the page loaded)
    await user.fill('#text', 'a second of mine');
    await user.click('#add');
    await user.waitForFunction(() => document.querySelectorAll('#notes li').length === 2, null, { timeout: 30000 }).catch(() => {});
    await admin.click('#peopleRefresh');
    await admin.waitForFunction(() => /=2$/.test(document.querySelector('#people tbody tr').cells[0].textContent + '=' + document.querySelector('#people tbody tr').cells[1].textContent), null, { timeout: 30000 }).catch(() => {});
    rows = await admin.$$eval('#people tbody tr', (r) => r.map((x) => x.cells[0].textContent + '=' + x.cells[1].textContent));
    check('Refresh shows what the other has added since', /^grace.*=2$/.test(rows[0]), rows.join(' | '));
    await admin.fill('#text', 'one more of the admin\'s');
    await admin.click('#add');
    await admin.waitForFunction(() => /=2$/.test(document.querySelector('#people tbody tr:nth-child(2)').cells[1].textContent ? '=' + document.querySelector('#people tbody tr:nth-child(2)').cells[1].textContent : ''), null, { timeout: 30000 }).catch(() => {});
    rows = await admin.$$eval('#people tbody tr', (r) => r.map((x) => x.cells[0].textContent + '=' + x.cells[1].textContent));
    check('and the admin\'s own new note is counted at once', /^root.*=2$/.test(rows[1]), rows.join(' | '));
    await user.click('#notes li:nth-child(1) button');
    await user.waitForFunction(() => document.querySelectorAll('#notes li').length === 1, null, { timeout: 30000 }).catch(() => {});

    await admin.click('#people tbody tr:nth-child(1) button');
    await admin.waitForFunction(() => /disabled/.test(document.querySelector('#people tbody tr').textContent), null, { timeout: 30000 }).catch(() => {});
    check('the admin disables the other', /disabled/.test(await admin.textContent('#people tbody tr')), await admin.textContent('#peopleSaid'));
    await user.fill('#text', 'one more');
    await user.click('#add');
    text = await said(user, 'said');
    check('who is signed out at their next call', text === 'Sign in first.', text);
    await user.reload();
    await said(user, 'who');
    await enter(user, 'grace', 'hopper-1906', false);
    await user.waitForFunction(() => document.getElementById('who').className === 'error', null, { timeout: 30000 }).catch(() => {});
    text = await user.textContent('#who');
    check('and cannot sign in', text === 'That name and password do not match.', text);
    await admin.click('#people tbody tr:nth-child(1) button');
    await admin.waitForFunction(() => !/disabled/.test(document.querySelector('#people tbody tr').textContent), null, { timeout: 30000 }).catch(() => {});
    await enter(user, 'grace', 'hopper-1906', false);
    check('enabled again, they sign in', await shown(user, '#notesCard:not([hidden])'), await user.textContent('#who'));
    await shown(user, '#notes li');
    check('to the notes they had', (await user.$$('#notes li')).length === 1, '');

    await user.click('#meCard details:nth-of-type(1) summary');
    await user.fill('#old', 'hopper-1906');
    await user.fill('#new', 'hopper-1992');
    await user.click('#change');
    text = await said(user, 'meSaid');
    check('a password is changed', /changed/i.test(text), text);
    await user.fill('#text', 'after the change');
    await user.click('#add');
    await user.waitForFunction(() => document.querySelectorAll('#notes li').length === 2, null, { timeout: 30000 }).catch(() => {});
    check('and its owner is still signed in', (await user.$$('#notes li')).length === 2, await user.textContent('#said'));
    await user.reload();
    check('a reload keeps them signed in, with their notes', await shown(user, '#notes li:nth-child(2)'), await user.textContent('#who'));

    // the admin's backup: a file the server makes, and takes back
    check('no backup is offered to who is no admin', !(await user.isVisible('#backupGet')) && !(await user.isVisible('#backupPut')), '');
    const [download] = await Promise.all([admin.waitForEvent('download', { timeout: 30000 }), admin.click('#backupGet')]);
    const saved = require('fs').readFileSync(await download.path());
    check('the admin downloads a backup', download.suggestedFilename() === 'notes-backup.brbackup' &&
      saved.slice(0, 21).toString() === 'BeyondRemoteBackup 1\n' && /^A backup of \d+ bytes was made\.$/.test(await said(admin, 'backupSaid')),
      download.suggestedFilename() + ' ' + saved.slice(0, 30).toString());
    const had = (await admin.$$('#notes li')).length;
    await admin.click('#notes li:nth-child(1) button');
    await admin.waitForFunction((n) => document.querySelectorAll('#notes li').length === n - 1, had, { timeout: 30000 }).catch(() => {});
    await admin.setInputFiles('#backupFile', { name: 'notes-backup.brbackup', mimeType: 'application/octet-stream', buffer: saved });
    await admin.waitForFunction((n) => /put back/.test(document.getElementById('backupSaid').textContent) &&
      document.querySelectorAll('#notes li').length === n, had, { timeout: 30000 }).catch(() => {});
    check('and puts it back: a note removed since is there again', had > 0 && (await admin.$$('#notes li')).length === had &&
      /records? (was|were) put back/.test(await admin.textContent('#backupSaid')), await admin.textContent('#backupSaid'));
    await admin.setInputFiles('#backupFile', { name: 'other.brbackup', mimeType: 'application/octet-stream', buffer: Buffer.from('not one') });
    await admin.waitForFunction(() => /not a whole backup/.test(document.getElementById('backupSaid').textContent), null, { timeout: 30000 }).catch(() => {});
    text = await admin.textContent('#backupSaid');
    check('a file that is no backup is refused in words, and changes nothing',
      text === 'That file is not a whole backup, and nothing was changed.' && (await admin.$$('#notes li')).length === had, text);

    const wire = (await admin.textContent('#wire')) + (await user.textContent('#wire'));
    check('what was sent is shown', /signIn\(|whoAmI\(/.test(wire), wire.slice(0, 200));
    check('and never a password', !/first-admin|hopper/.test((await admin.textContent('body')) + (await user.textContent('body'))), '');

    await user.click('#meCard details:nth-of-type(3) summary');
    await user.fill('#closeWith', 'hopper-1992');
    await user.click('#close');
    await user.waitForFunction(() => /gone/.test(document.getElementById('who').textContent), null, { timeout: 30000 }).catch(() => {});
    text = await user.textContent('#who');
    check('an account is closed', /gone/.test(text) && !(await user.isVisible('#notesCard')), text);
    await admin.reload();
    await shown(admin, '#people tbody tr');
    rows = await admin.$$eval('#people tbody tr', (r) => r.map((x) => x.cells[0].textContent));
    check('and gone from the people', rows.length === 1 && /^root/.test(rows[0]), rows.join(' | '));

    await admin.click('#signOut');
    await admin.waitForFunction(() => document.getElementById('notesCard').hidden, null, { timeout: 30000 }).catch(() => {});
    check('sign out', !(await admin.isVisible('#notesCard')) && !(await admin.isVisible('#peopleCard')), await admin.textContent('#who'));
    check('the page asked nothing of any other site', outside.length === 0, outside.join(' '));
    check('the page had no script error', errors.length === 0, errors.join(' | '));
  } finally {
    await browser.close();
  }
}

main().catch((e) => check('run', false, e && e.stack ? e.stack : e)).then(() => console.log('DONE'));
