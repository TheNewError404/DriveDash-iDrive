# DriveDash

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-dark.svg">
  <img src="docs/images/logo-light.svg" alt="DriveDash logo" height="72">
</picture>

**For BMW owners with an iDrive 4 (NBT Classic) screen who want real gauges in it, without a phone or a tablet.**

![The dashboard in the car, with the engine idling](docs/images/dashboard-car.jpg)

DriveDash runs on the car's own head unit, as a page under **Vehicle information**. It has a live engine dashboard, a
timer for acceleration and braking, and a rev bar with the directions of Google Maps in the factory head-up display.

*The three pictures with the car around the screen are photos, straightened and with their contrast raised. The others
are drawn on a PC with example values.*

> [!WARNING]
> **Hobby project, use it at your own risk.** It installs software on your car's head unit, and I can test it
> **on my own car only**. Its alarms are rules of thumb and no replacement for the car's own warnings.
>
> **I make it alone, in my free time.** I work on it when I have the time and feel like it, not continuously, and on the
> features that interest me. I cannot promise to answer every request or to fix what I cannot test.
>
> **Never run `/sbin/shutdown` on the head unit.** It causes a boot lock that only disconnecting the battery clears.

## Will it run on my BMW?

**If it has an iDrive 4 (NBT Classic), you can try it.** DriveDash asks the car which engine it has and reads only what
that one knows.

- **Petrol:** N55, S55, N20, N26, N13, B38, B48, N63TU and S63TU
- **Diesel:** N47 and N57, with fewer values
- **Any other engine:** engine and road speed, torque, gear, oil and coolant temperature still come from iDrive itself
- **Not supported:** NBT Evo, CIC, EntryNav and later generations

