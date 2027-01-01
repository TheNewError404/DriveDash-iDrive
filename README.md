<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-dark.svg">
    <img src="docs/images/logo-light.svg" alt="DriveDash" height="72">
  </picture>
</h1>

<p align="center">
  <b>Real gauges in your BMW's own screen, without a phone or a tablet.</b><br>
  For the iDrive 4 (NBT Classic)
</p>

<p align="center">
  <a href="https://github.com/TheNewError404/DriveDash-iDrive/releases/latest"><b>Download</b></a> ·
  <a href="#new-in-02">New in 0.2</a> ·
  <a href="#will-it-run-on-my-bmw">Will it run on my BMW?</a> ·
  <a href="#install">Install</a> ·
  <a href="#with-apps-from-others">With other apps</a> ·
  <a href="#what-it-does-to-the-car">What it does to the car</a>
</p>

![The dashboard in the car, with the engine idling](docs/images/dashboard-car.jpg)

DriveDash runs on the car's own head unit, as a page under **Vehicle information**.

<table>
  <tr>
    <td width="44%"><a href="#dashboard"><img src="docs/images/part-dashboard.png" alt="The dashboard"></a></td>
    <td><b><a href="#dashboard">Dashboard</a></b><br>
    What the engine is doing, live on one page: boost against its target, oil pressure, mixture, the ignition of
    each cylinder and every temperature. Four alarms turn the panel red and say what is wrong.</td>
  </tr>
  <tr>
    <td width="44%"><a href="#chrono"><img src="docs/images/part-chrono.png" alt="Chrono after a pull and a braking"></a></td>
    <td><b><a href="#chrono">Chrono</a></b><br>
    Put your foot down and the clock starts by itself. 0–100, 80–120, 100–200 km/h, or 0–60 and 60–130 mph,
    and your braking distances, with the curve of each run, the G forces and your three best.</td>
  </tr>
  <tr>
    <td width="44%"><a href="#head-up-display"><img src="docs/images/part-hud.png" alt="The head-up display in the evening"></a></td>
    <td><b><a href="#head-up-display">Head-up display</a></b> · new<br>
    Engine speed, gear and the next turn of Google Maps on the windscreen, drawn like the car's own signs: white
    by day, orange in the evening.</td>
  </tr>
  <tr>
    <td width="44%"><a href="#your-drives-on-the-pc"><img src="docs/images/part-drives.png" alt="A drive in the installer"></a></td>
    <td><b><a href="#your-drives-on-the-pc">Your drives on the PC</a></b> · new<br>
    Your last eight drives on one line of time. Find the moment, see what boost, mixture and temperatures did,
    and take it all to Excel.</td>
  </tr>
  <tr>
    <td width="44%"><a href="#track-mode"><img src="docs/images/part-track-mode.png" alt="The words Track mode on the dashboard"></a></td>
    <td><b><a href="#track-mode">Track mode</a></b> · new<br>
    For hard driving: at full load it watches the mixture, the fuel rail and the oil pressure more closely, so
    their alarms come sooner.</td>
  </tr>
  <tr>
    <td width="44%"><a href="#us-units"><img src="docs/images/part-us-units.png" alt="The dashboard in mph, °F and psi"></a></td>
    <td><b><a href="#us-units">US units</a></b> · new<br>
    mph, °F, psi and lb-ft on every page, and a Chrono that times 0–60 and 60–130. You choose them in the
    installer.</td>
  </tr>
</table>

> [!WARNING]
> **Hobby project, use it at your own risk.** It installs software on your car's head unit, and I can test it
> **on my own car only**. Its alarms are rules of thumb and no replacement for the car's own warnings.
>
> **I make it alone, in my free time.** I work on it when I have the time and feel like it, not continuously, and on the
> features that interest me. I cannot promise to answer every request or to fix what I cannot test.

