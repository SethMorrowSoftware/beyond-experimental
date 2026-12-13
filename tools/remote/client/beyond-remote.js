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
 */
(function (root) {
  'use strict';

  var PROTOCOL = 1;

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
   *            fetch: a fetch to use in place of the global one
   *            timeout: milliseconds before a call is given up (30000)
   */
  function connect(url, options) {
    options = options || {};
    var doFetch = options.fetch || (typeof fetch === 'function' ? fetch.bind(root) : null);
    if (!doFetch) throw new Error('BeyondRemote: no fetch here; pass options.fetch');
    var credentials = options.credentials || 'same-origin';
    var timeout = options.timeout === undefined ? 30000 : options.timeout;
    var token = null;

    function send(name, params) {
      var headers = { 'Content-Type': 'application/json', 'X-Beyond-Remote': String(PROTOCOL) };
      if (token) headers['X-Beyond-CSRF'] = token;
      var request = { v: PROTOCOL, call: name };
      if (params !== undefined) request.params = params;
      var init = { method: 'POST', headers: headers, credentials: credentials, body: JSON.stringify(request) };
      var timer = null;
      if (timeout > 0 && typeof AbortController === 'function') {
        var abort = new AbortController();
        init.signal = abort.signal;
        timer = setTimeout(function () { abort.abort(); }, timeout);
      }
      return doFetch(url, init).then(function (response) {
        return response.text().then(function (text) {
          var answer;
          try { answer = JSON.parse(text); } catch (e) { answer = null; }
          if (!answer || typeof answer !== 'object' || answer.v !== PROTOCOL) {
            throw RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', response.status);
          }
          if (typeof answer.csrf === 'string') token = answer.csrf;
          if (answer.ok === true) return answer.result;
          var error = answer.error || {};
          throw RemoteError(error.code || 'failed', error.message, error.status || response.status, error.ref);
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
      hello: hello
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
