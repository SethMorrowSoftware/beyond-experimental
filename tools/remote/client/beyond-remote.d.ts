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
  /** Who is signed in, and the protocol the server speaks. */
  hello(): Promise<Hello>;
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
 * "bad_answer", "internal", or a code of the application's own.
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

/** The parameter to send for a file: its bytes as base64 text. */
export function fileParam(what: Blob | ArrayBuffer | Uint8Array): Promise<string>;
/** The bytes of a file a handler gave back. */
export function fileBytes(answer: FileAnswer): Uint8Array;
/** The same as a Blob of the answer's type. */
export function fileBlob(answer: FileAnswer): Blob;

// In a page that loads beyond-remote.js with a <script> element, all of
// the above is the global BeyondRemote.
export as namespace BeyondRemote;
