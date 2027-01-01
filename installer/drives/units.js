// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a drive in the units that the user has chosen; the files keep the metric ones of the car
const { COLUMNS } = require('./columns');

// unit, how many of it make one metric unit, its decimals, and where it stands at zero
const PSI = ['psi', 14.50377, 1, 0], WHOLE_PSI = ['psi', 14.50377, 0, 0], FAHRENHEIT = ['°F', 1.8, 0, 32];
const US = {
  speed: ['mph', 1 / 1.609344, 0, 0], torque: ['lb-ft', 0.737562, 0, 0], power: ['hp', 0.98632, 0, 0],
  boost: PSI, boost_target: PSI, oil_pressure: PSI, rail: WHOLE_PSI, rail_target: WHOLE_PSI,
  ambient: ['psi', 0.01450377, 2, 0],
  oil: FAHRENHEIT, coolant: FAHRENHEIT, gearbox: FAHRENHEIT, intake: FAHRENHEIT, exhaust: FAHRENHEIT,
};

// a fourth entry says by how much the charts stretch their smallest scale
const COLUMNS_US = Object.fromEntries(Object.entries(COLUMNS).map(([key, [name, ...rest]]) => {
  const [unit, factor, digits] = US[key] ?? [rest[0], 1, rest[1]];
  return [key, [name, unit, digits, factor]];
}));

const turned = (key, value) => key in US ? value * US[key][1] + US[key][3] : value;

// with the values also the highest ones, which have the same names
function inUnits(drive, units) {
  if (units !== 'us') return { ...drive, columns: COLUMNS };
  const values = Object.fromEntries(Object.entries(drive.values).map(([key, list]) =>
    [key, key in US ? list.map(value => turned(key, value)) : list]));
  const highest = ['speed', 'boost', 'power', 'oil'].filter(key => key in drive);
  const turnedOnes = Object.fromEntries(highest.map(key => [key, turned(key, drive[key])]));
  return { ...drive, ...turnedOnes, values, columns: COLUMNS_US };
}

module.exports = { inUnits };
