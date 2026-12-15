// Beyond Remote: the types of the web client as a page uses them, which
// loads beyond-remote.js with a <script> element and has the global
// BeyondRemote. Compiled and never run (see module.mts).
/// <reference path="../../../remote/client/beyond-remote.d.ts" />

const pageRemote: BeyondRemote.Connection = BeyondRemote.connect('remote.lc');
async function pageUse(): Promise<void> {
  const quote = await pageRemote.call<{ total: number }>('quoteFor', 250, 'gold');
  const total: number = quote.total;
  const hello: BeyondRemote.Hello = await pageRemote.hello();
  try {
    await pageRemote.call('loyaltyQuote', 10, 'plain');
  } catch (error) {
    if (error instanceof BeyondRemote.RemoteError && error.code === 'sign_in') {
      void error.status;
    }
  }
  const outcomes: BeyondRemote.BatchResult[] = await pageRemote.batch([['quoteFor', 250, 'gold'], ['priceLadder']]);
  const order = await pageRemote.callOnce(BeyondRemote.newKey(), 'placeOrder', 'tea');
  const address: string = pageRemote.linkUrl(await pageRemote.call<string>('portraitLink'));
  const options: BeyondRemote.UploadOptions = { onProgress: (sent, total) => { void (sent / total); } };
  const photo = await pageRemote.upload('addPhoto', ['holiday', new Blob(['x'])], options);
  void [total, hello, BeyondRemote.protocol, outcomes, order, address, photo];
}
void pageUse;
// @ts-expect-error there is no such function
BeyondRemote.disconnect();
