// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// invented data in the form that DriveDash writes on the car: a drive, an alarm and the best times
// usage: node installer/tests/example.js FOLDER
const fs = require('node:fs');
const { join, resolve } = require('node:path');

const COLUMNS = [...fs.readFileSync(resolve(__dirname, '../../apps/my-dashboard/drive_files.h'), 'utf8')
  .split('DRIVE_COLUMNS')[1].split('// a file')[0].matchAll(/"([^"]*)"/g)].map(found => found[1]).join('').split(',');
// minutes, and the speed to reach by then: town, a country road with some full throttle, a motorway, town again
const ROUTE = [[0.4, 0], [0.9, 48], [1.6, 52], [2, 0], [2.4, 0], [2.9, 50], [4, 62], [4.5, 90], [6, 84], [6.4, 60],
  [6.62, 128], [7.4, 92], [8.6, 88], [9, 55], [9.17, 112], [10, 90], [11, 122], [15, 128], [15.6, 96], [15.8, 130],
  [18.4, 124], [19, 60], [20, 50], [20.4, 0], [20.9, 0], [21.4, 45], [22.4, 30], [22.8, 0], [23.2, 0]];
const RATIOS = [4.714, 3.143, 2.106, 1.667, 1.285, 1, 0.839, 0.667];
const STEP = 0.5, FINAL = 2.813, WHEEL = 2.0;

// the same numbers every time
function dice(seed) {
  return () => {
    seed = Math.imul(seed ^ seed >>> 15, seed | 1) + 0x6D2B79F5 | 0;
    return ((seed ^ seed >>> 14) >>> 0) / 2 ** 32 - 0.5;
  };
}

// smooth between two points of the route
function wanted(minutes) {
  const next = ROUTE.findIndex(([at]) => at > minutes);
  if (next < 1) return next ? 0 : ROUTE[0][1];
  const [[from, slow], [to, fast]] = [ROUTE[next - 1], ROUTE[next]];
  const part = (minutes - from) / (to - from);
  return slow + (fast - slow) * part * part * (3 - 2 * part);
}

const bend = t => Math.sin(t / 7) * Math.sin(t / 23) * Math.sin(t / 61 + 1) + Math.sin(t / 11.3) * 0.25;
const near = (value, target, part) => value + (target - value) * part;
const shift = (gear, rpm, full) => rpm > (full ? 6600 : 2300) && gear < 8 ? gear + 1 :
  rpm < (full ? 3600 : 1250) && gear > 1 ? gear - 1 : gear;

function rows(random) {
  const warm = { coolant: 24, oil: 21, gearbox: 19, intake: 14, exhaust: 90 }, list = [];
  let speed = 0, gear = 1, boost = 0, asked = 0;
  for (let t = 0; t < ROUTE.at(-1)[0] * 60; t += STEP) {
    const before = speed;
    speed = Math.max(0, wanted(t / 60) + (wanted(t / 60) > 5 ? Math.sin(t / 19) * 1.8 + Math.sin(t / 5.3) * 0.5 : 0));
    const along = (speed - before) / 3.6 / STEP / 9.81, full = along > 0.17;
    const turns = g => speed / 3.6 / WHEEL * RATIOS[g - 1] * FINAL * 60;
    for (let i = 0; i < 3; ++i) gear = shift(gear, turns(gear), full);
    const rpm = Math.max(690 + random() * 24, turns(gear));
    const force = 1650 * 9.81 * along + 160 + 0.42 * (speed / 3.6) ** 2;
    const needed = force * WHEEL / 6.283 / RATIOS[gear - 1] / FINAL * 1.1;
    const torque = Math.max(-28, Math.min(410, full ? 398 + random() * 12 : needed));
    const load = Math.max(0, torque / 400);
    asked = near(asked, full ? 0.94 : Math.max(0, load - 0.45) * 1.1, 0.8);
    boost = near(boost, asked, 0.55);
    const heat = load * rpm / 3000;
    warm.coolant = near(warm.coolant, 92 - heat * 6 + Math.sin(t / 40) * 4, 0.0035);
    warm.oil = near(warm.oil, 97 + heat * 9, 0.0022);
    warm.gearbox = near(warm.gearbox, 84 + heat * 5, 0.0013);
    warm.intake = near(warm.intake, 17 + 14 * boost + (speed < 5 ? 14 : 0), 0.02);
    warm.exhaust = near(warm.exhaust, 430 + heat * 330, 0.025);
    list.push({ t, speed, gear, rpm, along, torque, load, asked, boost, full, ...warm });
  }
  return list;
}

