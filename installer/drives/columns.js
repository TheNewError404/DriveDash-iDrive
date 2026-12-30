// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the values of a drive: their names and units for people, and how the car's own numbers become them

const cylinders = [1, 2, 3, 4, 5, 6];
const LEAN = 29.9;

// key: name, unit, decimals
const COLUMNS = {
  time: ['Time', 's', 1], speed: ['Speed', 'km/h', 0], rpm: ['Engine speed', 'rpm', 0], gear: ['Gear', '', 0],
  pedal: ['Accelerator', '%', 0], brake: ['Brake', '', 0], torque: ['Torque', 'Nm', 0], power: ['Power', 'hp', 0],
  boost: ['Boost', 'bar', 2], boost_target: ['Boost target', 'bar', 2], wastegate: ['Wastegate', '%', 0],
  afr: ['Air to fuel ratio', '', 1], afr_target: ['Air to fuel target', '', 1],
  rail: ['Rail pressure', 'bar', 0], rail_target: ['Rail target', 'bar', 0], ron: ['Fuel quality', 'RON', 0],
  advance: ['Ignition advance', '°', 1],
  ...Object.fromEntries(cylinders.map(n => [`retard_${n}`, [`Retard cylinder ${n}`, '°', 1]])),
  retard: ['Largest retard', '°', 1], knock: ['Knock events', '', 0],
  oil: ['Oil', '°C', 0], oil_pressure: ['Oil pressure', 'bar', 2],
  coolant: ['Coolant', '°C', 0], gearbox: ['Gearbox oil', '°C', 0], intake: ['Intake air', '°C', 0],
  exhaust: ['Exhaust', '°C', 0], battery: ['Battery', 'V', 1], ambient: ['Air pressure', 'mbar', 0],
  g_along: ['Acceleration', 'g', 2], g_side: ['Cornering', 'g', 2], slope: ['Slope', '%', 1],
};

const above = (absolute, ambient) => Math.max(0, absolute - ambient) / 1000;
const ratio = lambda => Math.min(LEAN, lambda * 0.0147);

// from the numbers of a row as the car wrote it, NaN for a missing one
const MADE = {
  time: r => r.time / 10, speed: r => r.speed < 0 ? NaN : r.speed,
  boost: r => above(r.boost, r.ambient), boost_target: r => above(r.boost_target, r.ambient),
  oil_pressure: r => above(r.oil_pressure, r.ambient),
  afr: r => ratio(r.lambda), afr_target: r => ratio(r.lambda_target),
  ron: r => 98 - r.fuel * 7 / 256, advance: r => r.advance / 10,
  battery: r => r.battery / 1000, slope: r => r.slope / 10,
  g_along: r => r.g_along / 1000, g_side: r => r.g_side / 1000,
  ...Object.fromEntries(cylinders.map(n => [`retard_${n}`, r => r[`retard_${n}`] / 10])),
};

const fromCar = (key, row) => (MADE[key] ?? (r => r[key]))(row);

// what follows from the others in the same row; metric horsepower, as on the dashboard
function complete(values, at) {
  values.power[at] = values.torque[at] * values.rpm[at] / 7024;
  const retards = cylinders.map(n => values[`retard_${n}`][at]).filter(value => !Number.isNaN(value));
  if (retards.length) values.retard[at] = Math.max(...retards);
}

// the order of the alarm tables, which have their units already
const ALARM = ['time', 'speed', 'rpm', 'gear', 'pedal', 'brake', 'torque', 'boost', 'boost_target', 'wastegate',
  'afr', 'afr_target', 'rail', 'rail_target', 'oil_pressure', 'oil', 'coolant', 'gearbox', 'intake', 'exhaust',
  'advance', ...cylinders.map(n => `retard_${n}`), 'ron', 'battery', 'knock', 'g_side', 'g_along', 'slope'];

module.exports = { ALARM, COLUMNS, complete, fromCar };
