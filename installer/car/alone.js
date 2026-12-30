// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// keeps two installers from writing on the head unit at the same time
'use strict';

// other installers for this head unit take the same folder, so two never write together
// our mark has a fixed name: a later start of the program takes over what a lost connection left
const BUSY = '/fs/ram3/mynbt-manager.lock';
const MINE = BUSY + '/drivedash';

// the head unit is this program's while the action runs; what an earlier lost connection left of ours is taken over
async function alone(dash, action) {
  const { code } = await dash.line.ask(`mkdir '${BUSY}' && touch '${MINE}'`);
  if (code !== 0 && !await dash.there(MINE)) {
    throw new Error('Another installer is working on this iDrive. If there is none, restart the iDrive.');
  }
  try {
    return await action();
  } finally {
    const { code } = await dash.line.ask(`rm -r '${BUSY}'`, { seconds: 10 }).catch(() => ({}));
    if (code !== 0) dash.log('The iDrive stays reserved for this program until its next restart');
  }
}

module.exports = { alone };
