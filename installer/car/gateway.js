// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// restart the head unit from the PC, through the car's central gateway: one request, the same a workshop sends
const dgram = require('node:dgram');
const net = require('node:net');
const os = require('node:os');

const WHO = 0x11, WHO_DOOR = 6811;
const DOOR = 6801, MESSAGE = 1, PRESENT = 0x12, HERE = 0x13;
const PC = 0xF4, HEAD_UNIT = 0x63;
const RESET = 0x11, REFUSED = 0x7F, THINKING = 0x78, BUSY = 0x21;
const LARGEST = 4096;

function packet(kind, body = []) {
  const all = Buffer.alloc(6 + body.length);
  all.writeUInt32BE(body.length);
  all.writeUInt16BE(kind, 4);
  all.set(body, 6);
  return all;
}

// the address that reaches every device on the PC's own network
function everyone(local) {
  const card = Object.values(os.networkInterfaces()).flat().find(one => one.address === local);
  if (!card) throw new Error('The cable to the car is no longer there.');
  const mask = card.netmask.split('.').map(Number);
  return local.split('.').map((part, i) => part | (255 - mask[i])).join('.');
}

function gateways(local, wait) {
  const target = everyone(local);
  return new Promise((resolve, reject) => {
    const socket = dgram.createSocket('udp4');
    const found = new Set();
    setTimeout(() => { socket.close(); resolve([...found]); }, wait);
    socket.on('error', reject);
    socket.on('message', (_text, from) => found.add(from.address));
    socket.bind({ address: local, port: 0 }, () => {
      socket.setBroadcast(true);
      socket.send(packet(WHO), WHO_DOOR, target);
    });
  });
}

// the packets in what has arrived, and the start of the next one
function* packets(state) {
  while (state.rest.length >= 6) {
    const size = state.rest.readUInt32BE();
    if (size > LARGEST) throw new Error('The gateway sent something unknown.');
    if (state.rest.length < 6 + size) return;
    const kind = state.rest.readUInt16BE(4), body = state.rest.subarray(6, 6 + size);
    state.rest = state.rest.subarray(6 + size);
    yield { kind, body };
  }
}

function reset(host, local, wait) {
  return new Promise((resolve, reject) => {
    const socket = net.connect({ host, port: DOOR, localAddress: local });
    const state = { rest: Buffer.alloc(0) };
    const ask = () => socket.write(packet(MESSAGE, [PC, HEAD_UNIT, RESET, 1]));
    const end = (settle, value) => { clearTimeout(timer); clearTimeout(again); socket.destroy(); settle(value); };
    const fail = text => end(reject, new Error(text));
    const timer = setTimeout(fail, wait, 'The iDrive did not answer the restart.');
    let again, tries = 3;
    const answer = uds => {
      if (uds[0] === RESET + 0x40) return end(resolve);
      if (uds[0] !== REFUSED || uds[1] !== RESET || uds[2] === THINKING) return undefined;
      if (uds[2] !== BUSY || !--tries) return fail('The iDrive refused the restart, code ' + uds[2].toString(16) + '.');
      again = setTimeout(ask, 300);
      return undefined;
    };
    socket.on('connect', ask);
    socket.on('error', error => fail('The gateway does not answer: ' + error.message));
    socket.on('close', () => fail('The gateway closed the connection.'));
    socket.on('data', part => {
      state.rest = Buffer.concat([state.rest, part]);
      try {
        for (const { kind, body } of packets(state)) {
          if (kind === PRESENT) socket.write(packet(HERE, [PC]));
          if (kind === MESSAGE && body[0] === HEAD_UNIT && body[1] === PC) answer(body.subarray(2));
        }
      } catch (error) {
        end(reject, error);
      }
    });
  });
}

async function restart(local, log, { wait = 3000, answer = 10000 } = {}) {
  const found = await gateways(local, wait);
  if (!found.length) throw new Error('The car\'s gateway does not answer, so the iDrive was not restarted.');
  if (found.length > 1) throw new Error('More than one car answers on this network, so nothing was restarted.');
  log('Restarting through the gateway at ' + found[0]);
  await reset(found[0], local, answer);
  log('The iDrive is restarting');
}

module.exports = { restart };
