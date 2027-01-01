// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the page of the drives: the list on this PC, the numbers of one drive, its charts and its CSV
/* global Charts, GROUPS, at, clock, make, plain, run, units, view, way */
const NO_CLOCK = 'Clock not set';
const charts = new Charts(at('charts'));
let shelf = { drives: [], alarms: [], times: [] };
let open = null;  // the entry on the screen: a drive's name, an alarm's place, or 'times'
let group = 'Drive';

const DATE = { day: 'numeric', month: 'short', year: 'numeric' };
const day = title => {
  if (!title) return NO_CLOCK;
  const [date, time] = title.split(' ');
  return `${new Date(date + 'T00:00').toLocaleDateString('en-GB', DATE)}, ${time.slice(0, 5)}`;
};
const long = seconds => seconds < 60 ? Math.round(seconds) + ' s' : seconds < 3600 ? Math.round(seconds / 60) + ' min' :
  `${Math.floor(seconds / 3600)} h ${Math.round(seconds % 3600 / 60)} min`;
const fixed = (value, digits) => Number.isNaN(value) ? '–' : value.toFixed(digits);
// an alarm is written in capitals
const calm = text => text[0] + text.slice(1).toLowerCase();

function say(error) {
  at('trouble').hidden = !error;
  at('trouble').textContent = error ? plain(error) : '';
}

// what the program answers, or its error on the page
async function ask(name, ...values) {
  try {
    say('');
    return await window.drivedash[name](...values);
  } catch (error) {
    say(error.message.replace(/^Error invoking remote method '[^']*': Error: /, ''));
    return null;
  }
}

function entry(id, title, text) {
  const button = make('button', 'entry');
  button.append(make('b', '', title), make('span', '', text));
  button.setAttribute('aria-current', String(id === open));
  button.addEventListener('click', () => show(id));
  return button;
}

function drawList() {
  const part = (title, entries) => entries.length ? [make('h2', '', title), ...entries] : [];
  at('list').replaceChildren(
    ...part('Drives', shelf.drives.map(({ name, title, seconds, km }) =>
      entry(name, day(title), `${long(seconds)}, ${way(km).join(' ')}`))),
    ...part('Chrono', shelf.times.length ? [entry('times', 'Best times', shelf.times.length + ' intervals')] : []),
    ...part('Alarms', shelf.alarms.map(({ title, cause }, i) => entry(i, calm(cause), day(title)))));
}

function drawNumbers(drive) {
  const most = (name, key) => [name, fixed(drive[key], drive.columns[key][2]), drive.columns[key][1]];
  const tiles = [['Time', long(drive.seconds), ''], ['Distance', ...way(drive.km)], most('Top speed', 'speed'),
    most('Peak boost', 'boost'), most('Peak power', 'power'), most('Hottest oil', 'oil')];
  at('numbers').replaceChildren(...tiles.map(([name, value, unit]) => {
    const tile = make('p'), number = make('b', '', value);
    number.append(make('i', '', unit));
    tile.append(make('span', '', name), number);
    return tile;
  }));
}

function drawGroups() {
  at('groups').replaceChildren(...Object.keys(GROUPS).map(name => {
    const button = make('button', 'tab', name);
    button.setAttribute('aria-pressed', String(name === group));
    button.addEventListener('click', () => { group = name; drawGroups(); charts.open(charts.drive, group); });
    return button;
  }));
}

function drawTimesTable() {
  const table = make('table'), head = table.createTHead().insertRow(), body = table.createTBody();
  for (const name of ['Interval', 'Best', 'Second', 'Third']) head.append(make('th', '', name));
  for (const { name, stop, unit, best } of shelf.times) {
    const row = body.insertRow();
    row.append(make('td', '', name));
    const text = value => value === undefined ? '–' : `${value.toFixed(stop ? 1 : 2)} ${unit}`;
    for (let i = 0; i < 3; ++i) row.append(make('td', '', text(best[i])));
  }
  at('best').replaceChildren(table);
}

async function show(id) {
  const drive = id === 'times' || id === null ? null : await ask('drive', id, units.now);
  if (id !== 'times' && id !== null && !drive) return;
  open = id;
  drawList();
  at('none').hidden = id !== null;
  at('one').hidden = id === null;
  for (const name of ['numbers', 'tools', 'charts']) at(name).hidden = !drive;
  at('best').hidden = id !== 'times';
  if (id === 'times') {
    at('which').textContent = 'Best times';
    at('engine').textContent = 'Chrono';
    drawTimesTable();
  }
  if (!drive) return;
  at('which').textContent = drive.cause ? calm(drive.cause) : day(drive.title);
  at('engine').textContent = drive.cause ? day(drive.title) : drive.engine;
  drawNumbers(drive);
  drawGroups();
  charts.open(drive, group);
  at('whole').hidden = true;
}

async function openDrives() {
  shelf = await ask('drives') ?? shelf;
  document.body.dataset.page = 'drives';
  const first = shelf.drives[0]?.name ?? (shelf.times.length ? 'times' : shelf.alarms.length ? 0 : null);
  const there = open === 'times' || Number.isInteger(open) || shelf.drives.some(({ name }) => name === open);
  await show(there ? open : first);
}

function table(on) {
  charts.table = on;
  at('charts').classList.toggle('table', on);
  at('table').setAttribute('aria-pressed', String(on));
  charts.build();
}

at('drives').addEventListener('click', openDrives);
at('fetch').addEventListener('click', async () => {
  await run('drives');
  if (!view.error) openDrives();
});
at('install').addEventListener('click', () => { document.body.dataset.page = 'install'; });
at('folder').addEventListener('click', () => ask('folder'));
at('save').addEventListener('click', () => ask('save', open, units.now));
document.addEventListener('units', () => { if (document.body.dataset.page === 'drives') show(open); });
at('table').addEventListener('click', () => table(!charts.table));
at('whole').addEventListener('click', () => charts.zoom());
at('charts').addEventListener('zoom', () => { at('whole').hidden = !charts.range; });
