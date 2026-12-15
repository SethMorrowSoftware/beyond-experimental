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
 * beyond-remote.mjs beside this file is the same as an ES module, made
 * from this file; beyond-remote.d.ts has the types of both.
 */
(function (root) {
  'use strict';

  var PROTOCOL = 1;
  // A sign-in token as the server makes one: it goes out again as a
  // header's value, so nothing else is taken for one.
  var SIGN_IN_TOKEN = /^[0-9a-f]{64}$/;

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

    function send(name, params) {
      var headers = { 'Content-Type': 'application/json', 'X-Beyond-Remote': String(PROTOCOL) };
      var sent = null;
      if (mode === 'token') {
        headers['X-Beyond-Remote-Auth'] = 'token';
        sent = signIn;
        if (sent) headers['X-Beyond-Token'] = sent;
      } else if (token) {
        headers['X-Beyond-CSRF'] = token;
      }
      var request = { v: PROTOCOL, call: name };
      if (params !== undefined) request.params = params;
      var init = { method: 'POST', headers: headers, credentials: mode === 'token' ? 'omit' : credentials,
                   body: JSON.stringify(request) };
      // A token is never sent on to where a redirect leads: fetch would
      // send the call there, its headers with it.
      if (mode === 'token') init.redirect = 'manual';
      var timer = null;
      if (timeout > 0 && typeof AbortController === 'function') {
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
          var answer;
          try { answer = JSON.parse(text); } catch (e) { answer = null; }
          if (!answer || typeof answer !== 'object' || answer.v !== PROTOCOL) {
            throw RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', response.status);
          }
          if (mode === 'token') {
            if (typeof answer.token === 'string' && SIGN_IN_TOKEN.test(answer.token)) keepSignIn(answer.token);
          } else if (typeof answer.csrf === 'string') {
            token = answer.csrf;
          }
          if (answer.ok === true) return answer.result;
          var error = answer.error || {};
          var status = error.status || response.status;
          // A token the server no longer knows (it ran out, or was
          // ended by a sign-out elsewhere) is forgotten; not one that
          // took its place while this call was on its way.
          if (mode === 'token' && sent && signIn === sent && error.code === 'sign_in' && status === 401) keepSignIn(null);
          throw RemoteError(error.code || 'failed', error.message, status, error.ref);
        });
      }, function (reason) {
        throw RemoteError('network', (reason && reason.message) || 'The server could not be reached.', 0);
      }).finally(function () { if (timer) clearTimeout(timer); });
    }

    function hello() {
      return send('remote.hello');
    }

    // A call the server refuses for its token (none yet, or one from
    // before a sign-in elsewhere) is tried once more with a new token.
    function invoke(name, params) {
      return send(name, params).catch(function (error) {
        if (error.code !== 'csrf') throw error;
        return hello().then(function () { return send(name, params); });
      });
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
      /* hello(): { protocol, user }; user is who is signed in, or "". */
      hello: hello,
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

  var api = { connect: connect, RemoteError: RemoteError, protocol: PROTOCOL,
              fileParam: fileParam, fileBytes: fileBytes, fileBlob: fileBlob };
  if (typeof module === 'object' && module.exports) module.exports = api;
  else root.BeyondRemote = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
const api = module.exports;
export const connect = api.connect;
export const RemoteError = api.RemoteError;
export const protocol = api.protocol;
export const fileParam = api.fileParam;
export const fileBytes = api.fileBytes;
export const fileBlob = api.fileBlob;
export default api;
