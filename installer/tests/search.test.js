// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the search on the cable, without a network
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { search } = require('../car/search');

const nothing = () => {};
const never = () => new AbortController().signal;
const parts = (answer, tried = []) => ({ own: () => ['169.254.7.7'], pauses: { first: 1, later: 5 },
  neighbours: async () => ['169.254.9.9', '169.254.255.255'],
  greet: async (host, port, _local, reach) => {
    tried.push({ host, port, reach });
    return answer(host, port, tried);
  } });

test('the search tries the usual address and the neighbours first, then every other', async () => {
  const tried = [];
  const found = await search(never(), nothing, nothing, parts((host, port) => host === '169.254.80.5' && port === 31,
    tried));
  assert.deepEqual(found, { host: '169.254.80.5', port: 31, localAddress: '169.254.7.7' });
  assert.deepEqual([tried[0].host, tried[2].host], ['169.254.199.99', '169.254.9.9']);
  assert.ok(tried[0].reach > 1000);
  for (const door of [22, 31]) {
    const before = tried.slice(0, tried.findIndex(one => one.reach < 1000));
    assert.equal(before.filter(one => one.host === '169.254.199.99' && one.port === door).length, 6);
  }
  assert.ok(!tried.some(one => /^169\.254\.(7\.7|255\.255)$/.test(one.host)));
  assert.equal(await search(never(), nothing, nothing, parts(() => false)), null);
  await assert.rejects(search(never(), nothing, nothing, { ...parts(), own: () => [] }), /No cable/);
});

test('an iDrive that answers late at the usual address is found during the long search', async () => {
  const tried = [];
  const late = (host, port, all) => {
    const again = all.filter(one => one.host === '169.254.199.99' && one.port === 22 && one.reach > 1000).length;
    // the six rounds before the long search get nothing
    return new Promise(resolve => setTimeout(resolve, 5, host === '169.254.199.99' && port === 22 && again > 7));
  };
  const found = await search(never(), nothing, nothing, parts(late, tried));
  assert.equal(found.host, '169.254.199.99');
  assert.ok(tried.length < 254 * 254);
});

test('stopping ends the search at once, also while an address keeps it waiting', async () => {
  const stop = new AbortController();
  const waiting = search(stop.signal, nothing, nothing, { ...parts(), greet: () => new Promise(nothing) });
  stop.abort();
  assert.equal(await waiting, null);
});
