// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the program: one window, and the car behind it
const { BrowserWindow, Menu, app, dialog, ipcMain, shell } = require('electron');
const { existsSync, readFileSync, writeFileSync } = require('node:fs');
const { dirname, join, resolve } = require('node:path');
const { garage } = require('./car');
const { driveTable, timesTable } = require('./drives/csv');
const { Shelf } = require('./drives/shelf');
const { inUnits } = require('./drives/units');
const { Session } = require('./session');

const ROOT = join(__dirname, '..');
const PAYLOAD = app.isPackaged ? join(process.resourcesPath, 'payload') : join(ROOT, 'build/payload/my-dashboard');
const PACKAGES = ['ssh2', 'asn1', 'bcrypt-pbkdf', 'safer-buffer', 'tweetnacl'];
const RUNTIME = dirname(process.execPath);
const CHROMIUM = join(RUNTIME, 'LICENSES.chromium.html');
// the packed program carries it under the longer name
const ELECTRON = join(RUNTIME, app.isPackaged ? 'LICENSE.electron.txt' : 'LICENSE');
const REPO = 'https://github.com/TheNewError404/DriveDash-iDrive';
const OWN = `Copyright (C) 2026 Luca - TheNewError404\n${REPO}\n\n` +
  'Free to use, change and share for any noncommercial purpose, without any warranty.';
// another folder can be named with --drives=FOLDER
const shelf = new Shelf(app.commandLine.getSwitchValue('drives') || join(app.getPath('documents'), 'DriveDash'));
let window;

const session = new Session({
  garage: garage(),
  payload: action => action(PAYLOAD),
  shelf,
  version: app.getVersion(),
  changed: () => { if (window && !window.isDestroyed()) window.webContents.send('view', session.view()); },
});

// the licenses of everything in the program; those of Chromium are a page of their own
function licenses() {
  const texts = [['Notices', 'NOTICE.md'], ['PolyForm Noncommercial License 1.0.0', 'LICENSE'],
    ['Electron', ELECTRON],
    ...PACKAGES.map(name => [name, `node_modules/${name}/LICENSE`])];
  // the name takes the place of the file's own title
  const read = file => readFileSync(resolve(ROOT, file), 'utf8').replace(/^# .*\s+/, '');
  const page = ([name, file]) => `${name}\n${'='.repeat(name.length)}\n\n${read(file)}`;
  return [`DriveDash\n=========\n\n${OWN}`, ...texts.map(page)].join('\n\n\n');
}

function open() {
  window = new BrowserWindow({
    width: 1200, height: 720, minWidth: 900, minHeight: 640, show: false, backgroundColor: '#07090d',
    title: 'DriveDash Installer', icon: join(__dirname, 'window/icon.ico'),
    titleBarStyle: 'hidden', titleBarOverlay: { color: '#00000000', symbolColor: '#a9b4c2', height: 34 },
    webPreferences: {
      preload: join(__dirname, 'preload.js'), sandbox: true, contextIsolation: true, nodeIntegration: false,
    },
  });
  // the window shows its own page and nothing else
  window.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
  window.webContents.on('will-navigate', event => event.preventDefault());
  // a copy or a restart is not left half done
  window.on('close', event => {
    if (!['install', 'remove', 'restart'].includes(session.view().busy)) return;
    event.preventDefault();
    session.show({ error: 'Wait until this is done, then close.' });
  });
  window.once('ready-to-show', () => window.show());
  window.loadFile(join(__dirname, 'window/index.html'));
}

// a drive, an alarm or the best times as a file for a spreadsheet, where the user wants it
async function save(id, units) {
  const locale = app.getSystemLocale();
  const drive = id === 'times' ? null : inUnits(shelf.open(id), units);
  const text = drive ? driveTable(drive, locale) : timesTable(shelf.list().times, locale);
  const name = drive ? `${drive.cause ?? 'Drive'} ${drive.title ?? ''}`.trim().replaceAll(':', '-') : 'Best times';
  const { canceled, filePath } = await dialog.showSaveDialog(window, {
    defaultPath: join(app.getPath('documents'), `DriveDash ${name}.csv`),
    filters: [{ name: 'CSV', extensions: ['csv'] }],
  });
  if (!canceled) writeFileSync(filePath, text);
}

// only the page of this window is answered
const handle = (name, action) => ipcMain.handle(name, (event, ...values) => {
  if (event.senderFrame !== window.webContents.mainFrame) throw new Error('Not this window.');
  return action(...values);
});

function start() {
  Menu.setApplicationMenu(null);
  handle('view', () => session.view());
  handle('run', (name, values) => session.run(String(name), values));
  handle('drives', () => shelf.list());
  handle('drive', (id, units) => inUnits(shelf.open(id), units));
  handle('save', save);
  handle('folder', () => shell.openPath(shelf.folder));
  handle('licenses', () => ({ text: licenses(), more: existsSync(CHROMIUM) }));
  handle('repo', () => shell.openExternal(REPO));
  handle('chromium', () => shell.openPath(CHROMIUM));
  open();
}

if (app.requestSingleInstanceLock()) {
  app.on('second-instance', () => { window.restore(); window.focus(); });
  app.on('window-all-closed', () => { session.leave(); app.quit(); });
  app.whenReady().then(start);
} else app.quit();
