# DriveDash

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-dark.svg">
  <img src="docs/images/logo-light.svg" alt="DriveDash logo" height="72">
</picture>

**For BMW owners with an iDrive 4 (NBT Classic) screen who want real gauges in it, without a phone or a tablet.**

![The dashboard in the car, with the engine idling](docs/images/dashboard-car.jpg)

DriveDash runs on the car's own head unit, as a page under **Vehicle information**. It has a live engine dashboard and
a timer for acceleration and braking.

*The three pictures with the car around the screen are photos, straightened and with their contrast raised. The others
are drawn on a PC with example values.*

> [!WARNING]
> **Hobby project, use it at your own risk.** It installs software on your car's head unit, and it has run on **one car
> only**. Its alarms are rules of thumb and no replacement for the car's own warnings.
>
> **Never run `/sbin/shutdown` on the head unit.** It causes a boot lock that only disconnecting the battery clears.

## The pages

### Dashboard

Engine and road speed, gear, torque, power, boost with its target, wastegate, ignition with the retard of each
cylinder, mixture, fuel rail and oil pressure, the temperatures of oil, coolant, gearbox, intake air and exhaust,
battery voltage, slope and learned octane. The flag button shows the
highest and lowest values of the session:

![The highest and lowest values of a drive](docs/images/session-car.jpg)

*The third button in this photo is Diagnosis, which comes later.*

![The dashboard while cruising](docs/images/my-dashboard.png)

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

## What has been seen on the car

| Part | State |
|---|---|
| Dashboard, its values and reading while another page is shown | driven with |
| Chrono: its pictures and the detection of runs | driven with |
| Alarms | no real fault has tested them |
| Installer for Windows | driven with |

## Coming later

- **Diagnosis:** the faults of the car's control units on a page of their own, and an engine check that compares the six
  cylinders at idle.
- **Head-up display:** an engine speed bar and the directions of Google Maps in the factory head-up display.

![A first look at the head-up display](docs/images/hud-preview.gif)

*By day and in the evening. A preview drawn on a PC with an example route; the speed is the car's own.*

## Which car

| | |
|---|---|
| Car | BMW 435i F32, 2014 |
| Engine | N55B30 with DME MEVD17.2 |
| Head unit | NBT Classic (iDrive 4), software G14024I, with SSH access |
| Coding | `REMOTE_HMI` turned on in HU_NBT; without it iDrive loads no app. Leave `TERMINAL_UI` as it is: [myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps) reports black screens after coding it |

**Other BMWs with the same head unit:** engine and road speed, torque, gear, oil and coolant temperature come from iDrive
itself and should work there too, but nobody has tried it. The other values are read from the DME with identifiers that
belong to this engine. On another one they can be missing or **mean something else**, so do not trust them there before
they are adapted, in [`values.hpp`](apps/my-dashboard/reader/values.hpp). NBT Evo, CIC, EntryNav and later
generations are not supported.

## What it does to the car

- It adds one folder with the app to the head unit. Removing the app deletes it, with your best times and the event
  register.
- It asks the engine control unit for values with read requests, one at a time.
- With the head-up display on, it sends pictures to the instrument cluster, which shows them and keeps nothing.
- **It writes nothing to any control unit:** no coding, no setting, and no fault is cleared.
- **Restart iDrive** in the installer sends the head unit the restart request that workshops use.

## Install

1. Download `DriveDash-Installer-0.1.0.exe` from the releases of this repository and start it. It is one file and
   installs nothing on the PC. Windows may show a blue "Windows protected your PC" screen, because the program is new
   and not signed. If you downloaded it from this page, press **More info**, then **Run anyway**.
2. Turn the ignition on, connect the ENET cable, type the root password of your iDrive and press **Connect**.
3. Tick **I install it at my own risk**, press **Install**, then **Restart iDrive**.
4. **Leave the ignition on for two minutes after the restart.** If it goes off earlier, DriveDash disappears from the
   menu the next time. Nothing is broken: install it again and wait the two minutes.
5. Open **Vehicle information**, then **DriveDash**, and leave it on the screen for 30 seconds.

The iDrive needs SSH access before this; the installer does not unlock it. When your iDrive has other software than the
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

Ideas, reports from other cars and pull requests are welcome. What you send comes in under the same license.

BMW and iDrive are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW.

## Credits

Thanks to [Kammelleon](https://github.com/Kammelleon). DriveDash began on top of
[myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps), and without it there would be no page of one's own in
this iDrive.
