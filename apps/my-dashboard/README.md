<!-- SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -->
<!-- what DriveDash shows, where its values come from, and how to change and install it -->

# DriveDash for NBT Classic

A second instrument panel for BMWs with an iDrive 4 (NBT Classic). Open **Vehicle information → DriveDash**. It is developed
and tested on a 435i F32 (N55, DME MEVD17.2); [other engines](#other-engines) lists what the rest can show.

![DriveDash, drawn by panel/preview.py](../../docs/images/my-dashboard.png)

| Area | Shows |
|---|---|
| Top | Engine speed as a bar and a number, torque, gear, power, road speed |
| Left | Oil temperature, oil pressure, coolant, gearbox oil (**ATF**) |
| Beside the arc | Throttle in percent, and a brake lamp that is red while the pedal is pressed |
| Middle | Boost with a 1.5 bar arc, a white mark and a blue number (**TGT**) for the boost the DME asks for, and beside it how far the wastegate is open (**WG**) |
| Ignition | Advance (**Timing**), a column for the retard of each cylinder, the largest retard (**Corr**) |
| Right | Intake air (**IAT**), exhaust temperature in the downpipe (**EGT**), fuel rail pressure and air to fuel ratio, both with their target in blue |
| Bottom | Battery voltage, the slope of the road and the learned fuel quality (**RON**); in the slope's place the superknocks once one was counted |

- The **flag** button switches between live values and the **session maxima**: highest engine speed, road speed,
  torque, power, boost, temperatures and rail pressure, lowest oil pressure, lowest fuel quality
  (**RON**, in the advance's place), and at full load the leanest mixture and each cylinder's largest retard. They
  stay until the head unit restarts. The oil pressure counts from five seconds after the engine's
  start, so it is usually the one at idle; it is red only if it was too low for the alarm below.
- The **stopwatch** button under the flag opens [Chrono](#chrono), which times pulls and brakings.
- **Track mode** stands in a quiet red between the gear and the boost while its box in the settings is ticked.
- The engine speed's bar is white up to 4000 rpm, light blue, blue from 4830 and red from 5500. From 5600 rpm all but
  the white part flashes, and the number is red. While the oil is below 80 °C the bar is amber from 4500 rpm to the red.
- **Super knock** counts the superknock (pre-ignition) events the DME records after the dashboard first reads its
  counters. A new one raises an alarm, then the count stays in red in the slope's place until the head unit restarts.
  Without one the live view shows the bottom row alone. The session maxima also show **0**, when the counters were read in
  the last 20 s and show no new one, and **–**, when they were not. The small ignition corrections of normal knock
  control are not counted: the DME's knock flag `4A36` changes with every combustion, too fast for a read now and then.
- The battery voltage comes from the sensor on the battery's terminal and has no colours: BMW's alternator control
  lets it move between about 12 and 15 V, so no fixed limit would tell a fault.
- The fuel rail turns amber below 40 bar with the engine running; idle holds about 50 bar.
- With iDrive's split screen on, the engine speed's number, torque, gear, the left tiles, the pedals, boost and the
  bottom line stay.
- The page draws ten times a second and shows the engine speed in steps of 10 rpm.
- In the battery's place, **DME ···** means that the page waits for the reader and **DME Off** that nothing came for
  12 s. The DME values then show dashes and the rest keeps working. They come back by themselves once the DME wakes;
  after losing the MOST link, open the page again.

## Alarms

An alarm writes its name on a red banner under the boost. The number behind it turns red with the first bad read, so it
can be red for a moment without an alarm. For the first three seconds the panel is red as well, and the live values come
back if the session maxima were open. The name stays for five seconds after the cause has gone. If there are several,
the first of this list is shown:

| Alarm | Cause |
|---|---|
| OIL PRESSURE | below 1.0 bar above 2000 rpm, two reads in a row |
| SUPER KNOCK | the DME counted a new superknock |
| LEAN MIXTURE | at full load the AFR is 1.0 or more above its target, three reads in a row |
| FUEL PRESSURE | at full load the pressure is more than 20% below its target, two reads in a row |

- Full load is the accelerator at 70% or more above 2000 rpm, for at least a second in one gear.
- These limits are rules of thumb, not given by BMW, and no real fault has tested them. A value that shows a dash
  raises no alarm, so no alarm is not proof that all is well.
- **COLD ENGINE** is a reminder and not an alarm: light blue, without red. It appears with the oil below 50 °C above
  3000 rpm or 250 Nm, and from 50 to 80 °C above 4500 rpm or 350 Nm.
- Temperatures raise no alarm, their number changes colour: oil amber from 125 °C and red from 140, coolant from 112 and
  118, gearbox oil from 110 and 120, intake air from 50 and 70, downpipe from 850 and 950.
  Light blue means still cold: oil and coolant below 70 °C, gearbox oil below 50.

## Chrono

The page behind the stopwatch button times pulls and brakings, starts by itself and does so on every page, also while
Chrono is not shown. On the left the last pull, on the right the last braking, in the middle the road speed, the force
on each side of the car and the slope. While a run goes on the middle shows its time or its way, and the distance from
the best one at the same speed.

- **Pull:** begins with the accelerator at 80% or more for 0.3 s, at any speed, and ends when it is let go or the
  brake is pressed. Timed are 0-100, 0-200, 60-100, 80-120 and 100-200 km/h, all that the pull covers.
- **Braking:** begins with 0.45 g for 0.2 s, at any speed. Measured are the metres of 60-0, 80-0, 100-0, 130-0 and
  200-0 km/h. It counts to a standstill only: letting the pedal go, or rolling with less than 0.15 g, ends it.
- In US units the intervals are 0-60, 0-100, 50-70, 60-100 and 60-130 mph, and 40-0, 60-0, 70-0, 80-0 and 100-0 mph in
  feet. They are timed on their own, not converted, and their best are in `chrono-us.txt`.
- The three best of each interval are kept in `chrono.txt`, over restarts and updates, and Chrono's **flag** button shows
  them. **Uninstalling the app deletes it.**
- A run is shown always, but is one of the best only if it is fair: a run-up of at least 10 km/h under full throttle (5
  km/h for a braking), and a road that falls no more than 1.5% in a pull or rises no more than 1.5% in a braking.
  Otherwise a badge says **Short run-up**, **Downhill**, **Uphill** or **No slope**.
- From a standstill the clock starts after the first foot (30 cm), as on a drag strip and as the one foot rollout of
  GPS timers does. From the very first movement 0-100 is some 0.3 to 0.5 s longer. `rollout` in `chrono/spans.hpp` sets it.
- To clear the best runs tick the box in the settings behind **OPTION**. Unticking it brings them back until a new one
  is made.
- The times come from the road speed of the car data server. On the road it turned out to be cut down to whole km/h and
  renewed every half second, so the force on the car, which comes ten times a second, tells how the speed went in
  between. On simulated drives with such data 0-100 and 100-200 were 0.06 s off at most, and the way of 100-0 0.6 m. On
  recorded drives 80-120 was within 0.06 s and 60-100 within 0.09 s of the car's finer speed on its MOST bus. How true
  that speed itself is only a GPS timer can tell.
- The pictures of this page are drawn on the head unit. During the first 20 seconds a mark in the app's folder stands
  for them: when iDrive restarts by itself then, Chrono is off until the next installation and the dashboard stays on.

## The event register

When something goes wrong the page writes the moment down: date and time, then a table with a row every half second,
from ten seconds before to five seconds after. Nothing of it shows on the panel, and the DME is asked for nothing more.
A shortened example:

```
2026-12-22 18:04:31  FUEL PRESSURE
     s  km/h   rpm gear  gas% brake   Nm  boost target  wg%   afr target  rail target
  -0.5   118  4210    4   100     0  452   0.78   0.80   35  12.3   12.1   171    190
   0.0   121  4330    4   100     0  455   0.79   0.80   30  12.4   12.1   149    190  < FUEL PRESSURE
   0.5   124  4450    4   100     0  441   0.79   0.80   30  12.9   12.1   142    190
```

- The full table goes on with oil pressure, the temperatures of oil, coolant, gearbox, intake air and downpipe, the
  advance (`timing`), the retard of the six cylinders (`corr1` to `corr6`), the fuel quality, the battery voltage,
  the superknocks counted, the G forces (right and accelerating are positive) and the slope. A dash is a value that was missing. A
  DME value can be as old as on the panel.
- `<` marks the row in which a cause began. The causes are the four alarms and COLD ENGINE, and once they have lasted a
  second: boost short of its target with the wastegate shut, the fuel rail under 40 bar, a retard of 6 degrees or more
  at full load, and a temperature in red. An alarm that comes back within ten seconds, or another cause within a minute,
  makes no new entry.
- It works while the page is shown or reads in the background. Without the DME it goes on with the car's own data, and with dashes for the rest.
- `nbt_dash` keeps the register in `events.txt` in the app's folder, so it survives a restart and an update. At 256 kB,
  some forty entries, the file becomes `events-old.txt` and replaces the one before. **Uninstalling the app deletes them.**
- `nbt_dash` adds a line of its own when a DME value that had come fails, with the raw value or the refusal, and one
  when it is back, at most ten lines for each identifier until it restarts:
  `2026-12-24 15:10:03  DME 4436 out of its range, raw=65535`
- Date and time are the head unit's own.

## The drives

While the engine runs, `nbt_dash` writes a row every half second: the page's line about the car, then the values read
from the engine. The installer copies the drives to the PC, shows them as charts and saves them as a table for a
spreadsheet.

- They are in the app's folder as `drive-0.csv` to `drive-7.csv`, 2 MB each, about two and a half hours. A stop of ten
  minutes or a full file begins the next one, and the oldest makes room. Rows go to the disk every ten seconds, and
  nothing is written while less than 64 MB are free. **Uninstalling the app deletes them.**
- A drive has its date, the name of the engine and no position: neither the GPS nor the VIN is read.
- The numbers are the raw ones of the car's line and of `dme_record.hpp`; `installer/drives/columns.js` gives them
  their names and units. A value that was missing leaves its cell empty.
- It begins when the dashboard does: at once while its page is shown, and about a minute after the head unit's start
  behind other pages.
- **OPTION**, **DriveDash settings**, **Record the drives for the PC** turns it off and on, within a second. An update keeps
  the choice, and the drives that are there stay.

## Reading behind other pages

With the engine running the dashboard goes on while another page or Android Auto is shown: the maxima, the superknocks
and the event register cover the drive from the first minute on, and the page opens with its values. Nothing is drawn
meanwhile.

- It begins a minute after the head unit's start, once the engine has run for five seconds, and ends when it stops. With
  the engine off the car is asked for nothing, unless the page is shown. A new installation has to prove its start and
  its display first, so open the page once for half a minute.
- `nbt_dash` then sends a request every 400 ms, about half as many as in front, and at full load as many as in front.
  With two values in a request the advance and the retards need some six seconds more after the page opens.
- When the page of another app asks for the tunnel, `nbt_dash` leaves it within a second and tries again later. It knows
  such a page by the clock in `/fs/ram3/<app>-want`, whatever the app is called, and a fault reader by its
  `fault-codes.progress`, for two minutes after the last change and ten seconds after it goes away. Until it has the
  tunnel again the drive goes on with the car's own data. The page starts a new `nbt_dash` a minute after the last one at
  the earliest, so the drive can have a gap of that length when the other page opens soon after the dashboard.
- To turn it off, for example while another tool logs the DME, open the page, press **OPTION** and choose
  **DriveDash settings**: the box stays as it is until it is changed, also over a restart. Under the boxes stand
  the version and the address of the project.
- The first two minutes in a row after an installation are a trial, which starts again when the page is opened. If the
  head unit goes down in them with the engine running, also through a restart by hand, the box is empty from the next
  start on, until you tick it or install again. The notes in `my-dashboard-page.log` begin with **background** and say
  why the box is empty.

## Reading the ignition, the mixture and the wastegate

- The DME has no identifier for the knock correction itself, and this one turns a request for all six ignition angles
  down. So the reader asks for two angles at a time, of cylinders that fire one after the other. Both were put out
  within a few milliseconds, so their difference is a difference between the two cylinders and not a change of the
  engine's speed or load. Six such pairs go round the engine once, and from the six differences follows how far each
  cylinder stays behind the most advanced one: its **retard**.
- The six differences have to add up to nearly nothing. When they are more than 4.5 degrees off, as after a torque cut
  between two pairs, that round is not used, and after ten seconds without a good one the retards show dashes.
- A round takes about four seconds with three values in a reply and six with two, at full load about two and a half and
  four. A short retard can fall between two reads, or show smaller than it was.
- **Timing** is the higher of the two angles read last. When knock control takes the same angle from all six cylinders
  the retard stays at zero, and only a lower advance and the fuel quality tell.
- Small corrections while cruising are normal. What counts is full load, the accelerator at 70% or more above 2000 rpm.
  A gear rarely lasts for a whole round then, so the maximum view goes by single pairs: how far one cylinder stays
  behind its neighbour in the firing order. A pair counts when it was read at least a second after full load began and
  in one gear, and the next one has nearly the same advance. Amber from 3 degrees and red from 6 are rules of thumb from
  tuners, not limits given by BMW.
- **RON** is the fuel quality that the DME has learned from its knock control, not a measurement of what is in the tank.
  The scale ends at 98, so better fuel shows 98 too, and at 91 below. How fast it follows a new tank is not known, nor
  whether 98 can also be the value it starts with. It is read when the page opens, then about once a
  minute, at full load every two to three.
- **AFR** is lambda × 14.7. Stoichiometric is 14.7, and under full load the target is richer, so lower. In fuel cut the
  sensor reads air: the number goes up to 29.9 and there is no target. The target is shown from 10.0 to 16.0.
- **WG** is how far the wastegate is open, the valve that lets exhaust gas pass beside the turbine. Near 0% all the
  gas drives the turbo. It turns amber when the turbo gives all it has: 10% or less after three seconds of full load
  above 3000 rpm, and still 0.15 bar or more short of the boost target. The number is in steps of 5%.
- The rail pressure's target is in steps of 5 bar.
- The **slope** is the DME's own estimate, in percent as on a road sign: 1% is one metre up on a hundred. The wedge
  rises or falls to the right as the road does, and uphill is positive. From 10% on it is in whole numbers.

## Where the values come from

iDrive's car data server (CDS) delivers engine speed, road speed, torque, coolant and oil temperature, the gear,
the accelerator, the brake contact and the G sensor. Power is computed: torque × rpm / 7024. The **hp**
are metric ones (CV, PS), 1.4% more than the same power in British or American horsepower, which the page in US units
shows.

The gear comes from `driving.gear`: 1 is N, 2 reverse, 3 park and 5 to 12 the gears 1 to 8, as community projects
report it for other BMWs.

The rest is read from the DME by `nbt_dash` over the MOST diagnostic tunnel, read requests (service `0x22`) only,
one request at a time with a pause of 100 ms after each reply, the shortest that Boost and Torque offers on the same
tunnel. After a reply that did not come the pause is 150 ms until the reader restarts:

| DID | Value | Scaling of the raw value |
|---|---|---|
| `4205` | Boost pressure before the throttle, absolute | / 12.8 hPa |
| `4AB0` | Boost pressure the DME asks for, absolute | / 25.6 hPa |
| `4201` | Ambient pressure | / 25.6 hPa |
| `4436` | Oil pressure, absolute | 1 hPa |
| `580F` | Intake air temperature before the throttle, after the intercooler | × 0.75 − 48 °C |
| `4650` | Gearbox oil temperature | × 0.75 − 48 °C |
| `5896` | Downpipe temperature after the catalyst, computed by the DME (there is no sensor) | / 42.7 − 273.15 °C |
| `58EF` | Fuel rail pressure | × 0.005 bar |
| `5837` | Fuel rail pressure the DME asks for | × 0.005 bar |
| `5927` | Position of the electric wastegate, 93% with the engine off | / 2.56 % |
| `5889` | Lambda before the catalyst, `FFFF` while the sensor is off | / 4096 |
| `5816` | Lambda the DME asks for at the sensor | / 4096 |
| `5853` | Battery voltage | × 0.001 V |
| `4A49`, `4A4A`, `4A4C`, `4A4D`, `4A4E`, `4A4F` | Ignition angle by the place in the firing order, 1-5-3-6-2-4 | signed × 0.1° |
| `5776` | Learned fuel quality: 0 is RON 98, 256 would be RON 91 | count |
| `480D` | Slope of the road, estimated by the DME | 64° − × 0.05 |
| `4B10`–`4B15`, `4B20`–`4B22` | Superknock counters, shown as the Super knock count | count |

The reader asks for up to three identifiers in one request. Boost is in nearly every one, and the others take turns, the fast
ones more often. If the DME turns that down, or a group keeps getting no answer while one value alone does, it asks for
two, then one by one: all but the ignition still works, only slower. A group holds one value at most that has never been
answered, so when a group of a size that works fails, that value alone is given up and the others go on. If all its
values have come before, they only wait some seconds and are asked again in other groups. When the next group fails too,
the reader asks for fewer at once.

At full load the page says so in its demand, and the reader changes its turns: the mixture, the rail pressure and the
ignition come more often, the gearbox, the battery and the fuel quality wait.

| Seconds between two reads, with a reply every 200 ms | Three values | full load | Two values | full load |
|---|---|---|---|---|
| Boost | 0.2 | 0.2 | 0.25 | 0.3 |
| Boost target, AFR | 1.1 | 1.4, 1.0 | 1.9 | 2.1, 1.5 |
| Slope | 1.7 | 3.8 | 2.8 | 5.8 |
| Rail and oil pressure | 2.3 | 1.9, 2.8 | 3.8 | 2.9, 4.2 |
| A round of the ignition | 3.7 | 2.5 | 6.1 | 3.7 |
| All superknock counters | 8 | 23 | 13 | 34 |

One by one, boost comes about twice a second, the mixture every three, rail and oil pressure every six. The
alarms then come that much later, and a short pull can be over before they do.

**Track mode**, a box in **DriveDash settings** that is empty from the start, changes the turns at full load once more:
the mixture, the rail pressure and the oil pressure come sooner, and with them their alarms. The DME does not answer
faster, so the room comes from the ignition angles, the slope, the wastegate and the temperatures of the intake air and
the exhaust. The boost target and the superknock counters do not get slower. Below full load nothing changes.

| Seconds between two reads at full load, usual → track mode | Three values | Two values |
|---|---|---|
| AFR | 1.0 → 0.6 | 1.4 → 1.1 |
| Rail pressure | 1.9 → 1.0 | 2.9 → 1.7 |
| Oil pressure | 2.7 → 1.7 | 4.1 → 3.0 |
| Boost target | 1.4 → 1.1 | 2.1 → 1.9 |
| One superknock counter | 2.5 → 2.1 | 3.7 → 3.7 |
| Wastegate | 2.7 → 2.9 | 4.1 → 5.2 |
| Slope | 3.8 → 5.5 | 5.8 → 9.7 |
| A round of the ignition | 2.4 → 3.6 | 3.6 → 4.8 |

These are simulated, with a reply every 200 ms.

When nothing answers, the reader waits 5 s and tries again, after six times 20 s. When the
link itself is lost, a new reader starts about a minute later. Boost and oil pressure are shown above ambient pressure. A
value that the DME has never given and refuses as unknown three times while it answers others is left out until the
reader restarts. One that is out of its range shows a dash and is asked again in its turn, so it comes back by itself.
The reader runs while the page is shown or reads in the background, and shares the tunnel lock of the other apps.

### Other engines

The reader first asks the DME which one it is (`F150`) and then reads only what that one has. The identifiers and their
scaling come from comparing the control units of the same years; **only the N55 has been tried on a car**.

| `F150` | Engine | What it reads |
|---|---|---|
| `0F1910` | N55 | everything, the car DriveDash was made on |
| `0F13F0` | N55, the first ones | no oil pressure, gearbox oil, RON, wastegate, ignition of single cylinders, super knock, slope |
| `0F1EA0` | S55 | no RON |
| `0F2220` | N55 in an Alpina | no oil pressure, wastegate |
| `0F1810` | N20, N26 | everything, with the retard of four cylinders |
| `0F17F0` | N13 | no RON, wastegate |
| `0F1D20`, `0F1D22` | B38, B48 | everything but the ignition |
| `0F1A10`, `0F1A20` | S63TU, N63TU | the master DME, no RON, wastegate, ignition |
| `0F1740`, `0F18A0`, `0F1920`, `0F17B0`, `0F17B4`, `0F17B8`, `0F17BC`, `0F1EF0`, `0F1F70`, `0F1F80`, `0F1F90`, `0F1FA0` | N47, N57 diesels | the table below |

| DID of the diesels | Value | Scaling of the raw value |
|---|---|---|
| `4841` | Boost pressure, absolute | × 0.09155 hPa, `0F1F..` × 0.15259 |
| `42C8` | Boost pressure asked for, absolute | × 0.09155 hPa |
| `4CF0` | Ambient pressure | × 0.03052 hPa |
| `4843` | Air after the intercooler | × 0.01 − 100 °C |
| `46F1` | Gearbox oil temperature | − 40 °C |
| `44F2` | Exhaust before the catalyst | × 0.03128 − 50 °C |
| `4748`, `4715` | Fuel rail pressure and its target, in the drives only, as the panel ends at 300 bar | × 0.04578 bar |
| `5242` | Battery voltage | × 0.001 V |

- An engine that is not in the list gets no questions: iDrive's own values go on, the others show dashes, and its number
  stands in `my-dashboard-reader.log` and in the drives. A report with that number helps to add it.
- A DME that answers but refuses `F150` three times is read as the N55.
- The colours, the shift lights and the alarms keep the limits of the N55, in `page/ids.hpp`.

## What the car has shown

Seen on the car: the reads through the head unit's MOST tunnel with the pause of 100 ms, some 300 replies a minute that
take 90 ms each, and two values in a request while ten, seven and four are refused; the gear in line with the instrument
cluster; the brake; the cold engine reminder; no alarm in normal driving; reading behind other pages; the
pictures of Chrono and the detection of runs; the question for the engine's number; writing the drives; the box of the
track mode; the head-up display with the turns of Google Maps.

Not seen yet:

- three values in one request;
- the targets and the wastegate at full load;
- that a lower wastegate number means more closed: it follows from the end positions that the DME has learned;
- the limits of the alarms, as no fault has tested them;
- how exact the slope is, how fast it follows the road and what a hard pull does to it;
- what counts as a superknock event, and whether the counters rise while driving or only later;
- the reader's pauses and retries while the DME sleeps;
- split screen, and the flashing at the shift point;
- the settings behind OPTION, with the version and the address;
- the event register: writing it on the head unit, and whether its clock gives local time or UTC;
- how true Chrono's times are, next to a GPS timer.

The logs are in `/fs/ram3` until the head unit restarts: `my-dashboard-page.log` and `my-dashboard-reader.log` record the
first texts and the first replies. A line **given up** names an identifier that the DME did not answer. Once a minute the
reader's log also has the number of replies and values, the most values in one reply, how long the replies took and the
pause. Lines with **probe** follow a few of the car's own values whose meaning is not known yet.

## The head-up display

`nbt_hud_solo` draws a bar for the engine speed and the gear in the factory
head-up display, and the next turn while Google Maps guides in Android Auto. The speed and the warnings stay the car's own.

- It starts with the head unit, and the bar comes on once the engine runs. It gives way to BMW's own navigation.
- The instrument cluster draws; the program sends it pictures over the MOST network and waits for each answer. It stores
  nothing there. At the first silence or fault it clears its picture and does not start again until you tick the box.
- Before the first picture it asks the cluster for the size of the drawing area. Without that area, or with another size,
  it draws nothing and turns itself off. Only the head-up display of the car in the main README has been seen so far.
- **OPTION**, **DriveDash settings**, **Head-up display** turns it off and on. An update keeps the choice.
- Its notes are in `hud-solo.txt` in the app's folder.

## Changing the dashboard

See the result on the PC first, without a car or the QNX toolchain (Python with Pillow):

```sh
python -B apps/my-dashboard/panel/preview.py
```

It writes a picture per situation to `build/my-dashboard/preview`. Give names to draw only those, and `--docs`
to renew the three in `docs/images`. The panel is set in Bahnschrift, a font that comes with Windows
and is not included.

| To change | Edit |
|---|---|
| Texts | `panel/art.py`, `panel/status.py`; for the event register `page/event_text.hpp`, for the settings `build.py` |
| Colours, drawing | `panel/theme.py`, `panel/art.py` (backdrop), `panel/gauges.py`, `panel/numerals.py`, `panel/status.py`, `panel/icons.py` |
| Places and sizes | `panel/theme.py`, `panel/layout.py` |
| Shift point (not below `rpm_red`'s segment), temperatures, boost scale, limits of the alarms | `page/ids.hpp` |
| What raises an alarm, and for how long | `page/judge.hpp`, `page/alarms.hpp` |
| Car values whose changes only go to the page's log | `page/probe.hpp` |
| What the event register keeps, and when | `page/events.hpp`, `page/event_text.hpp` |
| When a value changes colour | `page/draw.hpp`, `page/numbers.hpp`, `page/ignition.hpp` and their copy for the PC, `panel/rules.py` and `panel/cells.py` |
| When Chrono starts, what it times and what counts | `chrono/starter.hpp`, `chrono/spans.hpp`, `chrono/verdict.hpp` |
| How Chrono looks | `chrono/scene.hpp`, `chrono/wing.hpp`, `chrono/gauge.hpp`, `chrono/ring.hpp`; its characters `panel/letters.py` |
| What the head-up display shows | `hud/gauge.py`, `hud/tables.py`, `hud/painter.cpp`, `hud/road.cpp` |
| How often a value is read | `reader/plan.hpp` |
| Another engine, and its identifiers | `reader/engines.hpp`, `reader/values.hpp` |
| A new value | CDS: `page/feeds.hpp` (12 at most, all used) and `page/motion.hpp`. DME: `dme_record.hpp`, `reader/values.hpp`, `reader/plan.hpp`, `page/dme.hpp` and `page/live.hpp`. Then the drawing |

## Build and install

From the repository root with QNX SDP 6.5, the two Classic libraries in `local/hmi-libs`, Python with Pillow and
Node:

```sh
python -B apps/my-dashboard/build.py
python -B apps/my-dashboard/panel/test_panel.py
node apps/my-dashboard/installer/pack.js
node installer/tests/whole.js
```

The way onto the head unit is in the [main README](../../README.md#install). After the restart the page checks itself
for two minutes; keep the ignition on.

**Never run `/sbin/shutdown` on the head unit.** Restart it from the installer.

The app is under the [license](../../LICENSE) of the repository.
