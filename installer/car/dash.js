// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// DriveDash's folder on the head unit: what is in it, copying it there and deleting it
// the head unit has few commands and no rmdir, so only those that are known to work on it are used

// other installers for this head unit take the same folder, so two never write together
// our mark has a fixed name: a later start of the program takes over what a lost connection left
const BUSY = '/fs/ram3/mynbt-manager.lock';
const MINE = BUSY + '/drivedash';
const REMOVED = 'removed';
const RAM_REMOVED = '/fs/ram3/drivedash-removed';
const RESTART_FIRST = 'Restart the iDrive first, then connect again.';

class Dash {
  constructor(line, contents, log) {
    Object.assign(this, { line, log }, contents);
    const names = [this.entry, this.armed, ...this.files, ...this.starts, ...this.kept, ...this.old, REMOVED];
    this.known = new Set(names.flatMap(name => [name, name + '.tmp']));
  }

  // a path in the folder, for the app's own names only
  at(name) {
    if (!this.known.has(name)) throw new Error('Not a file of DriveDash: ' + name);
    return `'${this.folder}/${name}'`;
  }

  async there(path) {
    const { code } = await this.line.ask(`test -e '${path}'`);
    if (code !== 0 && code !== 1) throw new Error('The iDrive cannot look for ' + path);
    return code === 0;
  }

  async list() {
    if (!await this.there(this.folder)) return new Set();
    const text = await this.line.must(`ls -a '${this.folder}'`);
    return new Set(text.toString('latin1').split(/\r?\n/).filter(name => !['', '.', '..'].includes(name)));
  }

  async delete(names) {
    for (const name of names) await this.line.must('rm -f ' + this.at(name));
  }

  // what was written has to reach the disk before a restart; without the command it goes on
  async flush() {
    const { code } = await this.line.ask('sync');
    if (code !== 0) this.log('The iDrive has no sync command');
  }

  // the folder is this program's while the action runs; what an earlier lost connection left of ours is taken over
  async alone(action) {
    const { code } = await this.line.ask(`mkdir '${BUSY}' && touch '${MINE}'`);
    if (code !== 0 && !await this.there(MINE)) {
      throw new Error('Another installer is working on this iDrive. If there is none, restart the iDrive.');
    }
    try {
      return await action();
    } finally {
      const { code } = await this.line.ask(`rm -r '${BUSY}'`, { seconds: 10 }).catch(() => ({}));
      if (code !== 0) this.log('The iDrive stays reserved for this program until its next restart');
    }
  }

  // installed is also a copy cut short, which has files but no entry
  async state() {
    let names = await this.list();
    if (names.has(REMOVED) && !names.has(this.entry)) {
      if (await this.there(RAM_REMOVED)) return { installed: false, flags: {}, restartRequired: true };
      await this.alone(() => this.clear());
      names = await this.list();
    }
    const log = await this.lastLog();
    this.log(log.trim().split('\n').slice(-20).join('\n') || 'The page has not started since the last restart.');
    const flags = Object.fromEntries(this.starts.map(name => [name, names.has(name)]));
    flags.armed = names.has(this.armed) && names.has(this.entry);
    return { installed: names.has(this.entry) || names.has(this.files[0]), flags };
  }

  async lastLog() {
    const { code, out } = await this.line.ask(`cat '${this.pageLog}'`);
    return code === 0 ? out.toString('utf8') : '';
  }

  // the new file takes the old one's place only once it has been read back whole
  async copy(name, data) {
    const fresh = this.at(name + '.tmp');
    try {
      await this.line.must('cat > ' + fresh, { input: data, seconds: 180 });
      const back = await this.line.must('cat ' + fresh, { seconds: 180 });
      if (!back.equals(data)) throw new Error(`${name} did not arrive whole. Try again.`);
    } catch (error) {
      await this.delete([name + '.tmp']).catch(() => {});
      throw error;
    }
    const mode = this.programs.includes(name) ? '0755' : '0644';
    await this.line.must(`chmod ${mode} ${fresh} && mv ${fresh} ${this.at(name)}`);
  }

  // the page does not start without the entry and without armed, so a copy cut short does nothing
  install(data, copied) {
    return this.alone(async () => {
      if (await this.there(RAM_REMOVED)) throw new Error(RESTART_FIRST);
      await this.line.must(`mkdir -p '${this.folder}' && chmod 0755 '${this.folder}'`);
      await this.delete([this.armed, this.entry, ...this.old, REMOVED]);
      const order = [...this.files, this.entry];
      copied(0, order.length);
      for (const [index, name] of order.entries()) {
        await this.copy(name, data[name]);
        copied(index + 1, order.length);
      }
      await this.delete(this.starts.flatMap(name => [name, name + '.tmp']));
      await this.copy(this.armed, Buffer.from('1\n'));
      await this.flush();
      this.log('DriveDash is installed');
    });
  }

  // the running page still uses its files: it is turned off now, and they go after the restart
  remove() {
    return this.alone(async () => {
      if (!(await this.list()).size) return;
      await this.line.must(`touch '${RAM_REMOVED}'`);
      await this.delete([this.armed, this.entry]);
      await this.line.must('touch ' + this.at(REMOVED));
      await this.flush();
      this.log('DriveDash is turned off');
    });
  }

  // the mark of the removal goes last, so one that is cut short goes on at the next connection
  async clear() {
    const names = await this.list();
    const strange = [...names].filter(name => !this.known.has(name));
    await this.delete([...names].filter(name => this.known.has(name) && name !== REMOVED));
    if (strange.length) {
      await this.delete([REMOVED]);
      this.log('Left in the folder, not from DriveDash: ' + strange.join(', '));
    } else await this.line.must(`rm -r '${this.folder}'`);
    this.log('The files of DriveDash are deleted');
  }

  // a restart asked for here must not count as a failed first start; returns how to take that back
  async excuse() {
    const names = await this.list();
    // the second text is the one of the first versions
    const starting = names.has('attempt') && !names.has('disabled') &&
      /trial begins|attempt recorded/.test(await this.lastLog());
    if (!starting) return () => {};
    await this.delete(['attempt']);
    await this.flush();
    return () => this.line.must('touch ' + this.at('attempt'));
  }
}

module.exports = { Dash };
