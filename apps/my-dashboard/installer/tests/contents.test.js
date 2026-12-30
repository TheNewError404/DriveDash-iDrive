// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the installer's names are those the page and nbt_dash are built with
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const { drawing, entry, files, folder, kept, marks, pageLog, switches } = require('../contents');

const read = name => fs.readFileSync(join(__dirname, '../..', name), 'utf8');

test('folder, log, and every file that is kept', () => {
  const own = read('event_files.h');
  assert.ok(own.includes(`"${folder}"`));
  assert.ok(read('ram_files.h').includes(`"${pageLog}"`));
  assert.deepEqual([...own.matchAll(/DASH_HOME "\/([^"/]+)"/g)].map(found => found[1]).sort(),
    [...kept.filter(name => name !== 'hud-solo.txt'), drawing, ...switches].sort());
});

test('the names that the head-up display program uses', () => {
  const program = read('hud/work.hpp') + read('hud/main.cpp');
  assert.ok(program.includes(`"${folder}/"`));
  for (const name of [...switches, ...marks, 'hud-off', 'hud-solo.txt']) {
    assert.ok(program.includes(`HUD_HOME "${name}"`), name);
  }
});

test('the entry names the files that are copied', () => {
  const named = [...read('page/' + entry).matchAll(/\{pluginDir\}\/([^<]+)</g)].map(found => found[1]);
  assert.equal(named.length, 4);
  for (const name of named) assert.ok(files.includes(name), name);
});
