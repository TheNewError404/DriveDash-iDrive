// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one drive on the screen: which values stand together, the cursor, the zoom and the same values as a table
/* global GROUPS, LEFT, Lane, clock, drawTimes, linesOf, make, place, tableOf, textOf */
// NaN when nothing came
function highest(list, from, to) {
  let high = NaN;
  for (let i = from; i <= to; ++i) if (!(list[i] <= high) && !Number.isNaN(list[i])) high = list[i];
  return high;
}

class Charts {
  constructor(box) {
    this.box = box;
    this.cursor = null;
    this.table = false;
    new ResizeObserver(() => this.draw()).observe(box);
    box.addEventListener('pointermove', event => this.move(event));
    box.addEventListener('pointerleave', () => { if (this.pressed === undefined) this.point(null); });
    box.addEventListener('pointerdown', event => this.press(event));
    box.addEventListener('pointerup', event => this.release(event));
    box.addEventListener('dblclick', () => this.zoom());
    box.addEventListener('keydown', event => this.key(event));
  }

  open(drive, group) {
    if (drive !== this.drive) this.range = null;
    Object.assign(this, { drive, group, cursor: null });
    this.build();
  }

  // the part in view, as times and as rows
  view() {
    const { time } = this.drive.values, all = [time[0], time[time.length - 1]];
    const [start, end] = this.range ?? all;
    const from = place(time, start), to = Math.min(time.length - 1, place(time, end));
    return { time, start, end, from, to };
  }

  zoom(range = null) {
    this.range = range;
    this.cursor = null;
    this.box.dispatchEvent(new Event('zoom'));
    this.build();
  }

  build() {
    this.box.replaceChildren();
    this.lanes = [];
    if (this.table) {
      this.box.append(tableOf(this.drive, ['time', 'gear', ...GROUPS[this.group].flat()], this.view()));
      return;
    }
    for (const keys of GROUPS[this.group]) {
      const lines = linesOf(keys, this.drive.values);
      const row = this.box.appendChild(make('div', 'lane'));
      const lane = new Lane(row, lines);
      lane.values = row.appendChild(this.legend(lines));
      this.lanes.push(lane);
    }
    const foot = this.box.appendChild(make('div', 'times'));
    this.times = foot.appendChild(document.createElementNS('http://www.w3.org/2000/svg', 'svg'));
    this.when = foot.appendChild(make('p'));
    this.line = this.box.appendChild(make('i', 'cursor'));
    this.part = this.box.appendChild(make('i', 'part'));
    this.draw();
  }

  legend(lines) {
    const list = make('ul');
    for (const { key, ink, bar } of lines) {
      const [name, unit] = this.drive.columns[key], row = list.appendChild(make('li', bar ? 'blocks' : ''));
      row.append(make('i', ink), make('b'), make('span', 'unit', unit), make('span', 'about', name));
    }
    return list;
  }

  draw() {
    if (!this.drive || this.table || !this.lanes?.length) return;
    const view = this.view();
    for (const lane of this.lanes) lane.draw(view);
    drawTimes(this.times, view);
    this.point(this.cursor);
  }

  // the values under the cursor, or without one the highest in view
  point(at) {
    if (!this.lanes?.length) return;
    this.cursor = at;
    const { time, start, end, from, to } = this.view();
    this.line.hidden = at === null;
    if (at !== null) this.line.style.left = this.across((time[at] - start) / (end - start)) + 'px';
    this.when.textContent = at === null ? 'Highest in view' : 'At ' + clock(time[at]);
    for (const { lines, values } of this.lanes) {
      lines.forEach(({ key, list, bar }, i) => {
        const value = at !== null ? list[at] : bar ? NaN : highest(list, from, to);
        values.children[i].querySelector('b').textContent = textOf(this.drive, key, value);
      });
    }
  }

  across(part) {
    return LEFT + part * (this.times.clientWidth - LEFT);
  }

  // the row nearest to the pointer
  under(event) {
    const { time, start, end } = this.view();
    const x = event.clientX - this.box.getBoundingClientRect().left;
    const part = Math.min(1, Math.max(0, (x - LEFT) / (this.times.clientWidth - LEFT)));
    const seconds = start + part * (end - start), next = Math.min(time.length - 1, place(time, seconds));
    return next && seconds - time[next - 1] < time[next] - seconds ? next - 1 : next;
  }

  press(event) {
    if (this.table || event.button) return;
    this.box.setPointerCapture(event.pointerId);
    this.pressed = this.under(event);
  }

  move(event) {
    if (this.table || !this.lanes?.length) return;
    const at = this.under(event), { time, start, end } = this.view();
    this.point(at);
    this.part.hidden = this.pressed === undefined;
    if (this.pressed === undefined) return;
    const edge = row => this.across((time[row] - start) / (end - start));
    const [a, b] = [edge(this.pressed), edge(at)].sort((m, n) => m - n);
    Object.assign(this.part.style, { left: a + 'px', width: b - a + 'px' });
  }

  // a drag shows that part, a click does nothing
  release(event) {
    if (this.pressed === undefined) return;
    const { time } = this.drive.values, [a, b] = [this.pressed, this.under(event)].sort((m, n) => m - n);
    this.pressed = undefined;
    this.part.hidden = true;
    if (b - a >= 4) this.zoom([time[a], time[b]]);
  }

  key(event) {
    const step = { ArrowLeft: -1, ArrowRight: 1 }[event.key];
    if (event.key === 'Escape') this.zoom();
    if (!step || this.table) return;
    event.preventDefault();
    const { from, to } = this.view();
    this.point(Math.min(to, Math.max(from, (this.cursor ?? from - step) + step * (event.shiftKey ? 20 : 1))));
  }
}
