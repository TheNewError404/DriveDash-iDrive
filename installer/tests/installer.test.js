// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the installer's own rules, with a car that only answers
const assert = require('node:assert/strict');
const { test } = require('node:test');
const { Session } = require('../session');

function setup({ same = true, found = { host: '169.254.1.2', port: 22 } } = {}) {
  const done = [];
  let dash = { installed: false, flags: {} };
  const car = {
    sameSoftware: async () => same, state: async () => dash, close: () => done.push('close'),
    install: async folder => { done.push('install ' + folder); dash = { installed: true, flags: { armed: true } }; },
    remove: async () => { done.push('remove'); dash = { installed: false, flags: {}, restartRequired: true }; },
    restart: async () => done.push('restart'),
  };
  const garage = {
    find: async () => found,
    connect: async (options, _log, lost) => {
      if (options.password !== 'right') throw new Error('Login failed.');
      car.lost = lost;
      return car;
    },
  };
  const session = new Session({ garage, payload: action => action('files'), version: '1' });
  return { car, done, session };
}

test('installs after a yes to the risk, then restarts', async () => {
  const { done, session } = setup();
  await session.run('connect', { password: 'right' });
  assert.equal(session.view().step, 'ready');
  await session.run('install', {});
  assert.match(session.view().error, /Accept the risk/);
  await session.run('install', { accepted: true });
  assert.equal(session.view().error, null);
  assert.equal(session.view().change, 'installed');
  await session.run('restart');
  assert.equal(session.view().step, 'restarting');
  assert.deepEqual(done, ['install files', 'restart', 'close']);
});

test('other software takes a second yes and is then installed', async () => {
  const { done, session } = setup({ same: false });
  await session.run('connect', { password: 'right' });
  await session.run('install', { accepted: true });
  assert.match(session.view().error, /different software/);
  assert.deepEqual(done, []);
  await session.run('install', { accepted: true, otherSoftware: true });
  assert.deepEqual(done, ['install files']);
});

test('errors stay on the page: no car, wrong password, lost cable, nothing connected', async () => {
  const none = setup({ found: null }).session;
  await none.run('connect', { password: 'right' });
  assert.match(none.view().error, /No iDrive found/);
  const { car, session } = setup();
  await session.run('restart');
  assert.match(session.view().error, /Connect to the car first/);
  await session.run('connect', { password: 'wrong' });
  assert.deepEqual([session.view().step, session.view().error], ['connect', 'Login failed.']);
  await session.run('connect', { password: 'right' });
  car.lost();
  assert.deepEqual([session.view().step, session.view().error], ['connect', 'The connection was lost.']);
});

test('after a removal the restart still says so, also over a new connection', async () => {
  const { session } = setup();
  await session.run('connect', { password: 'right' });
  await session.run('remove');
  await session.run('connect', { password: 'right' });
  await session.run('restart');
  assert.deepEqual([session.view().step, session.view().change], ['restarting', 'removed']);
});

test('one action at a time, and only the known ones', async () => {
  const { session } = setup();
  const first = session.run('connect', { password: 'right' });
  await assert.rejects(session.run('remove'), /still running/);
  await first;
  await assert.rejects(session.run('constructor'), /Unknown action/);
});
