// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the drives kept on this PC, in a folder of the user's documents, as the car wrote them
const fs = require('node:fs');
const { createHash } = require('node:crypto');
const { join } = require('node:path');
const { alarms, head, parse, summary } = require('./drive');
const { times, unitsOf } = require('./times');

const ALARMS = 'alarms.txt', TIMES = { metric: 'best-times.txt', us: 'best-times-us.txt' };
const ENTRY = /\n(?=\d{4}-\d\d-\d\d |clock not set )/;

class Shelf {
  constructor(folder) {
    this.folder = folder;
    this.known = new Map();  // the summaries, so that the list does not read every drive again
  }

  // a drive that went on since the last time takes the place of its beginning
  keep(text) {
    const { date } = head(text);
    const mark = createHash('sha256').update(text.slice(0, 2000)).digest('hex').slice(0, 8);
    const name = `${date ? date.replaceAll(':', '-') : 'no date ' + mark}.csv`;
    this.write(name, text);
    return name;
  }

  // the car forgets old alarms, the PC does not
  keepAlarms(text) {
    const entries = [...(this.read(ALARMS) ?? '').split(ENTRY), ...text.split(ENTRY)].map(entry => entry.trim());
    this.write(ALARMS, '\n' + [...new Set(entries)].filter(Boolean).join('\n\n') + '\n');
  }

  keepTimes(text) {
    times(text);
    this.write(TIMES[unitsOf(text)], text);
  }

  write(name, text) {
    const path = join(this.folder, name);
    fs.mkdirSync(this.folder, { recursive: true });
    fs.writeFileSync(path + '.tmp', text);
    fs.renameSync(path + '.tmp', path);
  }

  read(name) {
    try {
      return fs.readFileSync(join(this.folder, name), 'utf8');
    } catch (error) {
      if (error.code === 'ENOENT') return null;
      throw error;
    }
  }

  names() {
    if (!fs.existsSync(this.folder)) return [];
    return fs.readdirSync(this.folder).filter(name => name.endsWith('.csv')).sort().reverse();
  }

  // null for a file that is no drive
  entry(name) {
    const { size, mtimeMs } = fs.statSync(join(this.folder, name));
    const seen = this.known.get(name);
    if (seen?.size === size && seen.mtimeMs === mtimeMs) return seen.entry;
    let entry = null;
    try {
      const drive = parse(this.read(name));
      entry = { name, title: drive.title, engine: drive.engine, ...summary(drive) };
    } catch {
      // another table in the same folder is the user's own
    }
    this.known.set(name, { size, mtimeMs, entry });
    return entry;
  }

  alarms() {
    return alarms(this.read(ALARMS) ?? '').reverse();
  }

  list() {
    const bests = Object.values(TIMES).map(name => this.read(name)).filter(Boolean);
    return {
      drives: this.names().map(name => this.entry(name)).filter(Boolean),
      times: bests.flatMap(times).filter(line => line.best.length),
      alarms: this.alarms().map(({ title, cause }) => ({ title, cause })),
    };
  }

  // a drive by its name, an alarm by its place in the list
  open(name) {
    const drive = Number.isInteger(name) ? this.alarms()[name] :
      this.names().includes(name) ? parse(this.read(name)) : null;
    if (!drive) throw new Error('That drive is not there any more.');
    return { ...drive, ...summary(drive) };
  }
}

module.exports = { Shelf };
