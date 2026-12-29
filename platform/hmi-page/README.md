<!-- SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -->
# The page in iDrive

What an app needs to be a page of the NBT's iDrive, without knowing what it shows. `apps/my-dashboard` is the example.

| File | What it does |
|---|---|
| `framework.hpp` | iDrive's own classes, as the head unit's libraries have them |
| `page`, `drawing.cpp` | which page is shown, drawing, and going on behind other pages, all on one beat |
| `beat` | the clock: calls the page on iDrive's own thread |
| `trial` | turns a page off that brought iDrive down in its first minutes |
| `notice` | the message of the first start |
| `car_data`, `message.hpp` | the car's own data: messages, questions, and the numbers in them |
| `helper` | the program beside the page |
| `files` | marks that outlive a restart, and the log |

An app derives from `hmi::Screen`, describes itself in an `hmi::Layout`, defines `hmi::files`, and exports
`pluginAppInfo`. The page calls the screen under one lock, except for `paint()`.

**What iDrive demands**

- It draws at most 60 images on a page and drops the rest without a word.
- Models are changed on its own thread only, and a call can take a while, so no lock is held meanwhile.
- Its messages are dated with the clock of day. When that is set back they lie there, so the beat sends another one.

**When something goes wrong**

- `attempt` is there during the first two minutes of an installation, and during its first twenty seconds of drawing.
  A start that finds it writes `disabled`, and the page stays off until it is installed again.
- The same happens when iDrive's program starts again without a restart of the head unit.
- A file `drivedash-off.txt` on a USB stick keeps the page off when the stick is in while iDrive starts.
