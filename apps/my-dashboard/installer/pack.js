// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// collect the built files for the installer, with a list of their sums and of what they need from iDrive
// usage: node apps/my-dashboard/installer/pack.js
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const { join, resolve } = require('node:path');
const { entry, files } = require('./contents');

const LIST = 'files.json';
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

function pack(from, to) {
  const sums = {};
  fs.rmSync(to, { recursive: true, force: true });
  fs.mkdirSync(to, { recursive: true });
  for (const name of [...files, entry]) {
    const data = fs.readFileSync(join(from, name));
    if (!data.length) throw new Error(name + ' is empty');
    sums[name] = sum(data);
    fs.writeFileSync(join(to, name), data);
  }
  const list = { files: sums, needs: needs(fs.readFileSync(join(from, 'symbols.txt'), 'utf8')) };
  fs.writeFileSync(join(to, LIST), JSON.stringify(list, null, 1) + '\n');
}

// the packed files again, refused when one is missing or not the one that was built
function unpack(folder) {
  const list = JSON.parse(fs.readFileSync(join(folder, LIST), 'utf8'));
  const data = {};
  for (const name of [...files, entry]) {
    data[name] = fs.readFileSync(join(folder, name));
    if (sum(data[name]) === list.files[name]) continue;
    throw new Error(`${name} in this installer is damaged. Download it again.`);
  }
  return { data, needs: list.needs };
}

if (require.main === module) {
  const build = resolve(__dirname, '../../../build');
  const to = join(build, 'payload/my-dashboard');
  pack(join(build, 'my-dashboard/page/payload'), to);
  console.log('Packed in ' + to);
}

module.exports = { pack, unpack };
