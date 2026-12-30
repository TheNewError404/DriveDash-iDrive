// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// ends the program in the head-up display, which clears what it drew before it goes
'use strict';

// patience: the milliseconds between two looks, 25 at most
async function stopDrawing(line, name, log, patience) {
  // the brackets keep the search from finding itself
  const search = `pidin ar | grep '[${name[0]}]${name.slice(1)}'`;
  const running = async () => (await line.ask(search)).out.includes(name);
  if (!await running()) return;
  log('The head-up display is turned off');
  await line.ask(`slay -f '${name}'`);
  for (let i = 0; i < 25; ++i) {
    if (!await running()) return;
    await new Promise(done => setTimeout(done, patience));
  }
  throw new Error('The head-up display does not turn off. Restart the iDrive, then connect again.');
}

module.exports = { stopDrawing };
