// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a car made of a folder on this PC, with the installer connected to it
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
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
  const from = Object.fromEntries(contents.units.map(units => [units, join(built, units)]));
  for (const [units, folder] of Object.entries(from)) {
    fs.mkdirSync(folder);
    for (const name of ALL) fs.writeFileSync(join(folder, name), (units === 'us' ? 'mph ' : 'new ') + name);
    fs.writeFileSync(join(folder, 'symbols.txt'), `libc.so.3 open\n${APP} ${needs}\n`);
  }
  pack(from, payload);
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
  return { car, home, line, payload, unit, install: units => car.install(payload, () => {}, units) };
}

module.exports = { ALL, setup };
