// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the drives on their way from the car to the PC, and as a table
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { runInNewContext } = require('node:vm');
const { driveTable, timesTable } = require('../drives/csv');
const { alarms, parse, summary } = require('../drives/drive');
const { Shelf } = require('../drives/shelf');
const { times } = require('../drives/times');
const { inUnits } = require('../drives/units');
const example = require('./example');
const { setup } = require('./setup');

function shelf(t) {
  const root = fs.mkdtempSync(join(tmpdir(), 'drivedash-shelf-'));
  t.after(() => fs.rmSync(root, { recursive: true, force: true }));
  return new Shelf(join(root, 'DriveDash'));
}

const near = (value, wanted, by) => assert.ok(Math.abs(value - wanted) <= by, `${value}, not ${wanted}`);

test('a drive in the units that people use, with gaps where the car had nothing', () => {
  const names = 'time,rpm,gear,speed,torque,boost,boost_target,ambient,lambda,fuel,battery,retard_1,retard_5';
  const text = `DriveDash drive 1,-,N20         \n${names}\n` +
    '0,2400,3,87,300,1950,2004,1004,850,256,14120,0,25\n5,2500,N,-1,,,,,,,,,\n10,2600,4,9';
  const { title, engine, values } = parse(text);
  assert.deepEqual([title, engine, values.time.length], [null, 'N20', 2]);
  const first = Object.fromEntries(Object.entries(values).map(([key, list]) => [key, list[0]]));
  for (const [key, wanted] of Object.entries({ boost: 0.946, boost_target: 1, afr: 12.495, ron: 91, battery: 14.12,
    power: 102.51, retard: 2.5, gear: 3 })) near(first[key], wanted, 0.01);
  for (const key of ['speed', 'boost', 'retard', 'power']) assert.ok(Number.isNaN(values[key][1]), key);
  assert.equal(values.gear[1], 0);
  assert.throws(() => parse('something else'), /not a drive/);
});

test('the way of a drive leaves out the time in which the engine was off', () => {
  const text = 'DriveDash drive 1,2026-06-14 09:12:40,N55\ntime,speed\n0,72\n10,72\n20,72\n3020,72\n3030,72\n';
  const { seconds, km } = summary(parse(text));
  assert.equal(seconds, 303);
  near(km, 0.06, 0.001);
});

test('an alarm of the register opens like a drive', () => {
  const [alarm, ...more] = alarms(example.alarm());
  assert.deepEqual([alarm.cause, alarm.title, more.length], ['COLD ENGINE', '2026-06-14 09:13:58', 0]);
  assert.equal(alarm.values.time[0], -10);
  assert.equal(alarm.values.slope.length, 30);
  near(alarm.values.boost[29], 0.8, 0.001);
});

test('best times: seconds for a pull, metres for a stop, and nothing from a damaged file', () => {
  const list = times(example.times());
  assert.deepEqual([list[0].name, list[0].best], ['0–100 km/h', [4.71, 4.78, 4.86]]);
  assert.deepEqual([list[7].name, list[7].unit], ['100–0 km/h', 'm']);
  near(list[7].best[0], 36.2, 0.001);
  assert.throws(() => times(example.times().replace('471', '371')), /damaged/);
});

test('the clock of the charts counts also down to an alarm', () => {
  const page = {};
  runInNewContext(fs.readFileSync(join(__dirname, '../window/plot.js'), 'utf8'), page);
  const texts = { '-1:10': -70, '-0:10': -10, '0:00': -0.4, '1:05': 65, '1:02:05': 3725 };
  for (const [text, seconds] of Object.entries(texts)) assert.equal(page.clock(seconds), text);
});

test('a table for the spreadsheet of each country', () => {
  const drive = parse('DriveDash drive 1,-,N55\ntime,gear,battery\n0,P,14120\n5,1,\n');
  assert.equal(driveTable(drive, 'en-US'), '\ufeffTime (s),Gear,Battery (V)\r\n0.0,P,14.1\r\n0.5,1,\r\n');
  assert.equal(driveTable(drive, 'it-IT'), '\ufeffTime (s);Gear;Battery (V)\r\n0,0;P;14,1\r\n0,5;1;\r\n');
  assert.match(timesTable(times(example.times()), 'de-DE'), /100–0 km\/h;m;36,2;36,8;\r\n/);
});

test('best times in miles have their own intervals, feet and a file of their own', t => {
  const text = example.times('DriveDash Chrono 1 mph'), list = times(text);
  assert.deepEqual([list[0].name, list[0].unit, list[0].best[0]], ['0–60 mph', 's', 4.71]);
  assert.deepEqual([list[7].name, list[7].unit], ['70–0 mph', 'ft']);
  near(list[7].best[0], 118.77, 0.01);
  const kept = shelf(t);
  kept.keepTimes(text);
  kept.keepTimes(example.times());
  assert.deepEqual(kept.list().times.map(({ name }) => name).slice(3, 5), ['100–0 km/h', '0–60 mph']);
});

test('the PC keeps every drive once and every alarm for good', t => {
  const kept = shelf(t);
  assert.deepEqual(kept.list(), { drives: [], times: [], alarms: [] });
  const drive = example.drive();
  kept.keep(drive.slice(0, 40000));
  kept.keep(drive);
  kept.keepAlarms(example.alarm());
  kept.keepAlarms(example.alarm().replace('09:13:58', '10:00:00'));
  kept.keepAlarms(example.alarm());
  fs.writeFileSync(join(kept.folder, 'mine.csv'), 'a,b\n1,2\n');
  const { drives, alarms: all } = kept.list();
  assert.deepEqual(drives.map(({ name, engine }) => [name, engine]), [['2026-06-14 09-12-40.csv', 'N55']]);
  assert.deepEqual(all.map(({ title }) => title), ['2026-06-14 10:00:00', '2026-06-14 09:13:58']);
  assert.ok(kept.open(drives[0].name).km > 20);
  assert.equal(kept.open(1).cause, 'COLD ENGINE');
  assert.throws(() => kept.open('../secret.csv'), /not there/);
});

test('copies all that the car has; a file that cannot be used does not stop the others', async t => {
  const { car, home, install, unit } = await setup(t);
  const kept = shelf(t);
  await install();
  const files = { 'drive-0.csv': example.drive(), 'drive-3.csv': 'cut',
    'events.txt': example.alarm(), 'chrono.txt': example.times() };
  for (const [name, text] of Object.entries(files)) fs.writeFileSync(join(home, name), text);
  unit.said.length = 0;
  await car.drives(kept, () => {});
  const { drives, times: best, alarms: all } = kept.list();
  assert.deepEqual([drives.length, best.length, all.length], [1, 4, 1]);
  assert.ok(unit.said.every(command => /^(cat|ls -a|test -e) /.test(command)), 'only reads');
});
