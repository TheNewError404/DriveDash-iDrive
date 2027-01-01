// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the built dashboard on the fake car with the real iDrive libraries: install, restart, remove, over the real line
// usage: node installer/tests/whole.js, after the build
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const { join, resolve } = require('node:path');
const contents = require('../../apps/my-dashboard/installer/contents');
const { garage } = require('../car');
const { PASSWORD, fakeCar } = require('./fake-car');

const ROOT = resolve(__dirname, '../..');
const PAYLOAD = join(ROOT, 'build/payload/my-dashboard');

async function whole(folder, other) {
  const car = await fakeCar(folder, { libraries: join(ROOT, 'local/hmi-libs'), other });
  const home = car.unit.path(contents.folder);
  const there = await garage().connect({ host: '127.0.0.1', port: car.port, password: PASSWORD }, () => {});
  try {
    assert.equal(await there.sameSoftware(), !other);
    // one car gets the metric page, the other one that in miles
    await there.install(PAYLOAD, () => {}, other ? 'us' : 'metric');
    const { installed, flags } = await there.state();
    assert.deepEqual([installed, flags.armed], [true, true]);
    for (const name of [...contents.files, contents.entry]) {
      const from = join(PAYLOAD, other && contents.measured.includes(name) ? 'us' : '', name);
      assert.ok(fs.readFileSync(join(home, name)).equals(fs.readFileSync(from)), name);
    }
    await there.remove();
    assert.equal((await there.state()).restartRequired, true);
    await there.restart();
    assert.equal((await there.state()).installed, false);
    assert.equal(fs.existsSync(home), false);
  } finally {
    there.close();
    car.stop();
  }
}

async function run() {
  const temp = fs.mkdtempSync(join(tmpdir(), 'drivedash-whole-'));
  try {
    await whole(join(temp, 'same'), false);
    await whole(join(temp, 'other'), true);
    console.log('Installed, restarted and removed, on the same and on other software');
  } finally {
    fs.rmSync(temp, { recursive: true, force: true });
  }
}

run().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
