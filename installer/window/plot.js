// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// lines over time, one above the other, with one cursor and one zoom for all of them
const SVG = 'http://www.w3.org/2000/svg';
const LEFT = 58, TOP = 10, GAP_S = 5;
const TIME_STEPS = [1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 900, 1800, 3600];

function shape(name, attributes, text = '') {
  const node = document.createElementNS(SVG, name);
  for (const [key, value] of Object.entries(attributes)) node.setAttribute(key, value);
  node.textContent = text;
  return node;
}

// the seconds before an alarm have a minus
function clock(seconds) {
  const whole = Math.abs(Math.round(seconds)), sign = Math.round(seconds) < 0 ? '-' : '';
  const two = number => String(number).padStart(2, '0');
  const hours = Math.floor(whole / 3600), minutes = Math.floor(whole / 60) % 60;
  return sign + (hours ? `${hours}:${two(minutes)}:` : `${minutes}:`) + two(whole % 60);
}

// round numbers from low to high, about four of them
function ticks(low, high) {
  const rough = (high - low) / 3, size = 10 ** Math.floor(Math.log10(rough));
  const step = size * ([1, 2, 2.5, 5, 10].find(times => size * times >= rough * 0.999) ?? 10);
  const first = Math.ceil(low / step - 1e-9), last = Math.floor(high / step + 1e-9);
  return Array.from({ length: last - first + 1 }, (_, i) => Number(((first + i) * step).toPrecision(12)));
}

// the first row at or after a time
function place(time, seconds) {
  let low = 0, high = time.length;
  while (low < high) {
    const middle = (low + high) >> 1;
    if (time[middle] < seconds) low = middle + 1; else high = middle;
  }
  return low;
}

class Lane {
  constructor(host, lines, high) {
    Object.assign(this, { lines, high });
    this.svg = host.appendChild(shape('svg', { 'aria-hidden': 'true' }));
  }

  // zero is on the scale of what starts there; the others fill the height
  scale(from, to) {
    let low = Infinity, high = -Infinity;
    for (const { list, bar } of this.lines) {
      if (bar) continue;
      for (let i = from; i <= to; ++i) {
        if (list[i] < low) low = list[i];
        if (list[i] > high) high = list[i];
      }
    }
    const { tight, least } = this.lines[0];
    if (low > high) [low, high] = [0, least];
    if (!tight) [low, high] = [Math.min(0, low), Math.max(high, least)];
    // a change of one degree is not a mountain
    const missing = Math.max(0, least - (high - low)) / 2, room = (high - low + 2 * missing) * 0.08;
    return [low < 0 || tight ? low - missing - room : low, high + missing + room];
  }

  draw({ time, from, to, start, end }) {
    const width = this.svg.clientWidth, height = this.svg.clientHeight;
    const [low, high] = this.scale(from, to);
    const x = seconds => LEFT + (seconds - start) / (end - start) * (width - LEFT);
    const y = value => height - 1 - (value - low) / (high - low) * (height - 1 - TOP);
    const nodes = ticks(low, high).flatMap(value => [
      shape('line', { x1: LEFT, x2: width, y1: y(value), y2: y(value), class: 'grid' }),
      shape('text', { x: LEFT - 10, y: y(value) + 4, class: 'tick' }, value.toLocaleString('en-US')),
    ]);
    for (const { list, ink, bar } of [...this.lines].reverse()) {
      const d = bar ? this.blocks(list, time, from, to, x, height) : this.path(list, time, from, to, x, y);
      nodes.push(shape('path', { d, class: (bar ? 'block ' : 'line ') + ink }));
    }
    this.svg.replaceChildren(...nodes);
  }

  // every column of pixels keeps its lowest and its highest value, so no peak is lost
  path(list, time, from, to, x, y) {
    let d = '', column = null, before = -Infinity;
    const flush = () => {
      if (!column) return;
      const points = column.low === column.high ? [column.last] : [column.first, column.low, column.high, column.last];
      for (const value of points) d += `L${column.at} ${y(value).toFixed(1)}`;
    };
    for (let i = from; i <= to; ++i) {
      const value = list[i], at = Math.round(x(time[i]) * 2) / 2;
      const broken = Number.isNaN(value) || time[i] - before > GAP_S;
      if (broken) { flush(); column = null; }
      if (Number.isNaN(value)) continue;
      before = time[i];
      if (column?.at === at) {
        column.low = Math.min(column.low, value);
        column.high = Math.max(column.high, value);
        column.last = value;
        continue;
      }
      flush();
      if (broken) d += `M${at} ${y(value).toFixed(1)}`;
      column = { at, first: value, low: value, high: value, last: value };
    }
    flush();
    return d;
  }

  // on or off, as blocks along the bottom
  blocks(list, time, from, to, x, height) {
    let d = '';
    for (let i = from; i < to; ++i) {
      if (list[i] !== 1 || time[i + 1] - time[i] > GAP_S) continue;
      const left = x(time[i]).toFixed(1), right = (x(time[i + 1]) + 0.5).toFixed(1);
      d += `M${left} ${height - 6}H${right}V${height}H${left}Z`;
    }
    return d;
  }
}

// the times under the lanes
function drawTimes(svg, { start, end }) {
  const width = svg.clientWidth;
  const step = TIME_STEPS.find(size => (end - start) / size <= width / 110) ?? 7200;
  const nodes = [];
  for (let at = Math.ceil(start / step) * step; at <= end; at += step) {
    const x = LEFT + (at - start) / (end - start) * (width - LEFT);
    const anchor = x > width - 24 ? 'end' : x < LEFT + 20 ? 'start' : 'middle';
    nodes.push(shape('text', { x, y: 18, 'text-anchor': anchor }, clock(at)));
  }
  svg.replaceChildren(...nodes);
}
