// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the installer does on the car: copying, removing and restarting, on a folder of this PC
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const contents = require('../../apps/my-dashboard/installer/contents');
const { pack } = require('../../apps/my-dashboard/installer/pack');
const { garage } = require('../car');
const { Unit } = require('./fake-car');

const ALL = [...contents.files, contents.entry].sort();
const APP = 'libAppFramework.A.so';

// the smallest library that offers one function
function library(name) {
  const data = Buffer.alloc(200);
  data.writeUInt32BE(0x7F454C46);
  data.writeUInt16LE(3, 18);
  data.writeUInt32LE(52, 32);
  data.writeUInt16LE(2, 48);
  [[56, 11], [68, 132], [72, 16], [76, 1], [108, 150]].forEach(([at, value]) => data.writeUInt32LE(value, at));
  data.writeUInt32LE(1, 132);
  data.writeUInt16LE(1, 146);
  data.write(name + '\0', 151);
  return data;
}

async function setup(t, { needs = 'draw', restart = async () => {} } = {}) {
  const root = fs.mkdtempSync(join(tmpdir(), 'drivedash-'));
  t.after(() => fs.rmSync(root, { recursive: true, force: true }));
  const built = join(root, 'built'), payload = join(root, 'payload');
  fs.mkdirSync(built);
  for (const name of ALL) fs.writeFileSync(join(built, name), 'new ' + name);
  fs.writeFileSync(join(built, 'symbols.txt'), `libc.so.3 open\n${APP} ${needs}\n`);
  pack(built, payload);
  const unit = new Unit(join(root, 'unit'));
  fs.writeFileSync(unit.path('/opt/hmi/lib/' + APP), library('draw'));
  const line = {
    local: '127.0.0.1', close() {},
    ask: async (command, { input } = {}) => unit.run(command, input),
    async must(command, options) {
      const { code, out, bad } = await this.ask(command, options);
      if (code) throw new Error(command + ' ' + bad);
      return out;
    },
  };
  const car = await garage({ open: async () => line, restart: async () => { await restart(); unit.restart(); } })
    .connect({ host: '127.0.0.1', port: 22, password: '' }, () => {});
  const home = unit.path(contents.folder);
  return { car, home, line, payload, unit, install: () => car.install(payload, () => {}) };
}

test('copies all its files, and an update keeps what the driver has there', async t => {
  const { car, home, install, unit } = await setup(t);
  assert.equal((await car.state()).installed, false);
  await install();
  assert.deepEqual(fs.readdirSync(home).sort(), [...ALL, 'armed'].sort());
  for (const name of ALL) assert.equal(fs.readFileSync(join(home, name), 'utf8'), 'new ' + name);
  const runs = unit.said.filter(one => one.startsWith('chmod 0755')).join();
  for (const name of contents.programs) assert.ok(runs.includes(`/${name}.tmp'`));
  for (const name of [...contents.kept, ...contents.starts, ...contents.old]) fs.writeFileSync(join(home, name), name);
  assert.equal((await car.state()).flags.disabled, true);
  await install();
  assert.deepEqual(fs.readdirSync(home).sort(), [...ALL, 'armed', ...contents.kept].sort());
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
