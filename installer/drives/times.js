// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the best times of Chrono, from the list of numbers that chrono/store.hpp writes
const SPANS = [[0, 100], [0, 200], [60, 100], [80, 120], [100, 200], [60, 0], [80, 0], [100, 0], [130, 0], [200, 0]];
const LINE = 53, RUNS = 162;

function times(text) {
  const [title, ...lines] = text.split('\n');
  const numbers = lines.join(' ').trim().split(/\s+/).map(Number);
  const sum = numbers.pop();
  const fits = title.trim() === 'DriveDash Chrono 1' && numbers.length === LINE * SPANS.length + RUNS;
  if (!fits || numbers.some(Number.isNaN)) throw new Error('These best times cannot be read.');
  // the car's own check, in 32 bits; a copy cut short does not pass it
  if (numbers.reduce((all, value) => (Math.imul(all, 31) + value) >>> 0, 0) % 1e6 !== sum) {
    throw new Error('These best times are damaged.');
  }
  return SPANS.map(([from, to], at) => {
    const line = numbers.slice(at * LINE, (at + 1) * LINE);
    const stop = to < from;
    const best = line.slice(0, 3).filter(Boolean).map(value => value / (stop ? 10 : 100));
    return { name: `${from}–${to} km/h`, stop, unit: stop ? 'm' : 's', best, slope: line.slice(3, 3 + best.length) };
  });
}

module.exports = { times };
