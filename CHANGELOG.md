# Changelog

## 0.2.1 - 2027-01-01

- Apps from others: while one that reads the engine is on the screen, DriveDash now leaves the connection to each of them,
  also to apps that are newer than DriveDash and to fault readers. Before, it knew five by name, and others could stay
  without values. The drive goes on with the car's own data meanwhile

## 0.2.0 - 2027-01-01

- Head-up display: a bar for the engine speed, the gear, and the turns of Google Maps while Android Auto guides, with a
  box in the settings to turn it off. It stays off on a car whose head-up display is missing or of another size
- Drives: the car keeps the last eight, and the installer copies them to the PC, shows them as charts and saves them as
  CSV, with the best times of Chrono and the seconds around each alarm; a box in the settings turns the writing off
- Track mode: a box in the settings, off from the start, for more frequent readings of the mixture, the rail and the
  oil pressure at full load. Its name stands between the gear and the boost while it is on
- US units: mph, °F, psi and lb-ft on the dashboard, in Chrono and for the drives on the PC, chosen in the installer.
  Chrono has intervals of its own in mph, with the brakings in feet, and keeps their best times apart
- Other engines: the reader asks the engine control unit which one it is and reads only what that one has. Known are the
  N55, S55, N20, N13, B38, B48, N63TU, S63TU, N47 and N57; only the N55 was tried on a car

## 0.1.0 - 2026-12-29

The first public version.

- Dashboard: live values from iDrive's car data and from the engine control unit, with targets for boost, mixture and
  rail pressure, the retard of each cylinder, battery voltage, slope and learned octane
- Session maxima on the flag button, four alarms and a cold engine reminder, and an event register that keeps the
  seconds around an alarm
- Chrono: times acceleration and braking by itself and keeps the best three of each interval
- Installer for Windows: finds the iDrive, installs, restarts and removes, and warns when the software is different
- Goes on reading while another page or Android Auto is shown, with a setting to turn it off
- The address of the project under OPTION, the version and the author in the settings below it
