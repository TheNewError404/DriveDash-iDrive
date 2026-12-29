// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the real SSH line and the real restart request, against the fake car on this PC
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const { join } = require('node:path');
const { test } = require('node:test');
const { restart } = require('../car/gateway');
const { Line } = require('../car/line');
const { PASSWORD, fakeCar } = require('./fake-car');

test('password, commands, restart and a lost cable', async t => {
  const root = fs.mkdtempSync(join(tmpdir(), 'drivedash-line-'));
  for (const name of ['libAppFramework.A.so', 'libCoreFramework.A.so']) fs.writeFileSync(join(root, name), name);
  const car = await fakeCar(join(root, 'unit'), { libraries: root });
  t.after(() => { car.stop(); fs.rmSync(root, { recursive: true, force: true }); });
  const door = { host: '127.0.0.1', port: car.port };
  const quiet = () => {};
  await assert.rejects(Line.open({ ...door, password: 'no' }, quiet), /Wrong password/);
  let lost = 0;
  const line = await Line.open({ ...door, password: PASSWORD }, quiet, () => { ++lost; });
  const big = Buffer.alloc(900000, 'drivedash');
  await line.must('cat > \'/fs/ram3/big\'', { input: big });
  assert.ok((await line.must('cat \'/fs/ram3/big\'')).equals(big));
  assert.equal((await line.ask('test -e \'/fs/ram3/none\'')).code, 1);
  await assert.rejects(line.must('reboot'), /refused a command/);
  await restart(line.local, quiet, { wait: 400 });
  assert.equal((await line.ask('test -e \'/fs/ram3/big\'')).code, 1);
  car.unit.run = () => { line.client._sock.destroy(); return { code: 0, out: '', bad: '' }; };
  await assert.rejects(line.must('ls -a \'/fs\''), /connection was lost/);
  assert.equal(lost, 1);
});
