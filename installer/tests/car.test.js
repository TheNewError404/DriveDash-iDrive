// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the installer does on the car: copying, removing and restarting, on a folder of this PC
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const contents = require('../../apps/my-dashboard/installer/contents');
const { ALL, setup } = require('./setup');

test('copies all its files, and an update keeps what the driver has there', async t => {
  const { car, home, install, unit } = await setup(t);
  assert.equal((await car.state()).installed, false);
  await install();
  assert.deepEqual(fs.readdirSync(home).sort(), [...ALL, 'armed', ...contents.switches].sort());
  for (const name of ALL) assert.equal(fs.readFileSync(join(home, name), 'utf8'), 'new ' + name);
  const runs = unit.said.filter(one => one.startsWith('chmod 0755')).join();
  for (const name of contents.programs) assert.ok(runs.includes(`/${name}.tmp'`));
  for (const name of [...contents.kept, ...contents.starts, ...contents.old, ...contents.marks]) {
    fs.writeFileSync(join(home, name), name);
  }
  assert.equal((await car.state()).flags.disabled, true);
  await install();
  assert.deepEqual(fs.readdirSync(home).sort(), [...ALL, 'armed', ...contents.switches, ...contents.kept].sort());
  assert.deepEqual(fs.readdirSync(unit.path('/fs/ram3')), []);
});

test('a removal turns the page off now and deletes its files after the restart', async t => {
  const { car, home, install } = await setup(t);
  await install();
  fs.writeFileSync(join(home, 'chrono.txt'), 'runs');
  await car.remove();
  assert.ok(!fs.existsSync(join(home, contents.entry)) && !fs.existsSync(join(home, 'armed')));
  assert.equal((await car.state()).restartRequired, true);
  await assert.rejects(install(), /Restart the iDrive first/);
  assert.ok(fs.existsSync(join(home, contents.files[0])));
  await car.restart();
  assert.deepEqual([(await car.state()).installed, fs.existsSync(home)], [false, false]);
  await install();
  assert.equal((await car.state()).flags.armed, true);
});

test('the program in the head-up display ends before anything is changed', async t => {
  const { car, home, install, unit } = await setup(t);
  car.dash.patience = 1;
  unit.running.add(contents.drawing);
  await install();
  assert.equal(unit.running.size, 0);
  assert.ok(unit.said.findIndex(one => one.startsWith('slay')) < unit.said.findIndex(one => one.startsWith('cat >')));
  unit.running.add(contents.drawing);
  unit.stubborn = true;
  await assert.rejects(install(), /does not turn off/);
  await assert.rejects(car.remove(), /does not turn off/);
  assert.ok(fs.existsSync(join(home, contents.entry)));
});

test('files of others are left alone', async t => {
  const { car, home, install } = await setup(t);
  await install();
  fs.writeFileSync(join(home, 'mine.txt'), 'x');
  await car.remove();
  await car.restart();
  assert.equal((await car.state()).installed, false);
  assert.deepEqual(fs.readdirSync(home), ['mine.txt']);
});

test('a copy cut short does not start, is shown, and can be done again', async t => {
  const { car, home, install, unit } = await setup(t);
  await install();
  unit.spoil = (path, input) => (path.endsWith('nbt_dash.tmp') ? Buffer.from('half') : input);
  await assert.rejects(install(), /nbt_dash did not arrive whole/);
  const { installed, flags } = await car.state();
  assert.deepEqual([installed, flags.armed, fs.existsSync(join(home, contents.entry))], [true, false, false]);
  unit.spoil = null;
  await install();
  assert.equal((await car.state()).flags.armed, true);
});

test('nothing is written on software that lacks a function, or from damaged files', async t => {
  const other = await setup(t, { needs: 'fly' });
  await assert.rejects(other.install(), /cannot run on this iDrive software.\nMissing: fly/);
  const damaged = await setup(t);
  fs.writeFileSync(join(damaged.payload, 'nbt_dash'), 'changed');
  await assert.rejects(damaged.install(), /nbt_dash in this installer is damaged/);
  for (const { home } of [other, damaged]) assert.equal(fs.existsSync(home), false);
});

test('two installers never write together', async t => {
  const { install, home, unit } = await setup(t);
  fs.mkdirSync(unit.path('/fs/ram3/mynbt-manager.lock'));
  await assert.rejects(install(), /Another installer/);
  assert.equal(fs.existsSync(home), false);
});

test('a lost connection does not lock out the next start of the program', async t => {
  const { install, unit } = await setup(t);
  fs.mkdirSync(unit.path('/fs/ram3/mynbt-manager.lock'));
  fs.writeFileSync(unit.path('/fs/ram3/mynbt-manager.lock/drivedash'), '');
  await install();
  assert.deepEqual(fs.readdirSync(unit.path('/fs/ram3')), []);
});

test('a full disk leaves no half file behind', async t => {
  const { home, install, unit } = await setup(t);
  unit.spoil = path => {
    fs.writeFileSync(unit.path(path), 'half');
    throw new Error('No space left');
  };
  await assert.rejects(install(), /No space left/);
  assert.deepEqual(fs.readdirSync(home), []);
});

test('a restart from here is no failed start, unless it does not happen', async t => {
  let works = false;
  const { car, home, install, unit } = await setup(t, { restart: async () => { if (!works) throw new Error('no'); } });
  await install();
  const attempt = join(home, 'attempt');
  fs.writeFileSync(attempt, '1');
  fs.writeFileSync(unit.path(contents.pageLog), '12.345 started, trial begins\n');
  await assert.rejects(car.restart(), /no/);
  assert.ok(fs.existsSync(attempt));
  works = true;
  await car.restart();
  assert.ok(!fs.existsSync(attempt));
  // one from an earlier start did fail
  fs.writeFileSync(attempt, '1');
  await car.restart();
  assert.ok(fs.existsSync(attempt));
});
