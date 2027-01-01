// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the best times of Chrono, from the list of numbers that chrono/store.hpp writes; each unit has its own intervals
const SETS = {
  'DriveDash Chrono 1': { units: 'metric', speed: 'km/h', way: 'm', perTenth: 0.1,
    spans: [[0, 100], [0, 200], [60, 100], [80, 120], [100, 200], [60, 0], [80, 0], [100, 0], [130, 0], [200, 0]] },
  'DriveDash Chrono 1 mph': { units: 'us', speed: 'mph', way: 'ft', perTenth: 0.328084,
    spans: [[0, 60], [0, 100], [50, 70], [60, 100], [60, 130], [40, 0], [60, 0], [70, 0], [80, 0], [100, 0]] },
};
const LINE = 53, RUNS = 162;

const setOf = text => SETS[text.split('\n', 1)[0].trim()];

function times(text) {
  const { spans, speed, way, perTenth } = setOf(text) ?? {};
  const numbers = text.split('\n').slice(1).join(' ').trim().split(/\s+/).map(Number);
  const sum = numbers.pop();
  const fits = spans && numbers.length === LINE * spans.length + RUNS;
  if (!fits || numbers.some(Number.isNaN)) throw new Error('These best times cannot be read.');
  // the car's own check, in 32 bits; a copy cut short does not pass it
  if (numbers.reduce((all, value) => (Math.imul(all, 31) + value) >>> 0, 0) % 1e6 !== sum) {
    throw new Error('These best times are damaged.');
  }
  return spans.map(([from, to], at) => {
    const line = numbers.slice(at * LINE, (at + 1) * LINE);
    const stop = to < from;
    const best = line.slice(0, 3).filter(Boolean).map(value => stop ? value * perTenth : value / 100);
    const unit = stop ? way : 's';
    return { name: `${from}–${to} ${speed}`, stop, unit, best, slope: line.slice(3, 3 + best.length) };
  });
}

module.exports = { times, unitsOf: text => setOf(text)?.units };
