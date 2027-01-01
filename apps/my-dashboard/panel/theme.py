# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the dashboard's colours and the places that the backdrop and the models share
from ids import US
from ink import pitch, width_of

# the units as they are written, and the decimal places of the boost
SPEED_UNIT, TORQUE_UNIT, HEAT, PRESSURE = ("mph", "lb-ft", "\u00b0F", "psi") if US else ("km/h", "Nm", "\u00b0C", "bar")
BOOST_PLACES = 1 if US else 2

WHITE = "#ffffff"      # the numbers, which the eye has to find first
M_BLUE, LIGHT, LINE = "#1c69d4", "#81c4ff", "#3a4453"
RED = "#e7222e"
AMBER, GREEN, COLD = "#f2a33c", "#4fd37c", "#7fd0ff"
CALM = "#c8404a"      # the words of the track mode, quieter than the red of an alarm
HOT = "#ff4850"       # a red number, lighter than the M red to stand out while the panel is red
INK = "#d8e0e9"       # the names, a clear step quieter than the numbers
UNIT = "#b3beca"
TRACK = "#3b4655"     # what is not lit: a glance has to find the scale at zero too, also by day
ICON = "#d3deea"

# iDrive repeats the page's last column from 1037 on, seen on the car; the layouts of BMW's own pages (property 26)
# change nothing there, and a page that goes on to the OPTION sign (kind 3) begins 191 pixels further right.
PANEL_WIDTH, HEIGHT = 1034, 396
ORIGIN = 4, 8     # the panel's corner in the coordinates of the page
SCREEN = 94, 76   # and on the screen
LEFT, RIGHT = 1, PANEL_WIDTH - 1
MIDDLE = (LEFT + RIGHT) // 2
MAIN_WIDTH = 690      # what split screen leaves; the layer beside it goes away there
SIDE_LEFT = PANEL_WIDTH - 1024  # that layer is no wider than the images iDrive is known to draw

# the bar of the engine speed: three images side by side, so that few pixels change with it
RPM_BAR = (LEFT, 0, RIGHT - LEFT, 14)  # x, y, width, height
RPM_TILT, RPM_GAP = 5, 3
RPM_SCALE = 32        # baseline of the thousands

# one quiet line under it, no larger than the tiles' numbers: engine speed, torque, gear, power, speed
TOP_BASE = 86
LARGE, MEDIUM, END_NAME, UNIT_GAP = 67, 67, 30, 8  # the numbers, their units and the gap between the two
RPM_RIGHT = LEFT + 4 * pitch(LARGE)
SPEED_RIGHT = RIGHT - width_of(SPEED_UNIT, END_NAME) - UNIT_GAP
GEAR_BOX = (MIDDLE - 29, TOP_BASE - 51, 58, 56)
GEAR_BASE, GEAR_SIZE = TOP_BASE, 65

# the track mode, between the gear and the arc
TRACK_BOX, TRACK_BASE, TRACK_SIZE = (MIDDLE - 56, TOP_BASE + 6, 112, 27), TOP_BASE + 27, 25

# eight tiles in two columns, read the same way in both: symbol, name, number and beside it the unit
TOP, ROW, TILE = 118, 69, 280
COLUMNS = LEFT, RIGHT - TILE
NUMBER_BASE, NAME_BASE = 56, 46      # below the tile's top
UPPER_BASE, UNDER_NAME_BASE = 32, 59  # a name with a second line, the target or the kind of maximum, and that line
NAME_SIZE, SMALL = 40, 26
SYMBOL = 54
NAME_LEFT = SYMBOL + 6  # from the tile's left edge
VALUE = TILE - round(width_of("bar", SMALL)) - 3  # where every number ends, so that they stand in one line
TARGET_SIZE, TARGET_ROOM = 32, 41
TARGET_LEFT = NAME_LEFT + width_of("TGT", SMALL) + 5
# four digits of a rail target leave no room for the name before them
RAIL_LEFT, RAIL_ROOM = (NAME_LEFT, 60) if US else (TARGET_LEFT, TARGET_ROOM + 6)
SIDE_NAME, SIDE_NAME_BASE = 35, TOP + 21  # the names between the tiles
THIRD = TOP + 2 * ROW + NUMBER_BASE       # the line of the third tiles, which goes on between them

