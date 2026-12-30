// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a car without a car: an SSH server and a gateway on this PC over a folder, to try the whole installer
// usage: node installer/tests/fake-car.js FOLDER [other]; other changes the iDrive libraries a little
const { generateKeyPairSync } = require('node:crypto');
const dgram = require('node:dgram');
const fs = require('node:fs');
const net = require('node:net');
const { join, resolve } = require('node:path');
const { Server } = require('ssh2');

const PASSWORD = 'test';
const LIBRARIES = ['libAppFramework.A.so', 'libCoreFramework.A.so'];

// the sum of the POSIX cksum command
function cksum(data) {
  const size = [];
  for (let left = data.length; left; left >>>= 8) size.push(left & 255);
  let sum = 0;
  for (const byte of [...data, ...size]) {
    sum ^= byte << 24;
    for (let bit = 0; bit < 8; ++bit) sum = sum < 0 ? (sum << 1) ^ 0x04C11DB7 : sum << 1;
  }
  return ~sum >>> 0;
}

// the head unit's files and the few commands it needs for them
class Unit {
  constructor(folder) {
    this.folder = folder;
    this.said = [];
    this.running = new Set();
    this.stubborn = false;
    for (const path of ['/fs/ram3', '/opt/hmi/lib', '/var/opt/hmi/data/rw']) {
      fs.mkdirSync(this.path(path), { recursive: true });
    }
  }

  path(remote) {
    return join(this.folder, remote);
  }

  do(verb, path, second, input) {
    const here = this.path(path);
    switch (verb) {
      case 'test -e': return fs.existsSync(here) ? '' : null;
      case 'sync': return '';
      case 'touch': return void fs.writeFileSync(here, '') ?? '';
      case 'mkdir': return void fs.mkdirSync(here) ?? '';
      case 'mkdir -p': return void fs.mkdirSync(here, { recursive: true }) ?? '';
      case 'rm -f': return void fs.rmSync(here, { force: true }) ?? '';
      case 'rm -r': return void fs.rmSync(here, { recursive: true }) ?? '';
      case 'ls -a': return ['.', '..', ...fs.readdirSync(here)].join('\n') + '\n';
      case 'cat': return fs.readFileSync(here);
      case 'cat >': return void fs.writeFileSync(here, this.spoil?.(path, input) ?? input) ?? '';
      case 'mv': return void fs.renameSync(here, this.path(second)) ?? '';
      case 'chmod 0644': case 'chmod 0755': return void fs.accessSync(here) ?? '';
      case 'cksum': return `${cksum(fs.readFileSync(here))} ${fs.statSync(here).size} ${path}\n`;
      case 'slay -f': return void (this.stubborn || this.running.delete(path)) ?? '';
      default: throw new Error('This car does not know ' + verb);
    }
  }

  run(command, input = Buffer.alloc(0)) {
    this.said.push(command);
    const [, first, rest] = /^pidin ar \| grep '\[(\w)\](\w+)'$/.exec(command) ?? [];
    if (first) {
      const there = this.running.has(first + rest);
      return { code: there ? 0 : 1, out: Buffer.from(there ? `  123 /x/${first + rest}\n` : ''), bad: '' };
    }
    let out = Buffer.alloc(0);
    try {
      for (const part of command.split(' && ')) {
        const words = /^([a-z]+(?: -[a-z]| >| \d+)?) '([^']+)'(?: '([^']+)')?$/.exec(part) ?? [null, part, ''];
        const answer = this.do(words[1], words[2], words[3], input);
        if (answer === null) return { code: 1, out, bad: '' };
        out = Buffer.from(answer);
      }
      return { code: 0, out, bad: '' };
    } catch (error) {
      return { code: 2, out, bad: error.message };
    }
  }

  // a restart empties the memory
  restart() {
    this.running.clear();
    fs.rmSync(this.path('/fs/ram3'), { recursive: true });
    fs.mkdirSync(this.path('/fs/ram3'));
  }
}

function serve(unit, client) {
  client.on('error', () => {});
  client.on('authentication', ask =>
    ask.method === 'password' && ask.password === PASSWORD ? ask.accept() : ask.reject(['password']));
  client.on('session', accept => accept().on('exec', (open, _refuse, { command }) => {
    const stream = open(), input = [];
    stream.on('data', part => input.push(part)).on('end', () => {
      const { code, out, bad } = unit.run(command, Buffer.concat(input));
      stream.stderr.write(bad);
      stream.write(out);
      stream.exit(code);
      stream.end();
    });
  }));
}

// answers who is there, and passes the restart on after asking for a moment
function gateway(unit) {
  const here = dgram.createSocket('udp4').on('message', (text, from) => here.send(text, from.port, from.address));
  const door = net.createServer(socket => socket.on('error', () => {}).on('data', text => {
    if (text.toString('hex') !== '000000040001f4631101') return;
    unit.restart();
    const answers = ['000000010012f4', '00000005000163f47f1178', '00000004000163f45101'];
    for (const hex of answers) socket.write(Buffer.from(hex, 'hex'));
  }));
  // only one car at a time can have these doors of the PC; the others are cars without a gateway
  return new Promise(done => {
    door.on('error', () => done(() => {})).listen(6801, '127.0.0.1', () => {
      here.on('error', () => {}).bind(6811, () => done(() => { here.close(); door.close(); }));
    });
  });
}

async function fakeCar(folder, { libraries, other = false, port = 0 }) {
  const unit = new Unit(folder);
  for (const name of LIBRARIES) {
    const data = fs.readFileSync(join(libraries, name));
    fs.writeFileSync(unit.path('/opt/hmi/lib/' + name), other ? Buffer.concat([data, Buffer.from('other')]) : data);
  }
  const { privateKey } = generateKeyPairSync('rsa', { modulusLength: 2048,
    privateKeyEncoding: { type: 'pkcs1', format: 'pem' }, publicKeyEncoding: { type: 'pkcs1', format: 'pem' } });
  const server = new Server({ hostKeys: [privateKey] }, client => serve(unit, client));
  await new Promise(done => server.listen(port, '127.0.0.1', done));
  const stopGateway = await gateway(unit);
  return { unit, port: server.address().port, stop: () => { server.close(); stopGateway(); } };
}

if (require.main === module) {
  const [folder, other] = process.argv.slice(2);
  fakeCar(resolve(folder), { libraries: resolve('local/hmi-libs'), other: other === 'other',
    port: Number(process.env.FAKE_PORT ?? 2222) })
    .then(car => console.log(`127.0.0.1, port ${car.port}, password ${PASSWORD}`));
}

module.exports = { PASSWORD, Unit, fakeCar };
