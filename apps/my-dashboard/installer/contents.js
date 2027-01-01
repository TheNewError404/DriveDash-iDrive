// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what DriveDash puts on the head unit, and what its programs write next to it
const NAME = 'MyDashboard';

module.exports = {
  folder: '/var/opt/hmi/data/rw/Plugins/' + NAME,
  pageLog: '/fs/ram3/my-dashboard-page.log',
  // iDrive loads the page that this file names, so it is copied last and deleted first
  entry: NAME + '.manifest',
  files: ['lib' + NAME + '.so', NAME + '.xml', NAME + '_ALL_Texts.zip', NAME + '_ALL_Images.zip', 'nbt_dash',
    'nbt_hud_solo'],
  // the page is built once for each of these, and those files of it differ: the ones of us lie in a folder us
  units: ['metric', 'us'],
  measured: ['lib' + NAME + '.so', NAME + '.xml', NAME + '_ALL_Images.zip'],
  programs: ['lib' + NAME + '.so', 'nbt_dash', 'nbt_hud_solo'],
  // draws in the head-up display until it is asked to end, and clears it then
  drawing: 'nbt_hud_solo',
  // there while that program may start with the car; the second one tells it of a crash of its own
  switches: ['hud-solo-on'],
  marks: ['hud-solo-mark'],
  // from earlier versions: an update deletes it
  old: ['nbt_sport'],
  // the page starts only with this one there
  armed: 'armed',
  // how the page's earlier starts went: a new version has to prove itself again
  starts: ['attempt', 'disabled', 'proven', 'active', 'displayed'],
  // the driver's own: an update keeps them, a removal deletes them
  kept: ['events.txt', 'events-old.txt', 'chrono.txt', 'chrono-us.txt', 'background-off', 'background-trial',
    'background-proven',
    'hud-off', 'hud-solo.txt', 'drives-off', 'track-on', 'chrono-trial', 'chrono-proven', 'chrono-again', 'chrono-off',
    ...Array.from({ length: 8 }, (_, slot) => `drive-${slot}.csv`)],
};
