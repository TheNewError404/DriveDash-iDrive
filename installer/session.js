// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the window shows and what its buttons do, one action at a time
const KEPT_LINES = 400;
const ACTIONS = ['connect', 'install', 'remove', 'restart', 'drives', 'leave'];

class Session {
  constructor({ garage, payload, shelf, version, changed = () => {} }) {
    Object.assign(this, { garage, payload, shelf, version, changed });
    this.lines = [];
    this.car = null;
    this.shown = { step: 'connect', busy: null, error: null, same: null, dash: null, progress: null, change: null };
  }

  view() {
    return { version: this.version, searching: Boolean(this.search), ...this.shown, lines: this.lines };
  }

  show(changes) {
    Object.assign(this.shown, changes);
    this.changed();
  }

  log = text => {
    this.lines.push(...String(text).split('\n'));
    this.lines.splice(0, this.lines.length - KEPT_LINES);
    this.changed();
  };

  // an error ends the action and is shown; it never ends the program
  async run(name, values = {}) {
    if (name === 'cancel') return this.search?.abort();
    if (!ACTIONS.includes(name)) throw new Error('Unknown action.');
    if (this.shown.busy) throw new Error('Something is still running.');
    this.show({ busy: name, error: null, progress: null });
    try {
      await this[name](values);
    } catch (error) {
      this.log('Error: ' + error.message);
      this.show({ error: error.message });
    } finally {
      this.show({ busy: null, progress: null });
    }
  }

  async locate(host, port) {
    if (host) return { host, port };
    this.search = new AbortController();
    this.changed();
    try {
      const { signal } = this.search;
      const found = await this.garage.find(signal, progress => this.show({ progress }), this.log);
      if (signal.aborted) throw new Error('Search stopped.');
      if (!found) throw new Error('No iDrive found. Check the cable and the ignition.');
      return found;
    } finally {
      this.search = null;
      this.changed();
    }
  }

  async connect({ host = '', port = 22, password = '' }) {
    if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('The port goes from 1 to 65535.');
    const found = await this.locate(host.trim(), port);
    this.car?.close();
    this.car = null;
    let lost = false;
    let car;
    const { host: address, port: door, localAddress } = found;
    car = await this.garage.connect({ host: address, port: door, password, localAddress }, this.log,
      () => { lost = true; this.dropped(car); });
    try {
      const same = await car.sameSoftware();
      const dash = await car.state();
      if (lost) throw new Error('The connection was lost.');
      this.car = car;
      this.show({ step: 'ready', same, dash, change: null });
    } catch (error) {
      car.close();
      throw error;
    }
  }

  dropped(car) {
    if (!car || this.car !== car) return;
    this.car = null;
    this.show({ step: 'connect', error: 'The connection was lost.' });
  }

  connected() {
    if (!this.car) throw new Error('Connect to the car first.');
    return this.car;
  }

  // other software is no obstacle, but it takes a second yes
  async install({ accepted, otherSoftware, units }) {
    const car = this.connected();
    if (accepted !== true) throw new Error('Accept the risk first.');
    if (!this.shown.same && otherSoftware !== true) throw new Error('Confirm the different software first.');
    try {
      await this.payload(folder => car.install(folder, progress => this.show({ progress }), units));
    } catch (error) {
      // what a copy cut short has left is shown too, when the car still answers
      this.show({ dash: await car.state().catch(() => this.shown.dash) });
      throw error;
    }
    this.show({ dash: await car.state(), change: 'installed' });
  }

  async remove() {
    const car = this.connected();
    await car.remove();
    this.show({ dash: await car.state(), change: 'removed' });
  }

  async drives() {
    await this.connected().drives(this.shelf, progress => this.show({ progress }));
  }

  async restart() {
    const car = this.connected();
    const change = this.shown.dash?.restartRequired ? 'removed' : this.shown.change;
    await car.restart();
    this.car = null;
    car.close();
    this.show({ step: 'restarting', dash: null, change, error: null });
  }

  leave() {
    const car = this.car;
    this.car = null;
    car?.close();
    this.show({ step: 'connect', dash: null, change: null });
  }
}

module.exports = { Session };
