// beyond-remote.mjs: beyond-remote.js as an ES module.
//
//   import { connect } from './beyond-remote.mjs';
//
// Made from beyond-remote.js by "remote_kit.py module": change that file
// and make this one again. SPDX-License-Identifier: MIT (the LICENSE
// file beside it).
const module = { exports: {} };
/*
 * beyond-remote.js: calls the handlers a Beyond Remote server exposes.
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
 *   const remote = BeyondRemote.connect('/remote.lc');
 *   const quote = await remote.call('quoteFor', 250, 'gold');
 *
 * A call resolves with the handler's value. It rejects with a
 * BeyondRemote.RemoteError, whose code says what went wrong ("sign_in",
 * "no_such_call", a code of the application's own, "network"...), with
 * the message, the HTTP status and, for a server error, the reference
 * the server wrote in its log.
 *
 *   const remote = BeyondRemote.connect('/remote.lc', { retries: 2 });
 *   const order = await remote.callOnce(key, 'placeOrder', basket);
 *   const [quote, ladder] = await remote.batch([['quoteFor', 250, 'gold'], ['priceLadder']]);
 *
 * With retries a call that got no answer is sent again, under a key
 * that lets the server run it once; callOnce sends a call under a key
 * of the page's own; batch sends several calls in one request.
 *
 *   await remote.upload('addPhoto', ['holiday', input.files[0]], {
 *     onProgress: function (sent, total) { bar.value = sent / total; }
 *   });
 *
 * upload sends a call whose file goes as it is, not as text inside the
 * call, and tells how far it has come.
 *
 * beyond-remote.mjs beside this file is the same as an ES module, made
 * from this file; beyond-remote.d.ts has the types of both.
 */
