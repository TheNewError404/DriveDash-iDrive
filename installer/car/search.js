// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// look for the head unit on the cable, where every device picks its own 169.254 address
const { execFile } = require('node:child_process');
const net = require('node:net');
const os = require('node:os');

const USUAL = '169.254.199.99';
const DOORS = [22, 31];
const TOGETHER = 400;
const REACH_MS = 600, LIKELY_MS = 1500, GREET_MS = 2500;
// the likely addresses: so many rounds at first, then one now and then during the long search
const ROUNDS = 6, PAUSES = { first: 500, later: 5000 };

// the PC's own addresses on such a cable
function ownAddresses(cards = os.networkInterfaces()) {
  return Object.values(cards).flat().filter(card => card.family === 'IPv4' && card.address.startsWith('169.254.'))
    .map(card => card.address);
}

// the devices Windows has already seen there
function seen() {
  return new Promise(resolve => execFile('arp', ['-a'], { timeout: 3000, windowsHide: true },
    (_error, text = '') => resolve(text.match(/\b169\.254(\.\d{1,3}){2}\b/g) ?? [])));
}

// every address once, from the block where the usual one is
function* addresses(own) {
  for (let step = 0; step < 254; ++step) {
    for (let last = 1; last < 255; ++last) {
      const host = `169.254.${(198 + step) % 254 + 1}.${last}`;
      if (!own.includes(host)) yield host;
    }
  }
}

// an SSH server greets first, so nothing has to be sent
function greets(host, port, localAddress, reach) {
  return new Promise(resolve => {
    const socket = net.connect({ host, port, localAddress });
    const end = answer => { clearTimeout(timer); socket.destroy(); resolve(answer); };
    let timer = setTimeout(end, reach, false);
    socket.on('connect', () => { clearTimeout(timer); timer = setTimeout(end, GREET_MS, false); });
    socket.on('data', text => end(text.toString('latin1').startsWith('SSH-')));
    socket.on('error', () => end(false));
    socket.on('close', () => end(false));
  });
}

// one search: whoever finds the iDrive first ends it for all
class Search {
  constructor(signal, progress, parts) {
    Object.assign(this, parts, { progress, over: false });
    this.end = new Promise(resolve => { this.finish = found => { this.over = true; resolve(found); }; });
    signal.addEventListener('abort', () => this.finish(null), { once: true });
    if (signal.aborted) this.finish(null);
  }

  async ask(host, localAddress, reach) {
    const [first, second] = DOORS.map(port => this.greet(host, port, localAddress, reach));
    const port = await first ? DOORS[0] : await second ? DOORS[1] : 0;
    if (port) this.finish({ host, port, localAddress });
  }

  // the usual address and the devices seen so far, with time for a cable that has only just come up
  async likely() {
    const own = this.own(), hosts = new Set([USUAL, ...await this.neighbours()]);
    const asked = [...hosts].filter(host => !own.includes(host) && !host.endsWith('.255'));
    await Promise.all(own.flatMap(local => asked.map(host => this.ask(host, local, LIKELY_MS))));
  }

  async rounds(count, pause) {
    for (let round = 0; round < count && !this.over; ++round) {
      await this.likely();
      if (!this.over) await new Promise(resolve => setTimeout(resolve, pause));
    }
  }

  async every(localAddress, own) {
    const total = 254 * 254, hosts = addresses(own);
    let checked = 0;
    const look = async () => {
      for (let next = hosts.next(); !next.done && !this.over; next = hosts.next()) {
        await this.ask(next.value, localAddress, REACH_MS);
        if (++checked % 100 === 0 && !this.over) this.progress({ checked, total });
      }
    };
    await Promise.all(Array.from({ length: TOGETHER }, look));
  }

  async run(own, log) {
    log('Looking for the iDrive from ' + own.join(', '));
    await this.rounds(ROUNDS, this.pauses.first);
    if (this.over) return;
    log('Not at the likely addresses, trying all of them');
    this.rounds(Infinity, this.pauses.later).catch(() => {});
    for (const localAddress of own) await this.every(localAddress, own);
    this.finish(null);
  }
}

async function search(signal, progress, log, { own = ownAddresses, neighbours = seen, greet = greets,
  pauses = PAUSES } = {}) {
  const cards = own();
  if (!cards.length) throw new Error('No cable to the car found. Check it, and turn the ignition on.');
  const one = new Search(signal, progress, { own, neighbours, greet, pauses });
  return Promise.race([one.end, one.run(cards, log).then(() => one.end)]);
}

module.exports = { ownAddresses, search };
