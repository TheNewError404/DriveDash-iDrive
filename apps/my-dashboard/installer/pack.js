// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// collect the files built for both units for the installer, with a list of their sums and of what they need from iDrive
// usage: node apps/my-dashboard/installer/pack.js
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const { join, resolve } = require('node:path');
const { entry, files, measured, units } = require('./contents');

const LIST = 'files.json';
// where a file is among the packed ones
const place = (name, unit) => unit === 'us' && measured.includes(name) ? 'us/' + name : name;
const sum = data => createHash('sha256').update(data).digest('hex');

// symbols.txt has a library and one of its symbols on every line
function needs(text) {
  const found = {};
  for (const line of text.trim().split(/\r?\n/)) {
    const [library, symbol] = line.split(' ');
    if (library.endsWith('Framework.A.so')) (found[library] ??= []).push(symbol);
  }
  return found;
}

// from: the folder that was built for each unit
function pack(from, to) {
  const sums = {};
  fs.rmSync(to, { recursive: true, force: true });
  fs.mkdirSync(join(to, 'us'), { recursive: true });
  const all = [...files, entry].map(name => ['metric', name]);
  for (const [unit, name] of [...all, ...measured.map(name => ['us', name])]) {
    const data = fs.readFileSync(join(from[unit], name));
    if (!data.length) throw new Error(name + ' is empty');
    sums[place(name, unit)] = sum(data);
    fs.writeFileSync(join(to, place(name, unit)), data);
  }
  const symbols = unit => needs(fs.readFileSync(join(from[unit], 'symbols.txt'), 'utf8'));
  const list = { files: sums, needs: Object.fromEntries(units.map(unit => [unit, symbols(unit)])) };
  fs.writeFileSync(join(to, LIST), JSON.stringify(list, null, 1) + '\n');
}

// the packed files again, refused when one is missing or not the one that was built
function unpack(folder, unit = 'metric') {
  if (!units.includes(unit)) throw new Error('Unknown units.');
  const list = JSON.parse(fs.readFileSync(join(folder, LIST), 'utf8'));
  const data = {};
  for (const name of [...files, entry]) {
    data[name] = fs.readFileSync(join(folder, place(name, unit)));
    if (sum(data[name]) === list.files[place(name, unit)]) continue;
    throw new Error(`${name} in this installer is damaged. Download it again.`);
  }
  return { data, needs: list.needs[unit] };
}

if (require.main === module) {
  const build = resolve(__dirname, '../../../build');
  const to = join(build, 'payload/my-dashboard');
  const made = name => join(build, 'my-dashboard', name, 'payload');
  pack({ metric: made('page'), us: made('page-us') }, to);
  console.log('Packed in ' + to);
}

module.exports = { pack, unpack };
