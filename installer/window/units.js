// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the units that the user has chosen, for the next install and for the drives on this PC; kept for the next start
const units = { now: localStorage.getItem('units') === 'us' ? 'us' : 'metric' };

// a distance in kilometres, as it is written
const way = km => units.now === 'us' ? [(km / 1.609344).toFixed(1), 'mi'] : [km.toFixed(1), 'km'];

function drawUnits() {
  for (const button of document.querySelectorAll('[data-units]')) {
    button.setAttribute('aria-pressed', String(button.dataset.units === units.now));
  }
}

for (const button of document.querySelectorAll('[data-units]')) {
  button.addEventListener('click', () => {
    units.now = button.dataset.units;
    localStorage.setItem('units', units.now);
    drawUnits();
    document.dispatchEvent(new Event('units'));
  });
}
drawUnits();
