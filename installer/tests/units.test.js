// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// metric or US units: the right files on the car, and the drives on the PC
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const { measured } = require('../../apps/my-dashboard/installer/contents');
const { driveTable } = require('../drives/csv');
const { parse, summary } = require('../drives/drive');
const { inUnits } = require('../drives/units');
const { ALL, setup } = require('./setup');

const near = (value, wanted) => assert.ok(Math.abs(value - wanted) <= 0.01, `${value}, not ${wanted}`);

test('the page for the chosen units goes on the car whole, and the other one over it', async t => {
  const { home, install } = await setup(t);
  const there = () => ALL.filter(name => fs.readFileSync(join(home, name), 'utf8') === 'mph ' + name);
  await install('us');
  assert.deepEqual(there(), [...measured].sort());
  await install('metric');
  assert.deepEqual(there(), []);
  await assert.rejects(install('furlongs'), /Unknown units/);
});

test('a drive in US units, and the one of the car as it was', () => {
  const drive = parse('DriveDash drive 1,-,N55\ntime,speed,torque,rpm,boost,ambient,oil,rail\n' +
    '0,100,400,5000,2000,1000,100,200\n');
  const us = inUnits({ ...drive, ...summary(drive) }, 'us');
  const wanted = { speed: 62.14, torque: 295.02, power: 280.84, boost: 14.5, oil: 212, rail: 2900.75, rpm: 5000 };
  for (const [key, value] of Object.entries(wanted)) near(us.values[key][0], value);
  near(us.speed, 62.14);
  near(us.oil, 212);
  assert.ok(Number.isNaN(us.values.coolant[0]));
  assert.equal(drive.values.speed[0], 100);
  assert.match(driveTable(us, 'en-US'), /Speed \(mph\).*Oil \(°F\)/);
  assert.match(driveTable(inUnits(drive, 'metric'), 'en-US'), /Speed \(km\/h\).*Oil \(°C\)/);
});
