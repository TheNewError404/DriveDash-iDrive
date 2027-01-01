# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# example values for the previews, in the page's units; gear is the glyph's number in page/ids.hpp, 4 the first gear
from ids import IDS

CRUISE = dict(rpm=2350, speed=107, gear=10, torque=214, boost=120, boost_target=140, wastegate=60, oil=96,
              oil_pressure=3200, coolant=92, gearbox=84, iat=31, exhaust=520, rail=78, rail_target=80, afr=147,
              afr_target=147, advance=285, retard=(0, 0, 10, 0, 0, 0), throttle=18, volts=142, ron=98, slope=6, knock=0)
PULL = dict(rpm=4870, speed=141, gear=8, torque=358, boost=940, boost_target=950, wastegate=22, oil=114,
            oil_pressure=4400, coolant=101, gearbox=101, iat=49, exhaust=792, rail=188, rail_target=190, afr=119,
            afr_target=118, advance=120, retard=(0, 0, 0, 15, 0, 0), throttle=100, volts=139, ron=98, slope=-4,
            knock=0)
SCENES = {
    "cruise": CRUISE,
    "attack": dict(rpm=5480, speed=152, gear=7, torque=402, boost=780, boost_target=940, wastegate=6, flat_out=True,
                   oil=128, oil_pressure=4600, coolant=109, gearbox=112, iat=58, exhaust=872, rail=168,
                   rail_target=170, afr=121, afr_target=118, advance=95, retard=(0, 15, 0, 45, 5, 0), throttle=100,
                   volts=138, ron=96, slope=-12, knock=0),
    "shift": {**PULL, "rpm": 5950, "speed": 107, "gear": 6},
    "shift-dark": {**PULL, "rpm": 5950, "speed": 107, "gear": 6, "blink": True},
    "cold": dict(rpm=1450, speed=33, gear=7, torque=96, boost=0, boost_target=0, wastegate=93, oil=42,
                 oil_pressure=4100, coolant=55, gearbox=18, iat=14, exhaust=210, rail=52, rail_target=50, afr=144,
                 afr_target=145, advance=140, retard=(0, 0, 0, 0, 0, 0), throttle=6, volts=145, ron=98, slope=124,
                 knock=0),
    # in fuel cut the lambda sensor reads air and the DME gives no target
    "braking": dict(rpm=4120, speed=94, gear=7, torque=0, boost=0, boost_target=0, wastegate=71, oil=112,
                    oil_pressure=3900, coolant=101, gearbox=99, iat=44, exhaust=610, rail=64, rail_target=60, afr=299,
                    advance=-50, retard=(0, 0, 0, 0, 0, 0), throttle=0, brake=True, volts=149, ron=98, slope=0,
                    knock=0),
    # without the reader the car's own data remain
    "nodme": dict(rpm=2100, speed=62, gear=8, torque=180, oil=92, coolant=88, throttle=22, dme=2),
    "maxima": dict(maxima=True, rpm=6980, speed=212, gear=8, torque=402, power=311, boost=960, oil=131,
                   oil_pressure=1900, coolant=110, gearbox=114, iat=61, exhaust=861, rail=198, afr=126,
                   retard=(15, 30, 10, 45, 20, 5), ron=95, throttle=40, volts=141, knock=2),
    "track": {**PULL, "track": True},
    # an alarm in its first seconds, the same one later, temperatures that only change colour, and the reminder
    "knock": {**PULL, "retard": (0, 15, 75, 30, 5, 0), "knock": 1, "alarm": IDS.alarm_knock, "red": True},
    "lean": {**PULL, "afr": 134, "afr_target": 119, "lean": True, "alarm": IDS.alarm_lean, "red": True},
    "lean-later": {**PULL, "afr": 134, "afr_target": 119, "lean": True, "alarm": IDS.alarm_lean},
    "oil-pressure": {**PULL, "oil_pressure": 700, "oil_low": True, "alarm": IDS.alarm_oil_pressure, "red": True},
    "fuel-rail": {**PULL, "rail": 131, "rail_target": 190, "starved": True, "alarm": IDS.alarm_rail, "red": True},
    "hot": {**PULL, "oil": 127, "coolant": 119, "gearbox": 113, "knock": 2},
}
SCENES["cold-hard"] = {**SCENES["cold"], "rpm": 4880, "speed": 71, "torque": 262, "throttle": 41, "boost": 310,
                       "boost_target": 330, "wastegate": 40, "alarm": IDS.cold_engine}
