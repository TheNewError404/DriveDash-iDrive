// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the functions a library of the head unit offers, from its dynamic symbol table
const HEADER = 40, SYMBOL = 16, DYNSYM = 11;

function offered(library) {
  if (library.readUInt32BE(0) !== 0x7F454C46 || library.readUInt16LE(18) !== 3) throw new Error('not an x86 library');
  const table = library.readUInt32LE(32), count = library.readUInt16LE(48);
  const field = (section, at) => library.readUInt32LE(table + section * HEADER + at);
  const symbols = [...Array(count).keys()].find(section => field(section, 4) === DYNSYM);
  if (symbols === undefined) throw new Error('no symbols');
  const names = field(field(symbols, 24), 16), from = field(symbols, 16), size = field(symbols, 20);
  const found = new Set();
  for (let at = from; at < from + size; at += SYMBOL) {
    // section 0 is for those the library itself takes from elsewhere
    if (library.readUInt16LE(at + 14) === 0) continue;
    const name = names + library.readUInt32LE(at);
    found.add(library.toString('latin1', name, library.indexOf(0, name)));
  }
  return found;
}

module.exports = { offered };