> [!IMPORTANT]
> **Do you also use apps from other people on this iDrive?** The engine control unit answers one app at a time. While an app
> from somebody else that reads the engine is on the screen, DriveDash lets it go first and
> **stops reading boost, oil pressure, mixture and the like**. That is meant to be so and no fault of either app, and it
> comes back by itself.
> [What goes on and what pauses](#with-apps-from-others).
>
> **With DriveDash, the radio, the navigation, the phone and Android Auto nothing pauses.**
>
> **The alarms of DriveDash show on its own page only**, never over another one.

## New in 0.2
### Head-up display

The engine speed and the gear in the factory head-up display, and the next turn while Google Maps guides in Android Auto.
In the evening it turns orange, as the car's own signs do.

<p align="center">
  <img src="docs/images/hud-preview.gif" width="640" alt="The head-up display on the way to a motorway exit, by day and in the evening">
</p>

On the windscreen of my car, with the engine off. The speed is the car's own:

![A real photo of the head-up display on the windscreen: the bar of the engine speed and the gear](docs/images/hud-car.jpg)

The speed and the warnings stay the car's own. A box in the settings turns it off.

> [!IMPORTANT]
> **The turns need Android Auto installed on the iDrive itself**, as software that runs on the head unit. With an external
> module, one of the boxes wired between the iDrive and the screen that bring their own Android Auto, DriveDash cannot
> read the turns.
>
> **The engine speed and the gear do not depend on Android Auto.** They work all the same: with an external module, and
> without any Android Auto.

<details>
<summary>A motorway exit and a roundabout, side by side</summary>

![The head-up display by day and in the evening](docs/images/head-up-display.png)

</details>

### Your drives on the PC

The car keeps your last eight drives. The installer copies them to the PC and shows them on one line of time: point at a
moment to read it, drag to look closer.

![A whole drive in the installer](docs/images/installer-drives.png)

- **Save as CSV** makes a table for Excel, with names, units and the signs of your country
- The best times of Chrono and the seconds around each alarm are there too
- **A drive holds no position, and nothing leaves your PC.** A box in the settings turns the writing off

<details>
<summary>More pictures: boost, power, temperatures, table and alarms</summary>

![The boost of a drive against its target](docs/images/installer-turbo.png)

| Power, torque and the forces on the car | Temperatures |
|---|---|
| ![The power of a drive](docs/images/installer-power.png) | ![The temperatures of a drive](docs/images/installer-temperatures.png) |

| The same drive as a table | The seconds around an alarm |
|---|---|
| ![A drive as a table](docs/images/installer-table.png) | ![The seconds around an alarm](docs/images/installer-alarm.png) |

*The drive and the alarm in these pictures are invented.*

</details>

### Track mode

At full load it reads the mixture, the fuel rail and the oil pressure more often, and their alarms come sooner with them.
It is off until you turn it on:

1. Open **DriveDash** on the iDrive and press the **OPTION** button beside the knob.
2. Choose **DriveDash settings**.
3. Tick **Track mode: faster readings at full load**.

Back on the dashboard **Track mode** stands in red between the gear and the boost. It stays on, also after a restart, until
you untick the box.

![A pull in third gear with the track mode on](docs/images/track-mode.gif)

### US units

mph, °F, psi and lb-ft, everywhere:

| Dashboard | Chrono |
|---|---|
| ![The dashboard in mph, °F, psi and lb-ft](docs/images/us-dashboard.png) | ![Chrono with a pull from 0 to 60 mph and a braking in feet](docs/images/us-chrono.png) |

**To get them**, choose **mph, °F, psi** beside **Units** in the installer, then press **Install**:

<p align="center">
  <img src="docs/images/installer-units.png" width="560" alt="The installer with the US units chosen">
</p>

- **Chrono has intervals of its own:** 0–60, 0–100, 50–70, 60–100 and 60–130 mph, and the feet from 100, 80, 70, 60 and
  40 mph to a standstill
- **The drives on the PC** change with one click, and so does their CSV
- **To change your mind**, choose the other units and install again. Your drives stay, and so do the best times of both

### More engines

DriveDash now asks the car which engine it has and reads only what that one knows:
[see if yours is there](#will-it-run-on-my-bmw).

## Dashboard

| Group | Values |
|---|---|
| **Engine** | engine speed, torque, power, gear, road speed |
| **Turbo** | boost with its target, wastegate |
| **Ignition** | advance, and the retard of each cylinder |
| **Fuel** | mixture and fuel rail with their targets, learned octane |
| **Oil and temperatures** | oil pressure; oil, coolant, gearbox, intake air and exhaust |
| **Car** | throttle, brake, battery voltage, slope of the road |

The **flag** button shows the highest and lowest values of the session:

![The highest and lowest values of a drive](docs/images/session-car.jpg)

*The third button in this photo is Diagnosis, which comes later.*

An **alarm** turns the panel red and says what is wrong. It shows on this page only: behind another page it is kept for the PC,
and behind [an app from others that reads the engine](#with-apps-from-others) it is not noticed at all.

| Full load | Alarm |
|---|---|
| ![Values at full load](docs/images/full-load.png) | ![The panel turns red with the alarm's name](docs/images/alarm.png) |

A value that is missing shows a dash, never a guess. The [app's README](apps/my-dashboard/README.md) lists where every
value comes from. The units are km/h, °C, bar and Nm, or
[mph, °F, psi and lb-ft](#us-units).

## Chrono

There is nothing to press. Accelerate hard or brake hard, and Chrono times it by itself, also while another page is shown.

![Chrono with a pull and a braking](docs/images/chrono.png)

- **Acceleration:** 0–100, 0–200, 60–100, 80–120 and 100–200 km/h, or [in mph](#us-units)
- **Braking:** the metres from 200, 130, 100, 80 and 60 km/h to a standstill
- **The whole run:** its curve, the peak power, the G forces and the slope of the road
- **Fair results only:** a run downhill or with a short run-up is shown, but does not count as a best

Press the **flag** button and your three best of each interval are there, with how close they are to each other:

![The best runs of Chrono, after a press on the flag button](docs/images/chrono-best.png)

They stay in the car, and the installer brings them to the PC:

![The best times of Chrono on the PC](docs/images/installer-times.png)

<details>
<summary>Chrono in the car</summary>

![Chrono in the car, after a run from 100 to 200 km/h](docs/images/chrono-car.jpg)

</details>

*Pictures with the car around the screen, and the one on the windscreen, are real photos. The others are made on a PC with example values.*

## With apps from others

| On the screen | DriveDash |
|---|---|
| **DriveDash**, the radio, the navigation, the phone, **Android Auto** | reads and records everything |
| An app from somebody else that does not read the engine | the same |
| **An app from somebody else that reads the engine**, such as gauges, a battery page or a fault reader | **steps aside** until you leave that app |

**Why:** the engine control unit answers one app at a time, so one of the two has to wait. The app you are looking at goes
first. With DriveDash on the screen, that is DriveDash.

While it has stepped aside:

| Goes on | Pauses |
|---|---|
| the head-up display: engine speed, gear and turns | boost, oil pressure, mixture, fuel rail, ignition |
| Chrono still times your runs, but they do not count as a best, as the slope of the road is missing | gearbox, intake air and exhaust temperatures |
| the same drive on the PC: engine speed, gear, road speed, torque, oil and coolant temperature | the same drive on the PC: the columns of all these stay empty for that time |
| **the car's own warnings**, which do not depend on DriveDash | keeping the alarms for the PC |

**When it comes back,** without pressing anything:

- **You open DriveDash:** after some 10 to 20 seconds, the time the other app needs to let go
- **You open anything else:** mostly within a minute, and some two minutes after a fault reader
- **You go from DriveDash straight to such an app:** the whole recording can stop for up to a minute first

**If an app from somebody else shows no values,** it may not tell DriveDash that it is there. Press **OPTION**, choose
**DriveDash settings** and untick **Keep reading behind other pages**. Chrono and the recording then work only while
the DriveDash page is open.

## Will it run on my BMW?

**If it has an iDrive 4 (NBT Classic), you can try it.**

| Your car has | DriveDash shows |
|---|---|
| **Petrol:** N55, S55, N20, N26, N13, B38, B48, N63TU, S63TU | all or most of the engine's values |
| **Diesel:** N47, N57 | fewer of them |
| **Any other engine** | engine and road speed, torque, gear, oil and coolant temperature, which come from iDrive itself |
| **NBT Evo, CIC, EntryNav or later** | nothing, they are not supported |

I develop and test it on my own car, a BMW 435i F32 of 2014 with the N55. The other engines are prepared from data and
tried on a PC only, so values can be missing or wrong there.

**What the iDrive needs**

- **SSH access.** The installer does not unlock it.
- **`REMOTE_HMI` turned on** in HU_NBT; without it iDrive loads no app. Leave `TERMINAL_UI` as it is: black screens have
  been reported after coding it.
- **Other software than mine** (G14024I) can be tried: the installer says so and asks first, and it stops when that
  software lacks something DriveDash needs.

### What to expect from each engine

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

On an engine that is not in this list the engine's own values show dashes instead of wrong numbers. The colours and the
shift lights are those of the N55, and the head-up display stays off when it is missing or of another size.

The engine control unit of my car is a DME MEVD17.2.

<details>
<summary><b>What has been seen on my car</b></summary>

| Part | State |
|---|---|
| Dashboard, its values and reading while another page is shown | driven with |
| Chrono: its pictures and the detection of runs | driven with |
| Head-up display, with the turns of Google Maps | driven with |
| Writing down the drives, and the track mode | driven with |
| Installer for Windows | driven with |
| Alarms | no real fault has tested them |
| Other engines than the N55 | tried on a PC only |

</details>

## Install

You need a Windows PC, an ENET cable and the root password of your iDrive.

1. Download `DriveDash-Installer-0.2.1.exe` from the
   [latest release](https://github.com/TheNewError404/DriveDash-iDrive/releases/latest) and start it. It is one file and
   installs nothing on the PC.
2. Turn the ignition on, connect the cable, type the password and press **Connect**.
3. Choose the units, tick **I install it at my own risk**, press **Install**, then **Restart iDrive**.
4. **Leave the ignition on for two minutes after the restart.**
5. Open **Vehicle information**, then **DriveDash**, and leave it on the screen for 30 seconds.

![The installer, before it connects to the car](docs/images/installer-connect.png)

> [!CAUTION]
> **Never run `/sbin/shutdown` on the head unit.** It causes a boot lock that only disconnecting the battery clears.

| If | Then |
|---|---|
| **You have an older version** | press **Install** over it: your best times and drives stay |
| **Windows says "Windows protected your PC"** | the program is new and not signed. If you downloaded it from this page, press **More info**, then **Run anyway** |
| **DriveDash is gone from the menu** | the ignition went off within the two minutes. Nothing is broken: install it again and wait |
| **You want the other units** | choose them and press **Install again**: your best times and drives stay |
| **Boost or oil pressure show a dash after another app** | wait some 20 seconds: [that app had the engine control unit](#with-apps-from-others) |
| **You want to remove it** | press **Remove**, then **Restart iDrive**, and connect once more: that deletes the files |

The settings are on the iDrive, under **OPTION**, **DriveDash settings**.

## What it does to the car

- **It writes nothing to any control unit:** no coding, no setting, and no fault is cleared.
- It adds one folder with the app to the head unit. Removing the app deletes it, with your best times, your drives and
  the event register: press **Get the drives** first.
- It asks the engine control unit for values with read requests, one at a time, and
  [lets the app on the screen go first](#with-apps-from-others).
- With the head-up display on, it sends pictures to the instrument cluster, which shows them and keeps nothing.
- **Restart iDrive** in the installer sends the head unit the restart request that workshops use.

## Coming later

What I am working on, without dates.

| Part | What it will do |
|---|---|
| **Diagnosis** | The faults of 24 control units in one list on the iDrive: what each one means, its date and its kilometres, the active ones first. It can clear them too, after a question |
| **Engine health** | The six cylinders compared at idle, with their misfires, the water pump, the fuel rail and the mixture |
| **MHD** | For an N55 flashed with a MHD MultiMap: see which map is in use and change it from the iDrive, with the exhaust flap and the maximum cooling. Off from the start |
| **Chrono in the head-up display** | The time of a pull, and the gap to your best, while it goes on |

## For developers

<details>
<summary><b>How it works</b></summary>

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

</details>

<details>
<summary><b>Build it yourself</b></summary>

You need Windows with the QNX SDP 6.5.0, Python 3 with Pillow, Node.js 21 or newer, and two libraries copied from your
own head unit into `local/hmi-libs`: `libAppFramework.A.so` and `libCoreFramework.A.so`. They belong to BMW and are not
included.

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

`build.py` makes the page twice, for metric and for US units. With `DASH_UNITS=us` in the environment the pictures show the
US ones.

Checks before a commit, after `build.py` has run once:

```sh
python -B tools/check/compile_dashboard.py
npm test
```

</details>

## License

DriveDash is under the [PolyForm Noncommercial License 1.0.0](LICENSE). In short:

- **You can** use it, change it, for example for your own car, and share it for free, also with your changes.
- **When you share it**, pass on the license and the `Required Notice` line in [NOTICE.md](NOTICE.md), which names the
  author and links here.
- **You cannot** sell it, install it for money, or use it to sell or advertise a product or a service.

You can send ideas, reports and pull requests, without a promise that they go in. What you send comes in under the same
license.

BMW and iDrive are trademarks of BMW AG. This project is not affiliated with or endorsed by BMW or MHD.

## Credits

Thanks to [Kammelleon](https://github.com/Kammelleon). DriveDash began on top of
[myNBT-iD4-Apps](https://github.com/Kammelleon/myNBT-iD4-Apps), and without it there would be no page of one's own in
this iDrive.
