// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// tables for a spreadsheet: names and units on top, and the PC's own signs between the numbers
const { COLUMNS } = require('./columns');

const GEARS = ['P', 'R', 'N'];

// where a comma marks the decimals, a semicolon parts the cells
function signs(locale) {
  const parts = new Intl.NumberFormat(locale).formatToParts(1.5);
  return parts.find(part => part.type === 'decimal').value === ',' ? [',', ';'] : ['.', ','];
}

// a cell is a text, or a number with its decimals
function table(rows, locale) {
  const [mark, between] = signs(locale);
  const cell = value => {
    if (typeof value === 'string') return value;
    return Number.isNaN(value[0]) ? '' : value[0].toFixed(value[1]).replace('.', mark);
  };
  // the first letter tells Excel that the text is UTF-8
  return '\ufeff' + rows.map(row => row.map(cell).join(between) + '\r\n').join('');
}

// only the columns with something in them
function driveTable({ values, columns = COLUMNS }, locale) {
  const keys = Object.keys(columns).filter(key => values[key].some(value => !Number.isNaN(value)));
  const title = key => columns[key][0] + (columns[key][1] && ` (${columns[key][1]})`);
  const cell = (key, at) => {
    const value = values[key][at];
    return key === 'gear' && value < 1 ? GEARS[value + 2] : [value, columns[key][2]];
  };
  return table([keys.map(title), ...Array.from(values.time, (_, at) => keys.map(key => cell(key, at)))], locale);
}

function timesTable(lines, locale) {
  const rows = lines.map(({ name, unit, stop, best }) =>
    [name, unit, ...[0, 1, 2].map(at => [best[at] ?? NaN, stop ? 1 : 2])]);
  return table([['Interval', 'Unit', 'Best', 'Second', 'Third'], ...rows], locale);
}

module.exports = { driveTable, timesTable };