I develop and test it on my own car, a 435i with the N55. The other engines are prepared from data
and tried on a PC only, so values can be missing or wrong there.
[Which cars](#which-cars) has the details and what the iDrive needs.

## The pages

### Dashboard

Engine and road speed, gear, torque, power, boost with its target, wastegate, ignition with the retard of each
cylinder, mixture, fuel rail and oil pressure, the temperatures of oil, coolant, gearbox, intake air and exhaust,
battery voltage, slope and learned octane. The flag button shows the
highest and lowest values of the session:

![The highest and lowest values of a drive](docs/images/session-car.jpg)

*The third button in this photo is Diagnosis, which comes later.*

![The dashboard while cruising](docs/images/my-dashboard.png)

**Track mode**, a box in the settings, reads the mixture, the fuel rail and the oil pressure more often at full load. It is
off from the start, and its name stands between the gear and the boost while it is on.

An alarm turns the panel red and says what is wrong:

| Full load | Alarm |
|---|---|
| ![Values at full load](docs/images/full-load.png) | ![The panel turns red with the alarm's name](docs/images/alarm.png) |

### Chrono

Acceleration and braking are timed by themselves while you drive. It shows the last three, keeps the best three of each
interval, and draws the run, the forces and the slope of the road.

![Chrono in the car, after a run from 100 to 200 km/h](docs/images/chrono-car.jpg)

![Chrono with a pull and a braking](docs/images/chrono.png)

The address of this page stands on the iDrive too, under **OPTION**, above **DriveDash settings**.

A value that is missing shows a dash, never a guess. The [app's README](apps/my-dashboard/README.md) lists where every
value comes from.

### Head-up display

A bar for the engine speed and the gear in the factory head-up display, and the next turn while Google Maps guides in
Android Auto. In the evening it turns orange, as the car's own signs do. A box in the settings turns it off.

![The head-up display by day and in the evening](docs/images/head-up-display.png)

![The same on the way to a motorway exit](docs/images/hud-preview.gif)

*Drawn on a PC with an example route; the speed and the warnings stay the car's own.*

### Your drives on the PC

DriveDash writes down each drive on the car. The installer copies them to the PC and shows speed, boost against its
target, mixture, ignition and temperatures on one line of time: point at a moment to read it, drag to look closer.
A box in the settings behind **OPTION** turns the writing off.

![A whole drive in the installer](docs/images/installer-drives.png)

| Boost against its target, a closer look | Power, torque and the forces on the car |
|---|---|
| ![The boost of a drive against its target](docs/images/installer-turbo.png) | ![The power of a drive](docs/images/installer-power.png) |

| Temperatures | The same drive as a table |
|---|---|
| ![The temperatures of a drive](docs/images/installer-temperatures.png) | ![A drive as a table](docs/images/installer-table.png) |

| The best times of Chrono | The seconds around an alarm |
|---|---|
| ![The best times](docs/images/installer-times.png) | ![The seconds around an alarm](docs/images/installer-alarm.png) |

**Save as CSV** makes a table for Excel, with names, units and the signs of your country. The best times of Chrono and
the seconds around each alarm are there too. A drive holds no position and nothing leaves your PC.

*The drive, the times and the alarm in these pictures are invented.*

## What has been seen on my car

| Part | State |
|---|---|
| Dashboard, its values and reading while another page is shown | driven with |
| Chrono: its pictures and the detection of runs | driven with |
| Alarms | no real fault has tested them |
| Head-up display, with the turns of Google Maps | driven with |
| Writing down the drives, and the track mode | driven with |
| Other engines than the N55 | tried on a PC only |
| Installer for Windows | driven with |

## Coming later

- **Diagnosis:** the faults of the car's control units on a page of their own, and an engine check that compares the six
  cylinders at idle.
- **The speed limit in the head-up display.** Its sign is drawn, but where the car keeps the limit is not known yet:
  Google Maps does not send it to the car.

## Which cars

What your car needs:

| | |
|---|---|
| Head unit | NBT Classic (iDrive 4) with SSH access. With other software than mine the installer says so and asks first |
| Coding | `REMOTE_HMI` turned on in HU_NBT; without it iDrive loads no app. Leave `TERMINAL_UI` as it is: [myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps) reports black screens after coding it |

Engine and road speed, torque, gear, oil and coolant temperature come from iDrive itself, on every engine. The rest depends
on it:

| Engine | Expected | Tried |
|---|---|---|
| N55 (35i) | everything | **yes, on my car** |
| N55, the first ones | boost, mixture, fuel rail, intake and exhaust temperatures, battery | no |
| S55 (M3, M4) | everything but RON | no |
| N20, N26 (20i, 28i) | everything | no |
| N13 (16i, 18i) | everything but RON and wastegate | no |
| B38, B48 | everything but the ignition | no |
| N63TU, S63TU (50i, M5, M6) | boost, oil, mixture, fuel rail and temperatures | no |
| N47, N57 diesels | boost and its target, temperatures and battery | no |

On an engine that is not in this list the engine's own values show dashes instead of wrong numbers. The colours
and the shift lights are those of the N55, and the head-up display stays off when it is missing or of another size.

The car I test on: BMW 435i F32 of 2014, N55B30 with DME MEVD17.2, head unit software G14024I.

## What it does to the car

- It adds one folder with the app to the head unit. Removing the app deletes it, with your best times, your drives and
  the event register: press **Get the drives** first.
- It asks the engine control unit for values with read requests, one at a time.
- With the head-up display on, it sends pictures to the instrument cluster, which shows them and keeps nothing.
- **It writes nothing to any control unit:** no coding, no setting, and no fault is cleared.
- **Restart iDrive** in the installer sends the head unit the restart request that workshops use.

## Install

![The installer, before it connects to the car](docs/images/installer-connect.png)

1. Download `DriveDash-Installer-0.2.0.exe` from the releases of this repository and start it. It is one file and
   installs nothing on the PC. Windows may show a blue "Windows protected your PC" screen, because the program is new
   and not signed. If you downloaded it from this page, press **More info**, then **Run anyway**.
2. Turn the ignition on, connect the ENET cable, type the root password of your iDrive and press **Connect**.
3. Tick **I install it at my own risk**, press **Install**, then **Restart iDrive**.
4. **Leave the ignition on for two minutes after the restart.** If it goes off earlier, DriveDash disappears from the
   menu the next time. Nothing is broken: install it again and wait the two minutes.
5. Open **Vehicle information**, then **DriveDash**, and leave it on the screen for 30 seconds.

![The installer when DriveDash is on the car](docs/images/installer-done.png)

The iDrive needs SSH access before this, and the installer does not unlock it; the manager of
[myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps) can. When your iDrive has other software than the
car DriveDash was made on, the installer says so and asks before it goes on, and it stops
when that software lacks something DriveDash needs.

To remove the app, press **Remove**, then **Restart iDrive**, and connect once more: that deletes the files.

## Build

You need Windows with the QNX SDP 6.5.0, Python 3 with Pillow, Node.js 21 or newer, and two libraries copied from your own head unit
into `local/hmi-libs`: `libAppFramework.A.so` and `libCoreFramework.A.so`. They belong to BMW and are not included.

```sh
python -B apps/my-dashboard/build.py
python -B apps/my-dashboard/panel/test_panel.py
node apps/my-dashboard/installer/pack.js
```

Then the installer, a window made with Electron:

```sh
npm install
npm run dist
```

The pictures of the dashboard need neither a car nor QNX, only Windows and Python 3 with Pillow:

```sh
python -B apps/my-dashboard/panel/preview.py
```

Checks before a commit, after `build.py` has run once:

```sh
python -B tools/check/compile_dashboard.py
npm test
```

## How it works

```
engine control unit      --MOST diagnostic tunnel--> nbt_dash --RAM files--> page --> iDrive screen
the car's own data (CDS) --------------------------------------------------> page
```

- The **page** (`libMyDashboard.so`) is loaded by iDrive and changes the images on the screen ten times a second.
- **`nbt_dash`** reads the engine values that iDrive does not know.
- **`nbt_hud_solo`** sends the pictures of the head-up display to the instrument cluster.

```
apps/my-dashboard/    the app, under its internal name
  page/               the iDrive page in C++: values, alarms, event register
  chrono/             the timer and the pictures it draws on the head unit
  panel/              the drawing in Python: images, places, colours, previews
  reader/             the program that asks the engine control unit
  hud/                the program that draws in the head-up display
  installer/          what an installer needs to know about the app
installer/            the installer for Windows
platform/             shared code for iDrive pages and the MOST network
tools/                building and checking
docs/                 pictures
```

## License

DriveDash is under the [PolyForm Noncommercial License 1.0.0](LICENSE). In short:

- **You can** use it, change it, for example for your own car, and share it for free, also with your changes.
- **When you share it**, pass on the license and the `Required Notice` line in [NOTICE.md](NOTICE.md), which names the
  author and links here.
- **You cannot** sell it, install it for money, or use it to sell or advertise a product or a service.

You can send ideas, reports and pull requests, without a promise that they go in. What you send comes in under the same
license.

BMW and iDrive are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW.

## Credits

Thanks to [Kammelleon](https://github.com/Kammelleon). DriveDash began on top of
[myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps), and without it there would be no page of one's own in
this iDrive.
