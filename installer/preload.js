// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the few things the page can ask of the program
const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('drivedash', {
  run: (name, values) => ipcRenderer.invoke('run', name, values),
  view: () => ipcRenderer.invoke('view'),
  onView: draw => ipcRenderer.on('view', (_event, view) => draw(view)),
  drives: () => ipcRenderer.invoke('drives'),
  drive: (id, units) => ipcRenderer.invoke('drive', id, units),
  save: (id, units) => ipcRenderer.invoke('save', id, units),
  folder: () => ipcRenderer.invoke('folder'),
  licenses: () => ipcRenderer.invoke('licenses'),
  chromium: () => ipcRenderer.invoke('chromium'),
  repo: () => ipcRenderer.invoke('repo'),
});
