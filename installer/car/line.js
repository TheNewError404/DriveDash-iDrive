// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the SSH line to the head unit: one command, one answer
const { createHash } = require('node:crypto');
const { Client } = require('ssh2');

// the head unit's SSH server is from 2012 and knows only these
const OLD = {
  serverHostKey: { append: ['ssh-rsa'] },
  kex: { append: ['diffie-hellman-group14-sha1', 'diffie-hellman-group1-sha1',
    'diffie-hellman-group-exchange-sha1'] },
  cipher: { append: ['aes128-cbc', 'aes256-cbc', '3des-cbc'] },
  hmac: { append: ['hmac-sha1'] },
};
const LOST = 'The connection was lost.';

function reason(error, host, port) {
  if (error.level === 'client-authentication') return 'Wrong password.';
  return `The iDrive at ${host}, port ${port}, does not answer (${error.message}). Check the cable and the ignition.`;
}

class Line {
  constructor(client) {
    this.client = client;
    this.waiting = new Set();
    // the PC's own address on this cable
    this.local = client._sock?.localAddress?.replace('::ffff:', '');
  }

  static open({ host, port, password, localAddress }, log, lost) {
    return new Promise((resolve, reject) => {
      const client = new Client();
      let line;
      client.on('error', error => reject(new Error(reason(error, host, port))));
      client.on('ready', () => {
        line = new Line(client);
        log(`Connected to ${host}, port ${port}`);
        resolve(line);
      });
      client.on('close', () => {
        reject(new Error(LOST));
        for (const drop of line?.waiting ?? []) drop(new Error(LOST));
        if (line) lost?.();
      });
      client.connect({
        host, port, username: 'root', password, localAddress, algorithms: OLD, readyTimeout: 20000,
        keepaliveInterval: 15000,
        hostVerifier: key => {
          log('Host key ' + createHash('sha256').update(key).digest('base64'));
          return true;
        },
      });
    });
  }

  // the exit code and what the command wrote; seconds is how long it may take
  ask(command, { input = '', seconds = 60 } = {}) {
    return new Promise((resolve, reject) => {
      const end = (settle, value) => {
        clearTimeout(timer);
        this.waiting.delete(drop);
        settle(value);
      };
      const drop = error => end(reject, error);
      const timer = setTimeout(() => drop(new Error('The iDrive took too long: ' + command)), seconds * 1000);
      this.waiting.add(drop);
      this.client.exec(command, (error, stream) => {
        if (error) return drop(error);
        const out = [], bad = [];
        let code = null;
        stream.on('data', part => out.push(part));
        stream.stderr.on('data', part => bad.push(part));
        stream.on('exit', status => { code = status; });
        stream.on('close', () => end(resolve, { code, out: Buffer.concat(out), bad: Buffer.concat(bad).toString() }));
        stream.end(input);
      });
    });
  }

  // the same for a command that has to work
  async must(command, options) {
    const { code, out, bad } = await this.ask(command, options);
    if (code !== 0) throw new Error(`The iDrive refused a command (${code}): ${command}\n${bad}`.trim());
    return out;
  }

  close() {
    this.client.end();
  }
}

module.exports = { Line };
