// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// draws what the installer says and sends back what is pressed
/* global units */
const at = id => document.getElementById(id);
const QUIET_S = 90;  // the iDrive picks its address while it starts, and a call in that time can spoil it
const ORDER = ['connect', 'ready', 'restarting'];
let view = {};
let restartedAt = 0;

const run = (name, values = {}) => window.drivedash.run(name, values);
const install = more => run('install', { accepted: at('accepted').checked, units: units.now, ...more });

// the same sheet shows the details of this run and the licenses
function read(title, text, more = false) {
  at('about').textContent = title;
  document.querySelector('#lines pre').textContent = text;
  at('chromium').hidden = !more;
  if (!at('lines').open) at('lines').showModal();
}

// what the car has now, and the one thing to do next
function next({ dash, change }) {
  if (!dash) return {};
  if (dash.restartRequired) {
    return { title: 'Restart to finish', act: 'restart',
      text: 'DriveDash is turned off. After the restart, connect again to delete its files.' };
  }
  if (change === 'installed') {
    return { title: 'DriveDash is installed', act: 'restart',
      text: 'Restart the iDrive to load it. The screen goes dark for a moment.' };
  }
  if (!dash.installed) {
    return { title: 'Ready to install', act: 'install', text: 'Keep the ignition on until it is done.' };
  }
  if (!dash.flags.armed || dash.flags.disabled) {
    return { title: 'DriveDash is not running', act: 'install', there: true,
      text: 'The last install or start did not finish. Install it again.' };
  }
  return { title: 'DriveDash is on the car', act: 'install', there: true,
    text: 'Install it again to update it: best times and drives stay. Remove deletes them from the car.' };
}

function drawReady() {
  const { title = '', text = '', act = '', there = false } = next(view);
  at('title').textContent = title;
  at('next').textContent = text;
  at('software').textContent = view.same ? 'Same iDrive software as the test car' :
    'Different iDrive software, not tested';
  at('software').className = view.same ? 'mark' : 'mark other';
  at('agree').hidden = act !== 'install';
  at('act').textContent = act === 'restart' ? 'Restart iDrive' : there ? 'Install again' : 'Install';
  at('act').dataset.act = act;
  at('act').disabled = Boolean(view.busy) || (act === 'install' && !at('accepted').checked);
  at('remove').hidden = at('fetch').hidden = !there;
}

function drawRestart() {
  const left = Math.ceil(QUIET_S - (Date.now() - restartedAt) / 1000);
  const removed = view.change === 'removed';
  at('wait').textContent = left > 0 ? 'Restarting, ' + left + ' s' : 'The iDrive should be back';
  at('after').textContent = removed ? 'Connect again to delete the last files.' :
    'Open Vehicle information, then DriveDash, and leave it on the screen for 30 seconds. You can unplug the cable.';
  at('again').disabled = left > 0;
  at('again').textContent = removed ? 'Connect and finish' : 'Connect again';
}

// how far it is, from 0 to 1, or nothing when that is not known
function part({ progress }) {
  if (progress?.checked) return progress.checked / progress.total;
  return progress?.total ? progress.copied / progress.total : null;
}

function doing({ busy, progress }) {
  if (busy === 'connect') return progress?.checked ? 'Searching the whole network' : 'Looking for the iDrive';
  if (busy === 'restart') return 'Sending the restart';
  if (busy === 'remove') return 'Turning it off';
  if (busy === 'drives') return 'Copying the drives to this PC';
  return progress?.step === 'copy' ? `Copying, file ${progress.copied} of ${progress.total}` : 'Checking the iDrive';
}

function drawProgress() {
  const box = at('progress');
  box.hidden = !view.busy;
  if (!view.busy) return;
  const known = part(view);
  box.querySelector('.bar').classList.toggle('open', known === null);
  box.querySelector('i').style.width = known === null ? '' : Math.round(known * 100) + '%';
  box.querySelector('p').textContent = doing(view);
}

// a command of the head unit says nothing to most people; the whole text is in the details
function plain(error) {
  if (error.startsWith('DriveDash cannot run')) return error.split('\n')[0] + ' Details has the reason.';
  if (error.length <= 170 && !error.includes('\n')) return error;
  return 'The iDrive did not accept a command. Details has the whole message.';
}

function draw(fresh) {
  if (fresh.step === 'restarting' && view.step !== 'restarting') restartedAt = Date.now();
  // each car takes its own yes
  if (fresh.step === 'ready' && view.step !== 'ready') at('accepted').checked = false;
  view = fresh;
  document.body.dataset.step = view.step;
  for (const item of document.querySelectorAll('.steps li')) {
    const difference = ORDER.indexOf(item.dataset.for) - ORDER.indexOf(view.step);
    item.className = difference ? (difference < 0 ? 'done' : '') : 'on';
  }
  for (const button of document.querySelectorAll('main button')) button.disabled = Boolean(view.busy);
  at('cancel').hidden = !view.searching;
  at('cancel').disabled = false;
  at('error').hidden = !view.error;
  at('error').textContent = plain(view.error ?? '');
  at('version').textContent = view.version;
  if (at('lines').open && at('about').textContent === 'Details') read('Details', view.lines.join('\n'));
  if (view.step === 'ready') drawReady();
  if (view.step === 'restarting') drawRestart();
  drawProgress();
}

at('connect').addEventListener('submit', event => {
  event.preventDefault();
  run('connect', { password: at('password').value, host: at('host').value, port: Number(at('port').value) });
});
at('cancel').addEventListener('click', () => run('cancel'));
at('accepted').addEventListener('change', drawReady);
at('act').addEventListener('click', () => {
  if (at('act').dataset.act === 'restart') run('restart');
  else if (view.same) install();
  else at('other').showModal();
});
at('anyway').addEventListener('click', () => { at('other').close(); install({ otherSoftware: true }); });
at('back').addEventListener('click', () => at('other').close());
at('remove').addEventListener('click', () => run('remove'));
at('leave').addEventListener('click', () => run('leave'));
at('again').addEventListener('click', () => run('leave'));
at('details').addEventListener('click', () => read('Details', view.lines.join('\n') || 'Nothing yet.'));
at('licenses').addEventListener('click', async () => {
  const { text, more } = await window.drivedash.licenses();
  read('Licenses', text, more);
});
for (const name of ['repo', 'chromium']) at(name).addEventListener('click', () => window.drivedash[name]());
at('close').addEventListener('click', () => at('lines').close());
at('copy').addEventListener('click', () => {
  navigator.clipboard.writeText(document.querySelector('#lines pre').textContent);
});

window.drivedash.onView(draw);
window.drivedash.view().then(draw);
setInterval(() => { if (view.step === 'restarting') drawRestart(); }, 500);
