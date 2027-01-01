// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// all the installer asks of the car
const contents = require('../apps/my-dashboard/installer/contents');
const { unpack } = require('../apps/my-dashboard/installer/pack');
const { Dash } = require('./car/dash');
const { fetchDrives } = require('./car/drives');
const { restart } = require('./car/gateway');
const { Line } = require('./car/line');
const { ownAddresses, search } = require('./car/search');
const { offered } = require('./car/symbols');
const TESTED = require('./tested.json');

const LIBRARIES = '/opt/hmi/lib/';

class Car {
  constructor(line, { known, restart, log }) {
    Object.assign(this, { line, known, log, restartUnit: restart });
    this.dash = new Dash(line, contents, log);
  }

  // the sum and the size of a file on the head unit
  async sum(path) {
    const { code, out } = await this.line.ask(`cksum '${path}'`);
    return code === 0 ? out.toString('latin1').trim().split(/\s+/).slice(0, 2).join(' ') : null;
  }

  // the same iDrive libraries mean the same software as on the car DriveDash was made on
  async sameSoftware() {
    for (const [path, sum] of Object.entries(this.known)) if (await this.sum(path) !== sum) return false;
    return true;
  }

  // on other software the page can only start when iDrive has every function it calls
  async fits(needs) {
    for (const [name, symbols] of Object.entries(needs)) {
      const path = LIBRARIES + name;
      const size = Number((await this.sum(path))?.split(' ')[1]);
      const library = await this.line.must(`cat '${path}'`, { seconds: 180 });
      if (library.length !== size) throw new Error('The iDrive\'s own files could not be read. Try again.');
      const there = offered(library);
      const missing = symbols.filter(symbol => !there.has(symbol));
      if (!missing.length) continue;
      throw new Error('DriveDash cannot run on this iDrive software.\nMissing: ' + missing.join(', '));
    }
    this.log('This iDrive has all that DriveDash needs');
  }

  state() {
    return this.dash.state();
  }

  async install(folder, progress, units) {
    const { data, needs } = unpack(folder, units);
    progress({ step: 'check' });
    await this.fits(needs);
    await this.dash.install(data, (copied, total) => progress({ step: 'copy', copied, total }));
  }

  remove() {
    return this.dash.remove();
  }

  drives(shelf, progress) {
    return fetchDrives(this.dash, shelf, progress);
  }

  restart() {
    return this.dash.alone(async () => {
      const takeBack = await this.dash.excuse();
      try {
        await this.restartUnit(this.line.local, this.log);
      } catch (error) {
        await takeBack();
        throw error;
      }
    });
  }

  close() {
    this.line.close();
  }
}

// with one cable to the car the connection leaves through it, also on a PC with several networks
function adapterFor(host) {
  const own = ownAddresses();
  return host.startsWith('169.254.') && own.length === 1 ? own[0] : undefined;
}

// the parts that reach the car can be replaced, so the tests run without one
function garage({ open = Line.open, find = search, restart: again = restart, known = TESTED } = {}) {
  return {
    find,
    async connect({ host, port, password, localAddress = adapterFor(host) }, log, lost) {
      const line = await open({ host, port, password, localAddress }, log, lost);
      return new Car(line, { known, restart: again, log });
    },
  };
}

module.exports = { garage };