(function (root) {
  'use strict';

  var PROTOCOL = 1;
  // A sign-in token as the server makes one: it goes out again as a
  // header's value, so nothing else is taken for one.
  var SIGN_IN_TOKEN = /^[0-9a-f]{64}$/;
  // A call's key as the server takes one.
  var CALL_KEY = /^[A-Za-z0-9_-]{16,128}$/;
  // A link to a file as the server makes one (remoteFileLink): the name
  // of its page and a signed text, and nothing that leads elsewhere.
  var FILE_LINK = /^[A-Za-z0-9][A-Za-z0-9._-]{0,99}\?l=[A-Za-z0-9._-]{1,700}$/;

  function RemoteError(code, message, status, ref) {
    var error = new Error(message || code);
    error.name = 'RemoteError';
    error.code = code;
    error.status = status || 0;
    if (ref) error.ref = ref;
    Object.setPrototypeOf(error, RemoteError.prototype);
    return error;
  }
  RemoteError.prototype = Object.create(Error.prototype);
  RemoteError.prototype.constructor = RemoteError;

  /*
   * connect(url, options)
   *   url      the address of the server's page (remote.lc)
   *   options  credentials: what fetch does with the session cookie;
   *              'same-origin' (the default), or 'include' for a page of
   *              another site that the server lists in its allowedOrigins
   *            mode: 'cookie' (the default: a sign-in is kept by the
   *              browser, as a session cookie no script can read) or
   *              'token': a sign-in gives a token, which this object
   *              keeps and sends with each call, and no cookie is sent
   *              or kept. For where a cookie does not serve: a page of
   *              another site (browsers keep fewer and fewer cookies for
   *              those), an extension, a worker, node. A token is the
   *              sign-in: whatever script can read it is signed in, so
   *              on a page of the server's own site stay with 'cookie'.
   *            token: a sign-in token kept from before (token mode)
   *            onToken: called with the token whenever it changes: the
   *              new one after a sign-in, null once the server no longer
   *              knows it. Keep it there, if it is to outlast the page.
   *            fetch: a fetch to use in place of the global one
   *            timeout: milliseconds before a call is given up (30000)
   *            retries: how many more times a call is sent when it got
   *              no answer (the server was not reached, or was silent
   *              for the timeout), from 0 (the default: never) to 10.
   *              A call that is sent again goes under a key, the same
   *              each time, and a handler the server's page names with
   *              remoteOnce is then run once however often the call
   *              arrives. Any other handler may run twice: a call that
   *              got no answer may still have been carried out.
   *            retryWait: milliseconds before the first new try (500);
   *              doubled after each
   *            retryCalls: the names of the calls that may be sent
   *              again, a list or a text with commas; every call when
   *              left out
   */
  function connect(url, options) {
    options = options || {};
    var doFetch = options.fetch || (typeof fetch === 'function' ? fetch.bind(root) : null);
    if (!doFetch) throw new Error('BeyondRemote: no fetch here; pass options.fetch');
    var credentials = options.credentials || 'same-origin';
    var timeout = options.timeout === undefined ? 30000 : options.timeout;
    var mode = options.mode === undefined ? 'cookie' : options.mode;
    if (mode !== 'cookie' && mode !== 'token') throw new TypeError("BeyondRemote: mode is 'cookie' or 'token'");
    var onToken = typeof options.onToken === 'function' ? options.onToken : null;
    var token = null;      // the session's token (cookie mode)
    var signIn = null;     // the sign-in token (token mode)

    function plainToken(value) {
      if (value === null || value === undefined || value === '') return null;
      if (typeof value !== 'string' || !SIGN_IN_TOKEN.test(value)) {
        throw new TypeError('BeyondRemote: not a sign-in token of a Beyond Remote server');
      }
      return value;
    }
    function keepSignIn(value) {
      if (value === signIn) return;
      signIn = value;
      // (what the application does with it is its own: an error there
      // is not the call's)
      if (onToken) { try { onToken(value); } catch (e) { /* the application's */ } }
    }
    if (mode === 'token') signIn = plainToken(options.token);
    var retries = options.retries === undefined ? 0 : options.retries;
    if (typeof retries !== 'number' || retries % 1 !== 0 || retries < 0 || retries > 10) {
      throw new TypeError('BeyondRemote: retries is a whole number from 0 to 10');
    }
    var retryWait = options.retryWait === undefined ? 500 : options.retryWait;
    if (typeof retryWait !== 'number' || !(retryWait >= 0) || retryWait > 60000) {
      throw new TypeError('BeyondRemote: retryWait is milliseconds, from 0 to 60000');
    }
    var retryCalls = options.retryCalls === undefined || options.retryCalls === null ? [] : options.retryCalls;
    if (typeof retryCalls === 'string') retryCalls = retryCalls.split(',');
    if (!Array.isArray(retryCalls)) throw new TypeError('BeyondRemote: retryCalls is a list of names');
    retryCalls = retryCalls.map(function (name) { return String(name).trim(); }).filter(function (name) { return name !== ''; });

    // Uploads: a call whose file goes as the request's own bytes, after
    // the call, and not as base64 text inside it. Whether the server
    // takes them is asked once (null until then): a server from before
    // there were uploads answers 415, and files then go the old way.
    var takesUploads = typeof Blob === 'function' ? null : false, asking = null;
    // XMLHttpRequest tells how far a file has come, which fetch does
    // not. It is used where it does what this connection's fetch was
    // told to do: it cannot leave the cookie out, and it would follow a
    // redirect with the sign-in token still among the headers.
    var useXhr = !options.fetch && mode === 'cookie' && credentials !== 'omit' && typeof XMLHttpRequest === 'function';

    function told(job, sent) {
      if (!job.onProgress) return;
      sent = Math.max(0, Math.min(job.size, sent));
      if (sent <= job.told) return;
      job.told = sent;
      // (what the application does with it is its own)
      try { job.onProgress(sent, job.size); } catch (e) { /* the application's */ }
    }

    function mayRetry(name) {
      return retries > 0 && (retryCalls.length === 0 || retryCalls.indexOf(name) >= 0);
    }
    function later(milliseconds) {
      return new Promise(function (resolve) { setTimeout(resolve, milliseconds); });
    }

    // One request and the server's answer to it, whatever it says: what
    // the answer brings to keep (the session's token, a sign-in token)
    // is kept here.
    // (job: for an upload, the file that follows the call, and what
    // is to be told of its way)
    function post(request, job) {
      var headers = { 'Content-Type': job ? 'application/octet-stream' : 'application/json', 'X-Beyond-Remote': String(PROTOCOL) };
      var sent = null, body = JSON.stringify(request), head;
      if (mode === 'token') {
        headers['X-Beyond-Remote-Auth'] = 'token';
        sent = signIn;
        if (sent) headers['X-Beyond-Token'] = sent;
      } else if (token) {
        headers['X-Beyond-CSRF'] = token;
      }
      if (job) {
        // the call's length in bytes, a line's end, the call, the file
        head = new Blob([body]);
        body = new Blob([head.size + '\n', head, job.file]);
        job.told = -1;
        if (useXhr && !job.asks) {
          return viaXhr(headers, body, job).then(function (got) { return took(got.text, got.status, sent); });
        }
      }
      var init = { method: 'POST', headers: headers, credentials: mode === 'token' ? 'omit' : credentials, body: body };
      // A token is never sent on to where a redirect leads: fetch would
      // send the call there, its headers with it.
      if (mode === 'token') init.redirect = 'manual';
      var timer = null;
      if (job && !job.asks) {
        // (nothing here tells whether a file is still on its way or the
        // server is silent, so no time is counted: a signal stops it)
        if (job.signal) init.signal = job.signal;
      } else if (timeout > 0 && typeof AbortController === 'function') {
        var abort = new AbortController();
        init.signal = abort.signal;
        timer = setTimeout(function () { abort.abort(); }, timeout);
      }
      return doFetch(url, init).then(function (response) {
        if (mode === 'token' && (response.type === 'opaqueredirect' || (response.status >= 300 && response.status < 400))) {
          throw RemoteError('redirect', "The server's address answers with a redirect. Connect to the address it leads to.",
            response.status);
        }
        return response.text().then(function (text) {
          if (job) told(job, job.size);
          return took(text, response.status, sent);
        });
      }, function (reason) {
        if (job && job.signal && job.signal.aborted) throw RemoteError('aborted', 'The upload was stopped.', 0);
        throw RemoteError('network', (reason && reason.message) || 'The server could not be reached.', 0);
      }).finally(function () { if (timer) clearTimeout(timer); });
    }

    // What an answer's text says, and what it brings to keep.
    function took(text, status, sent) {
      var answer;
      try { answer = JSON.parse(text); } catch (e) { answer = null; }
      if (!answer || typeof answer !== 'object' || answer.v !== PROTOCOL) {
        throw RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', status);
      }
      if (mode === 'token') {
        if (typeof answer.token === 'string' && SIGN_IN_TOKEN.test(answer.token)) keepSignIn(answer.token);
      } else if (typeof answer.csrf === 'string') {
        token = answer.csrf;
      }
      return { answer: answer, status: status, sent: sent };
    }

    // An upload by XMLHttpRequest. The connection's timeout is how long
    // nothing may move: it starts again whenever more of the file has
    // gone, so a large file on a slow line is not given up while it is
    // still going.
    function viaXhr(headers, body, job) {
      return new Promise(function (resolve, reject) {
        var xhr = new XMLHttpRequest(), timer = null, stopped = false, name;
        // (a signal given before this, while the connection asked whether
        // the server takes uploads or before a try again, is not given
        // again to a listener added now)
        if (job.signal && job.signal.aborted) {
          reject(RemoteError('aborted', 'The upload was stopped.', 0));
          return;
        }
        var before = body.size - job.size;   // (the call, ahead of the file)
        function stop() { stopped = true; xhr.abort(); }
        function moved() {
          if (timer) clearTimeout(timer);
          timer = timeout > 0 ? setTimeout(function () { xhr.abort(); }, timeout) : null;
        }
        function end(settle, value) {
          if (timer) clearTimeout(timer);
          if (job.signal) job.signal.removeEventListener('abort', stop);
          settle(value);
        }
        xhr.open('POST', url, true);
        xhr.withCredentials = credentials === 'include';
        for (name in headers) {
          if (Object.prototype.hasOwnProperty.call(headers, name)) xhr.setRequestHeader(name, headers[name]);
        }
        xhr.upload.onprogress = function (event) { moved(); told(job, event.loaded - before); };
        xhr.upload.onload = function () { moved(); told(job, job.size); };
        xhr.onload = function () { end(resolve, { text: xhr.responseText, status: xhr.status }); };
        xhr.onerror = function () { end(reject, RemoteError('network', 'The server could not be reached.', 0)); };
        xhr.onabort = function () {
          end(reject, stopped ? RemoteError('aborted', 'The upload was stopped.', 0)
            : RemoteError('network', 'The server did not answer in time.', 0));
        };
        if (job.signal) job.signal.addEventListener('abort', stop);
        moved();
        xhr.send(body);
      });
    }

    // The error a refusal is told as. A token the server no longer
    // knows (it ran out, or was ended by a sign-out elsewhere) is
    // forgotten; not one that took its place while the call was on its
    // way.
    function refusal(error, status, sent) {
      status = error.status || status;
      if (mode === 'token' && sent && signIn === sent && error.code === 'sign_in' && status === 401) keepSignIn(null);
      return RemoteError(error.code || 'failed', error.message, status, error.ref);
    }

    function send(name, params, key, job) {
      var request = { v: PROTOCOL, call: name };
      if (params !== undefined) request.params = params;
      if (key) request.once = key;
      if (job) request.file = job.place;
      return post(request, job).then(function (got) {
        if (got.answer.ok === true) return got.answer.result;
        throw refusal(got.answer.error || {}, got.status, got.sent);
      });
    }

    function hello() {
      return send('remote.hello');
    }

    // A call the server refuses for its token (none yet, or one from
    // before a sign-in elsewhere) is tried once more with a new token.
    function sendTwice(name, params, key, job) {
      return send(name, params, key, job).catch(function (error) {
        if (error.code !== 'csrf') throw error;
        return hello().then(function () { return send(name, params, key, job); });
      });
    }

    // With retries, a call that got no answer is sent again, under the
    // key it went with the first time; and so is one the server says it
    // is still working on (the first try, which this side gave up).
    function invoke(name, params, key, job) {
      var left = mayRetry(name) ? retries : 0, wait = retryWait;
      if (left > 0 && !key) key = randomKey();
      function attempt() {
        return sendTwice(name, params, key, job).catch(function (error) {
          if (left < 1 || (error.code !== 'network' && error.code !== 'once_running')) throw error;
          left -= 1;
          var pause = wait;
          wait = wait * 2;
          return later(pause).then(attempt);
        });
      }
      return attempt();
    }

    // Whether the server takes uploads: asked once, with a hello sent
    // the way an upload is and no file after it. A server that has
    // uploads answers it as any hello (and with the session's token,
    // so that a large file is not sent to be refused for want of one);
    // a server from before answers 415.
    function whetherUploads() {
      if (takesUploads !== null) return Promise.resolve(takesUploads);
      if (!asking) {
        asking = post({ v: PROTOCOL, call: 'remote.hello', params: [null], file: 1 },
          { place: 1, file: new Blob([]), size: 0, asks: true }).then(function (got) {
          var error = got.answer.error || {};
          asking = null;
          if (got.answer.ok === true) takesUploads = true;
          else if (error.code === 'content_type') takesUploads = false;
          else throw refusal(error, got.status, got.sent);
          return takesUploads;
        }, function (error) {
          asking = null;
          throw error;
        });
      }
      return asking;
    }

    function isFile(what) {
      return what instanceof Uint8Array || what instanceof ArrayBuffer
        || (typeof Blob === 'function' && what instanceof Blob);
    }

    function upload(name, params, how) {
      var list, place = 0, i, key = null, job;
      how = how || {};
      if (!Array.isArray(params)) {
        return Promise.reject(new TypeError("BeyondRemote: upload takes the call's parameters as a list, the file among them"));
      }
      list = params.slice();
      for (i = 0; i < list.length; i++) {
        if (!isFile(list[i])) continue;
        if (place) return Promise.reject(new TypeError('BeyondRemote: upload sends one file; give the others with fileParam'));
        place = i + 1;
      }
      if (!place) {
        return Promise.reject(new TypeError('BeyondRemote: upload takes a File, a Blob, an ArrayBuffer or a Uint8Array among the parameters'));
      }
      if (how.onProgress !== undefined && how.onProgress !== null && typeof how.onProgress !== 'function') {
        return Promise.reject(new TypeError('BeyondRemote: onProgress is a function'));
      }
      if (how.signal !== undefined && how.signal !== null
          && (typeof how.signal !== 'object' || typeof how.signal.addEventListener !== 'function')) {
        return Promise.reject(new TypeError('BeyondRemote: signal is an AbortSignal'));
      }
      if (how.once !== undefined && how.once !== null) {
        if (typeof how.once !== 'string' || !CALL_KEY.test(how.once)) return Promise.reject(new TypeError(KEY_WORDS));
        key = how.once;
      }
      job = { place: place, file: list[place - 1], onProgress: how.onProgress || null, signal: how.signal || null, told: -1 };
      job.size = job.file instanceof ArrayBuffer || job.file instanceof Uint8Array ? job.file.byteLength : job.file.size;
      list[place - 1] = null;
      if (job.signal && job.signal.aborted) return Promise.reject(RemoteError('aborted', 'The upload was stopped.', 0));
      // A signal given while the connection asked whether the server takes
      // uploads, or while the file was made text, stops it before anything
      // more is sent. (Inside the call, the old way, it is sent as any
      // call: from then on a signal does not stop it.)
      function stopped() {
        if (job.signal && job.signal.aborted) throw RemoteError('aborted', 'The upload was stopped.', 0);
      }
      return whetherUploads().then(function (direct) {
        stopped();
        if (direct) return invoke(name, list, key, job);
        // (a server from before uploads: the file as text inside the call)
        return fileParam(job.file).then(function (text) {
          var all = list.slice();
          stopped();
          all[place - 1] = text;
          return invoke(name, all, key);
        }).then(function (value) {
          told(job, job.size);
          return value;
        });
      });
    }

    // Several calls in one request. Each is answered by itself: the
    // promise is of a list with, for each call in its order,
    // { status: 'fulfilled', value } or { status: 'rejected', reason }
    // (a RemoteError), as Promise.allSettled gives them. It rejects
    // only when the request as a whole got no answer or was refused.
    function batchCall(item) {
      var one;
      if (Array.isArray(item) && typeof item[0] === 'string') return { call: item[0], params: item.slice(1) };
      if (item && typeof item === 'object' && !Array.isArray(item) && typeof item.call === 'string') {
        one = { call: item.call };
        if (item.params !== undefined) one.params = item.params;
        if (item.once !== undefined && item.once !== null) {
          if (typeof item.once !== 'string' || !CALL_KEY.test(item.once)) throw new TypeError(KEY_WORDS);
          one.once = item.once;
        }
        return one;
      }
      throw new TypeError("BeyondRemote: a call of a batch is ['name', parameter...] or { call, params, once }");
    }

    function several(list) {
      var calls, settled, left, wait = retryWait, saidHello = false;
      if (!Array.isArray(list) || list.length === 0) {
        return Promise.reject(new TypeError('BeyondRemote: batch takes a list of calls'));
      }
      try { calls = list.map(batchCall); } catch (e) { return Promise.reject(e); }
      settled = new Array(calls.length);
      left = calls.every(function (one) { return mayRetry(one.call); }) ? retries : 0;
      if (left > 0) {
        calls.forEach(function (one) {
          var key = one.once ? null : randomKey();
          if (key) one.once = key;
        });
      }
      function pause() {
        var now = wait;
        left -= 1;
        wait = wait * 2;
        return later(now);
      }
      // asks the calls at these places in the list, and files each answer
      function ask(places) {
        var request = { v: PROTOCOL, calls: places.map(function (place) { return calls[place]; }) };
        return post(request).then(function (got) {
          var answer = got.answer, refused = [];
          if (answer.ok !== true) throw refusal(answer.error || {}, got.status, got.sent);
          if (!Array.isArray(answer.results) || answer.results.length !== places.length) {
            throw RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', got.status);
          }
          answer.results.forEach(function (one, n) {
            if (one && one.ok === true) {
              settled[places[n]] = { status: 'fulfilled', value: one.result };
              return;
            }
            var reason = refusal((one && one.error) || {}, 0, got.sent);
            settled[places[n]] = { status: 'rejected', reason: reason };
            if (reason.code === 'csrf') refused.push(places[n]);
          });
          // (those refused for the session's token: once more with a
          // new one, as one call is)
          if (refused.length === 0 || saidHello) return undefined;
          saidHello = true;
          return hello().then(function () { return attempt(refused); });
        });
      }
      function attempt(places) {
        return ask(places).catch(function (error) {
          if (left < 1 || error.code !== 'network') throw error;
          return pause().then(function () { return attempt(places); });
        });
      }
      // (the calls the server is still working on, from a try this side
      // gave up: asked again by themselves)
      function rest() {
        var running = [];
        settled.forEach(function (one, place) {
          if (one.status === 'rejected' && one.reason.code === 'once_running') running.push(place);
        });
        if (running.length === 0 || left < 1) return settled;
        return pause().then(function () { return attempt(running); }).then(rest);
      }
      return attempt(calls.map(function (one, place) { return place; })).then(rest);
    }

    return {
      /* call(name, p1, p2...): the parameters in order, eight at most. */
      call: function (name) {
        return invoke(name, Array.prototype.slice.call(arguments, 1));
      },
      /* callWith(name, value): one parameter; an object arrives as an array. */
      callWith: function (name, value) {
        return invoke(name, Array.isArray(value) ? [value] : value);
      },
      /* callOnce(key, name, p1, p2...): a call under a key of the page's
         own (BeyondRemote.newKey() makes one). A handler the server's
         page names with remoteOnce runs once for a key: sent again with
         the same key, by this object or by the page (a button pressed
         twice, a page loaded again), the call is answered with what it
         was answered the first time. One key for one thing the user
         means to do; a new try after a refusal takes a new key. */
      callOnce: function (key, name) {
        if (typeof key !== 'string' || !CALL_KEY.test(key)) return Promise.reject(new TypeError(KEY_WORDS));
        return invoke(name, Array.prototype.slice.call(arguments, 2), key);
      },
      /* batch([['name', p1...], { call, params, once }...]): several
         calls in one request, run in their order. Resolves with a list
         of { status: 'fulfilled', value } or { status: 'rejected',
         reason } for each. After a call that signs someone in or out
         the server runs none of the rest ("not_run"): send a sign-in
         by itself. */
      batch: several,
      /* upload(name, [p1, file, p3...], options): a call with a file
         among its parameters, which goes as it is and not as text
         inside the call: a third fewer bytes, less work for the server,
         and word of how far it has come. The file is a File or a Blob
         (from an <input type="file">), an ArrayBuffer or a Uint8Array;
         the server's page says how large it may be and of what kinds
         ("file" in remoteParams), and its maxRequestBytes must have
         room for it.

           await remote.upload('addPhoto', ['holiday', input.files[0]], {
             onProgress: function (sent, total) { bar.value = sent / total; }
           });

         options: onProgress(sent, total), called with the bytes of the
           file that have gone (in a browser, as they go; where there is
           no XMLHttpRequest, or the connection is in token mode, once,
           when all have); signal, an AbortSignal that stops the upload
           (it then rejects with the code "aborted"); once, a key as
           callOnce takes one.
         Resolves and rejects as call does. In a browser the
         connection's timeout is how long nothing may move, not how
         long the upload may take; elsewhere no time is counted. A
         server from before uploads is sent the file the old way. */
      upload: upload,
      /* hello(): { protocol, user }; user is who is signed in, or "". */
      hello: hello,
      /* linkUrl(link): the address of a link to a file, which a handler
         made with remoteFileLink and a call brought: for where a call
         cannot go, as the src of an <img> or a <video> and the href of
         a download. It is the link beside the server's own address;
         a text that is no such link throws a TypeError, so that what
         a server answers is never an address of somewhere else.

           image.src = remote.linkUrl(await remote.call('portraitLink'));

         Whoever has the address has the file until the link runs out:
         it is not for a page's own address or for a log. */
      linkUrl: function (link) {
        if (typeof link !== 'string' || !FILE_LINK.test(link)) {
          throw new TypeError('BeyondRemote: not a link to a file that a handler made with remoteFileLink');
        }
        var page = String(url).replace(/[?#].*$/, '');
        return page.slice(0, page.lastIndexOf('/') + 1) + link;
      },
      /* 'cookie' or 'token': how this connection keeps a sign-in. */
      mode: mode,
      /* token(): the sign-in token (token mode), or null: what to keep
         for the next time, and to give back as options.token. */
      token: function () { return signIn; },
      /* setToken(token): gives one back, or forgets it with null (which
         signs nobody out on the server: call your sign-out first). */
      setToken: function (value) {
        if (mode !== 'token') throw new Error("BeyondRemote: setToken is for a connection made with mode: 'token'");
        keepSignIn(plainToken(value));
      }
    };
  }

  /*
   * newKey(): a key for callOnce, 32 letters and digits that nobody
   *   can guess. Keep it with what it stands for (the order form, the
   *   payment) for as long as that may be sent again.
   */
  var KEY_WORDS = "BeyondRemote: a call's key is 16 to 128 letters, digits, - or _ (BeyondRemote.newKey() makes one)";

  var NODE_ASKS = ['re', 'quire'].join('');

  function randomKey() {
    var source = root.crypto, bytes, out = '', i;
    // (Node 18 has the same thing, but not under the name crypto
    // unless a program asks for it. It is looked for only where there
    // is no crypto at all, so a browser and Node 20 never come here,
    // and by a name put together here, so that a bundler making a
    // page of this file finds no "crypto" to bring along)
    if (!source && typeof module === 'object' && module && typeof process === 'object' && process &&
        process.versions && process.versions.node) {
      try { source = module[NODE_ASKS]('crypto').webcrypto; } catch (e) { source = null; }
    }
    if (!source || typeof source.getRandomValues !== 'function' || typeof Uint8Array !== 'function') return null;
    bytes = new Uint8Array(16);
    source.getRandomValues(bytes);
    for (i = 0; i < bytes.length; i++) out += (bytes[i] < 16 ? '0' : '') + bytes[i].toString(16);
    return out;
  }

  function newKey() {
    var key = randomKey();
    if (!key) throw new Error('BeyondRemote: nothing here makes random numbers (crypto.getRandomValues); make the key yourself');
    return key;
  }

  /*
   * Files travel inside a call and its answer as base64 text.
   *
   * fileParam(what): a promise of the parameter to send for a file: what
   *   is a File or a Blob (from an <input type="file">), an ArrayBuffer
   *   or a Uint8Array. The server's page says how large it may be and of
   *   what kinds ("file" in remoteParams).
   *
   *     var picture = await BeyondRemote.fileParam(input.files[0]);
   *     await remote.call('setPortrait', picture);
   */
  function bytesToBase64(bytes) {
    var out = '', i, chunk = 0x6000;   // (a multiple of 3: no padding inside)
    for (i = 0; i < bytes.length; i += chunk) {
      out += btoa(String.fromCharCode.apply(null, bytes.subarray(i, i + chunk)));
    }
    return out;
  }

  function fileParam(what) {
    if (what instanceof Uint8Array) return Promise.resolve(bytesToBase64(what));
    if (what instanceof ArrayBuffer) return Promise.resolve(bytesToBase64(new Uint8Array(what)));
    if (what && typeof what.arrayBuffer === 'function') {
      return what.arrayBuffer().then(function (buffer) { return bytesToBase64(new Uint8Array(buffer)); });
    }
    return Promise.reject(new TypeError('BeyondRemote.fileParam: a File, a Blob, an ArrayBuffer or a Uint8Array'));
  }

  /*
   * fileBytes(answer): the bytes (a Uint8Array) of a file a handler gave
   *   back with remoteFileAnswer. fileBlob(answer): the same as a Blob of
   *   the answer's type; answer.name is the name to save it under.
   *
   *     var answer = await remote.call('portrait');
   *     image.src = URL.createObjectURL(BeyondRemote.fileBlob(answer));
   *
   * A file from a server is somebody's file: show a picture as a picture
   * and offer anything else as a download. Never put one into the page
   * as HTML.
   */
  function fileBytes(answer) {
    if (!answer || answer.beyondRemoteFile !== true || typeof answer.base64 !== 'string') {
      throw new TypeError('BeyondRemote.fileBytes: not a file a handler gave back');
    }
    var text = atob(answer.base64), bytes = new Uint8Array(text.length), i;
    for (i = 0; i < text.length; i++) bytes[i] = text.charCodeAt(i);
    return bytes;
  }

  function fileBlob(answer) {
    return new Blob([fileBytes(answer)], { type: typeof answer.type === 'string' ? answer.type : 'application/octet-stream' });
  }

  var api = { connect: connect, RemoteError: RemoteError, protocol: PROTOCOL, newKey: newKey,
              fileParam: fileParam, fileBytes: fileBytes, fileBlob: fileBlob };
  if (typeof module === 'object' && module.exports) module.exports = api;
  else root.BeyondRemote = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
const api = module.exports;
export const connect = api.connect;
export const RemoteError = api.RemoteError;
export const protocol = api.protocol;
export const newKey = api.newKey;
export const fileParam = api.fileParam;
export const fileBytes = api.fileBytes;
export const fileBlob = api.fileBlob;
export default api;
