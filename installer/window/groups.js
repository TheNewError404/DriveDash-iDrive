// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// which values stand together on the page of the drives, how each is drawn, and the same as a table
/* global clock */
const GROUPS = {
  Drive: [['speed'], ['rpm'], ['pedal', 'brake']],
  Power: [['torque'], ['power'], ['g_along', 'g_side']],
  Turbo: [['boost', 'boost_target'], ['wastegate'], ['intake']],
  Fuel: [['rail', 'rail_target'], ['afr', 'afr_target'], ['ron']],
  Ignition: [['advance'], ['retard'], ['knock']],
  Temperatures: [['oil', 'coolant', 'gearbox'], ['intake'], ['exhaust']],
  Car: [['oil_pressure'], ['battery'], ['slope']],
};
const INKS = ['one', 'two', 'three'];
// what does not start at zero, and the least that a scale spans
const TIGHT = ['afr', 'ron', 'oil', 'intake', 'exhaust', 'battery', 'advance'];
const LEAST = { speed: 50, rpm: 2000, pedal: 100, torque: 100, power: 50, g_along: 0.5, boost: 0.5, wastegate: 100,
  rail: 100, retard: 3, knock: 5, oil_pressure: 3, slope: 4, afr: 4, ron: 6, oil: 40, intake: 20, exhaust: 200,
  battery: 3, advance: 20 };
const TABLE_ROWS = 300, LETTERS = { '-2': 'P', '-1': 'R', 0: 'N' };

const make = (name, className = '', text = '') => {
  const node = document.createElement(name);
  node.className = className;
  node.textContent = text;
  return node;
};

// the lines of one lane, from the values of a drive
function linesOf(keys, { values, columns }) {
  return keys.map((key, at) => ({ key, list: values[key], bar: key === 'brake',
    ink: key.endsWith('_target') ? 'target' : INKS[at], tight: TIGHT.includes(key), 
    least: (LEAST[key] ?? 1) * (columns[key][3] ?? 1) }));
}

function textOf({ columns }, key, value) {
  if (value === undefined || Number.isNaN(value)) return '–';
  if (key === 'brake') return value ? 'on' : 'off';
  if (key === 'gear') return LETTERS[value] ?? String(value);
  const digits = columns[key][2];
  // no minus in front of a zero
  return value.toLocaleString('en-US',
    { minimumFractionDigits: digits, maximumFractionDigits: digits, signDisplay: 'negative' });
}

// the same values as rows, a few hundred of them for the part in view
function tableOf(drive, keys, { time, from, to }) {
  const table = make('table'), step = Math.max(1, Math.ceil((to - from) / TABLE_ROWS));
  const head = table.createTHead().insertRow(), body = table.createTBody();
  for (const key of keys) {
    const [name, unit] = drive.columns[key];
    head.append(make('th', '', unit && key !== 'time' ? `${name}, ${unit}` : name));
  }
  for (let at = from; at <= to; at += step) {
    const row = body.insertRow();
    for (const key of keys) {
      row.append(make('td', '', key === 'time' ? clock(time[at]) : textOf(drive, key, drive.values[key][at])));
    }
  }
  return table;
}
