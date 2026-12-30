// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a drive as the car wrote it, turned into one list of numbers for each value
const { ALARM, COLUMNS, complete, fromCar } = require('./columns');

const HEAD = /^DriveDash drive 1,([^,]*),([^,]*)$/;
const KEYS = Object.keys(COLUMNS);

// R, N and P stand below the first gear
const GEARS = { P: -2, R: -1, N: 0 };
const number = text => text === '' || text === '-' ? NaN : GEARS[text] ?? Number(text);

function head(text) {
  const [, date, engine] = HEAD.exec(text.slice(0, 200).split('\n')[0].trimEnd()) ?? [];
  if (date === undefined) throw new Error('This is not a drive of DriveDash.');
  return { date: date === '-' ? null : date, engine: engine.trim() };
}

const empty = count => Object.fromEntries(KEYS.map(key => [key, new Float32Array(count).fill(NaN)]));

// a row cut short by the end of the file is left out
function parse(text) {
  const { date, engine } = head(text);
  const lines = text.split('\n');
  const names = lines[1].split(',');
  const rows = lines.slice(2).map(line => line.split(',')).filter(row => row.length === names.length);
  const values = empty(rows.length);
  rows.forEach((cells, at) => {
    const row = Object.fromEntries(names.map((name, i) => [name, number(cells[i])]));
    for (const key of KEYS) values[key][at] = fromCar(key, row);
    complete(values, at);
  });
  return { title: date, engine, values };
}

// the register of alarms: each entry is a short drive around the moment it began
function alarms(text) {
  return text.split(/\n(?=\d{4}-\d\d-\d\d \d\d:\d\d:\d\d |clock not set )/).flatMap(entry => {
    const [title, heading, ...lines] = entry.trim().split('\n');
    if (heading?.trim().split(/\s+/).length !== ALARM.length) return [];
    const [, date, cause] = /^([\d-]+ [\d:]+|clock not set)\s+(.*)$/.exec(title) ?? [];
    const rows = lines.map(line => line.trim().split(/\s+/)).filter(row => row.length >= ALARM.length);
    if (!cause || !rows.length) return [];
    const values = empty(rows.length);
    rows.forEach((cells, at) => {
      ALARM.forEach((key, i) => { values[key][at] = number(cells[i]); });
      complete(values, at);
    });
    return [{ title: date.startsWith('clock') ? null : date, cause, engine: '', values }];
  });
}

const highest = list => list.reduce((most, value) => value > most || Number.isNaN(most) ? value : most, NaN);

function summary({ values }) {
  const { time, speed, boost, power, oil } = values;
  let km = 0;
  for (let i = 1; i < time.length; ++i) {
    const step = time[i] - time[i - 1];
    // the engine was off in between, or the speed was missing
    if (step > 0 && step <= 5 && speed[i] >= 0) km += speed[i] * step / 3600;
  }
  const seconds = time.length ? time[time.length - 1] - time[0] : 0;
  return { seconds, km, speed: highest(speed), boost: highest(boost), power: highest(power), oil: highest(oil) };
}

module.exports = { alarms, head, parse, summary };
