# One picture of every kind of thing. python tests/look.py out.png
import sys; from emu import *
d = DS(); S = [d.shot()]; d.tap('start', .5)
def add(t=.7): d.run(t); S.append(d.shot()); print(len(S) - 1, d.state(), d.cost())
add(); d.hold('a', 3); add(.1); d.hold('', .1)
d.foot(196 + 9, .2, 143 + 9, .7); add(1); d.foot(248, 60, 143, .7); add()
d.plane(0, 972, 0, 300, 1.57); add(); d.plane(0, 300, 80, -40, .3); add()
d.boat(1, 330, 440, 1.57); add(); d.foot(330, .2, 440, 3.1); add(); d.room(0, -1886, 206); add(1.5)
d.go(9, i=1); add(.4); sheet(S, sys.argv[1])