# boost
ARC_OUTER, ARC_INNER = 103, 88
ARC_CENTRE = MIDDLE, TOP + ARC_OUTER + 2
ARC_START, ARC_SWEEP, ARC_GAP = 150, 240, 1.7
BOOST_SIZE, BOOST_BASE, BOOST_NAME = 94, ARC_CENTRE[1] + 37, ARC_CENTRE[1] - 41
# the target and the wastegate side by side under the arc, together as wide as it is
UNDER_BASE, UNDER_SIZE, UNDER_NAME, UNDER_UNIT, UNDER_GAP = THIRD, 40, 31, 25, 24

# between the tiles and the arc: the pedals on one side, the ignition opposite
SIDE = (LEFT + TILE + MIDDLE - ARC_OUTER) // 2 + 1
PEDAL, PEDAL_TOP, PEDAL_HEIGHT, PEDAL_WIDTH = SIDE, TOP + 32, 91, 20
PEDAL_BASE, PEDAL_SIZE = TOP + 155, 36
BRAKE_BOX = (SIDE - 37, THIRD - 25, 74, 31)

# ignition: advance, a column per cylinder, retard
IGNITION = LEFT + RIGHT - SIDE
IGNITION_SIZE, ADVANCE_BASE, RETARD_BASE = 51, TOP + 66, THIRD
RETARD_NAME = TOP + 149
BARS_LEFT, BARS_TOP, BAR_PITCH, BAR_WIDTH, BAR_STEP = IGNITION - 43, TOP + 78, 15, 11, 6

# the strip at the bottom: battery, slope and fuel quality on the line of the lowest tiles, as large as the pair over
# them and closer to each other than to the tiles; a text without them stands higher, and an alarm covers all
STATUS_BOX = (MIDDLE - 192, TOP + 194, 384, 79)
STATUS_BASE = TOP + 253
STRIP_BASE, STRIP_SIZE = TOP + 3 * ROW + NUMBER_BASE, UNDER_SIZE
BANNER = (MIDDLE - 132, TOP + 207, 264, 62)


# left edge of each digit of a number that ends at right, the last digit first; point: the digits after the point
def cells(right, size, count, point=0):
    step, room = pitch(size), width_of(".", size, True)
    return [right - (i + 1) * step - (room if point and i >= point else 0) for i in range(count)]


# where the point of such a number begins
def point_at(right, size, point):
    return right - point * pitch(size) - width_of(".", size, True)


# a number of three digits and its unit, centred together: where the number ends
def in_line(centre, unit):
    return centre + (3 * pitch(MEDIUM) - UNIT_GAP - width_of(unit, END_NAME)) / 2


BOOST_RIGHT = MIDDLE + (3 * pitch(BOOST_SIZE) + width_of(".", BOOST_SIZE, True)) / 2
# under it the pair is centred: where the target's number ends, and where the wastegate's name and number begin
UNDER_NUMBER = 3 * pitch(UNDER_SIZE) + width_of(".", UNDER_SIZE, True)
UNDER_NAMES = [width_of(name, UNDER_NAME, spacing=0.3) + 7 for name in ("TGT", "WG")]
UNDER_WIDTH = sum(UNDER_NAMES) + UNDER_NUMBER + UNDER_GAP + 2 * pitch(UNDER_SIZE) + 3 + width_of("%", UNDER_UNIT)
UNDER_TARGET = MIDDLE - UNDER_WIDTH / 2 + UNDER_NAMES[0] + UNDER_NUMBER
WASTEGATE_NAME = UNDER_TARGET + UNDER_GAP
WASTEGATE_LEFT = WASTEGATE_NAME + UNDER_NAMES[1]
# halfway between the engine speed's unit and the gear, and as far on the other side
TORQUE_CENTRE = (RPM_RIGHT + UNIT_GAP + width_of("rpm", END_NAME) + GEAR_BOX[0]) / 2
POWER_CENTRE = 2 * MIDDLE - TORQUE_CENTRE
