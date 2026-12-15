// beyond-remote.d.ts: the types of beyond-remote.js, the client for web
// pages of a Beyond Remote server (and, through beyond-remote.d.mts, of
// beyond-remote.mjs).
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OXT-Beyond contributors

/** How a connection keeps a sign-in. */
export type Mode = 'cookie' | 'token';

export interface ConnectOptions {
  /**
   * What fetch does with the session cookie: 'same-origin' (the default),
   * or 'include' for a page of another site that the server lists in its
   * allowedOrigins. Not used in token mode, which sends no cookie.
   */
  credentials?: 'same-origin' | 'include' | 'omit';
  /**
   * 'cookie' (the default): a sign-in is kept by the browser, as a
   * session cookie no script can read. 'token': a sign-in gives a token,
   * which the connection keeps and sends with each call, and no cookie
   * is sent or kept. A token is the sign-in: whatever script can read it
   * is signed in.
   */
  mode?: Mode;
  /** A sign-in token kept from before (token mode). */
  token?: string | null;
  /**
   * Called with the token whenever it changes (token mode): the new one
   * after a sign-in, null once the server no longer knows it.
   */
  onToken?: (token: string | null) => void;
  /** A fetch to use in place of the global one. */
  fetch?: (input: string, init?: any) => Promise<any>;
  /** Milliseconds before a call is given up (30000; 0 for no limit). */
  timeout?: number;
  /**
   * How many more times a call is sent when it got no answer, from 0
   * (the default: never) to 10. A call that is sent again goes under a
   * key, the same each time: a handler the server's page names with
   * remoteOnce is then run once however often the call arrives. Any
   * other handler may run twice.
   */
  retries?: number;
  /** Milliseconds before the first new try (500); doubled after each. */
  retryWait?: number;
  /**
   * The names of the calls that may be sent again, a list or a text
   * with commas; every call when left out.
   */
  retryCalls?: string | readonly string[] | null;
}

/**
 * One call of a batch: the handler's name and then its parameters, or
 * the same with names, where `once` is a key as callOnce takes one.
 */
export type BatchCall = readonly [name: string, ...params: unknown[]] | { call: string; params?: unknown; once?: string | null };

/** What became of one call of a batch. */
export type BatchResult<T = any> = { status: 'fulfilled'; value: T } | { status: 'rejected'; reason: RemoteError };

/** A file that upload sends as it is. */
export type UploadFile = Blob | ArrayBuffer | Uint8Array;

export interface UploadOptions {
  /**
   * Called with the bytes of the file that have gone and the file's
   * size: in a browser as they go, and elsewhere (or in token mode) once,
   * when all have.
   */
  onProgress?: ((sent: number, total: number) => void) | null;
  /** Stops the upload; it then rejects with the code "aborted". */
  signal?: AbortSignal | null;
  /** A key as callOnce takes one. */
  once?: string | null;
}

/** What remote.hello answers. */
export interface Hello {
  protocol: number;
  /** Who is signed in, or "". */
  user: string;
}

export interface Connection {
  /**
   * Calls a handler with its parameters in order (eight at most) and
   * resolves with what it returned. Rejects with a RemoteError.
   */
  call<T = any>(name: string, ...params: unknown[]): Promise<T>;
  /** Calls a handler with one parameter; an object arrives as an array. */
  callWith<T = any>(name: string, value: unknown): Promise<T>;
  /**
   * A call under a key of the page's own (newKey makes one). A handler
   * the server's page names with remoteOnce runs once for a key: sent
   * again with the same key, the call is answered with what it was
   * answered the first time. Rejects with a TypeError for a key that
   * is not 16 to 128 letters, digits, - or _.
   */
  callOnce<T = any>(key: string, name: string, ...params: unknown[]): Promise<T>;
  /**
   * Several calls in one request, run in their order. Resolves with a
   * list that has, for each call, what Promise.allSettled would give
   * for it. Rejects only when the request as a whole got no answer or
   * was refused. After a call that signs someone in or out the server
   * runs none of the rest (their reason's code is "not_run").
   */
  batch(calls: readonly BatchCall[]): Promise<BatchResult[]>;
  /**
   * Calls a handler with a file among its parameters (one File, Blob,
   * ArrayBuffer or Uint8Array in the list), which goes as it is after
   * the call and not as text inside it. The server's page must describe
   * that parameter as a file (remoteParams). Resolves and rejects as call
   * does, and with the code "aborted" when the signal stops it. Rejects
   * with a TypeError when the list holds no file or more than one. A
   * server from before uploads is sent the file the old way, and there
   * the signal stops it only until the call is sent.
   */
  upload<T = any>(name: string, params: readonly unknown[], options?: UploadOptions): Promise<T>;
  /** Who is signed in, and the protocol the server speaks. */
  hello(): Promise<Hello>;
  /**
   * The address of a link to a file, which a handler made with
   * remoteFileLink and a call brought: the src of an <img> or a
   * <video>, the href of a download. Throws a TypeError for a text
   * that is no such link. Whoever has the address has the file until
   * the link runs out.
   */
  linkUrl(link: string): string;
  /** How this connection keeps a sign-in. */
  readonly mode: Mode;
  /** The sign-in token (token mode), or null: what to keep for next time. */
  token(): string | null;
  /**
   * Gives back a token kept from before, or forgets it with null (which
   * signs nobody out on the server). Throws in cookie mode, and for a
   * text that is no token.
   */
  setToken(token: string | null): void;
}

/**
 * What a call rejects with. `code` says what went wrong: "sign_in",
 * "no_such_call", "too_many", "bad_params", "network", "redirect",
 * "bad_answer", "internal", "aborted" (an upload its signal stopped),
 * or a code of the application's own. For a
 * call under a key: "once_mismatch" (the key came before with another
 * call), "once_running", "once_unfinished", "once_done". In a batch:
 * "not_run".
 */
export interface RemoteError extends Error {
  name: 'RemoteError';
  code: string;
  /** The HTTP status, or 0 when there was no answer. */
  status: number;
  /** For a server error: the reference the server wrote in its log. */
  ref?: string;
}
export const RemoteError: {
  (code: string, message?: string, status?: number, ref?: string): RemoteError;
  new (code: string, message?: string, status?: number, ref?: string): RemoteError;
  readonly prototype: RemoteError;
};

/** A file a handler gave back with remoteFileAnswer. */
export interface FileAnswer {
  beyondRemoteFile: true;
  base64: string;
  name?: string;
  type?: string;
  size?: number;
}

/** Connects to the page of a Beyond Remote server (its remote.lc). */
export function connect(url: string, options?: ConnectOptions): Connection;

/** The protocol this client speaks. */
export const protocol: number;

/**
 * A key for callOnce: 32 letters and digits that nobody can guess.
 * Throws where nothing makes random numbers (no crypto.getRandomValues).
 */
export function newKey(): string;

/** The parameter to send for a file: its bytes as base64 text. */
export function fileParam(what: Blob | ArrayBuffer | Uint8Array): Promise<string>;
/** The bytes of a file a handler gave back. */
export function fileBytes(answer: FileAnswer): Uint8Array;
/** The same as a Blob of the answer's type. */
export function fileBlob(answer: FileAnswer): Blob;

// In a page that loads beyond-remote.js with a <script> element, all of
// the above is the global BeyondRemote.
export as namespace BeyondRemote;
