// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// copies what DriveDash has written on the car to the PC; nothing on the car changes
const DRIVE = /^drive-\d\.csv$/;

async function fetchDrives(dash, shelf, progress) {
  const names = await dash.list();
  const drives = [...names].filter(name => DRIVE.test(name)).sort();
  const others = [['events-old.txt', 'keepAlarms'], ['events.txt', 'keepAlarms'], ['chrono.txt', 'keepTimes'],
    ['chrono-us.txt', 'keepTimes']].filter(([name]) => names.has(name));
  const all = [...drives.map(name => [name, 'keep']), ...others];
  let kept = 0;
  for (const [index, [name, keep]] of all.entries()) {
    progress({ step: 'drives', copied: index, total: all.length });
    const data = await dash.line.must('cat ' + dash.at(name), { seconds: 180 });
    try {
      shelf[keep](data.toString('utf8'));
      if (keep === 'keep') ++kept;
    } catch (error) {
      // one that cannot be used does not stop the others
      dash.log(`${name}: ${error.message}`);
    }
  }
  dash.log(`${kept} drives copied to ${shelf.folder}`);
}

module.exports = { fetchDrives };