function drive() {
  const random = dice(7), whole = value => String(Math.round(value));
  const lines = rows(random).map(r => {
    const retard = place => whole(r.full ? Math.max(0, (random() + 0.2) * 40) * (place === 4 ? 1 : 0.4) : 0);
    const row = {
      time: whole(r.t * 10), rpm: whole(r.rpm), gear: r.t < 20 ? 'P' : String(r.gear), speed: whole(r.speed - 0.5),
      pedal: whole(r.full ? 100 : Math.max(0, r.load * 62 + 1.5)), brake: r.along < -0.05 || r.speed < 1 ? '1' : '0',
      g_side: whole(bend(r.t) * r.speed * 1.5 + random() * 20), g_along: whole(r.along * 1000),
      torque: whole(r.torque), coolant: whole(r.coolant), oil: whole(r.oil), gearbox: whole(r.gearbox),
      intake: whole(r.intake), exhaust: whole(r.exhaust), ambient: '1004',
      boost: whole(1004 + r.boost * 1000), boost_target: whole(1004 + r.asked * 1000), wastegate: whole(r.boost * 24),
      oil_pressure: whole(1004 + 1400 + r.rpm * 0.52 + (90 - r.oil) * 9),
      rail: whole(50 + r.load * 140 + random() * 4), rail_target: whole(50 + r.load * 140),
      lambda: whole(r.full ? 850 + random() * 14 : 1000 + random() * 30), lambda_target: r.full ? '850' : '1000',
      advance: whole(r.full ? 118 + random() * 30 : 250 - r.load * 90), fuel: '10', knock: '0',
      battery: whole(14250 + random() * 160), slope: whole(Math.sin(r.t / 90) * 28),
      ...Object.fromEntries([1, 2, 3, 4, 5, 6].map(n => [`retard_${n}`, retard(n - 1)])),
    };
    return COLUMNS.map(name => row[name]).join(',');
  });
  return `DriveDash drive 1,2026-06-14 09:12:40,N55         \n${COLUMNS.join(',')}\n${lines.join('\n')}\n`;
}

function alarm() {
  const names = 's km/h rpm gear gas% brake Nm boost target wg% afr target rail target oil_p oil_t coolant atf iat ' +
    'egt timing corr1 corr2 corr3 corr4 corr5 corr6 ron volts knocks g_side g_long slope%';
  const lines = Array.from({ length: 30 }, (_, i) => {
    const s = i / 2 - 10, push = Math.max(0, Math.min(1, (s + 4) / 3)), rpm = 1450 + push * 900;
    return [s.toFixed(1), Math.round(52 + push * 22), Math.round(rpm), 4, Math.round(12 + push * 80), 0,
      Math.round(70 + push * 300), (push * 0.8).toFixed(2), (push * 0.85).toFixed(2), Math.round(push * 20),
      '14.6', '14.7',
      Math.round(60 + push * 110), Math.round(60 + push * 112), '3.10', 48 + (i >> 3), 71, 44, 21, 540, '14.2',
      '0.0', '0.0', '0.0', '0.0', '0.0', '0.0', 98, '14.2', 0, '0.02', (push * 0.28).toFixed(2), '0.8'].join('  ') +
      (i === 20 ? '  < COLD ENGINE' : '');
  });
  return `\n2026-06-14 09:13:58  COLD ENGINE\n  ${names}\n  ${lines.join('\n  ')}\n`;
}

// best times of a few intervals; the other numbers of the file stay at zero
function times(title = 'DriveDash Chrono 1') {
  const numbers = Array(53 * 10 + 162).fill(0);
  [[0, 471, 478, 486], [2, 253, 260, 0], [3, 312, 319, 335], [7, 362, 368, 0]].forEach(([line, ...best]) =>
    best.forEach((value, i) => { numbers[line * 53 + i] = value; }));
  const sum = numbers.reduce((all, value) => (Math.imul(all, 31) + value) >>> 0, 0) % 1e6;
  return `${title}\n${[...numbers, sum].join(' ')}\n`;
}

if (require.main === module) {
  const folder = resolve(process.argv[2]);
  fs.mkdirSync(folder, { recursive: true });
  fs.writeFileSync(join(folder, 'drive-0.csv'), drive());
  fs.writeFileSync(join(folder, 'events.txt'), alarm());
  fs.writeFileSync(join(folder, 'chrono.txt'), times());
}

module.exports = { alarm, drive, times };
