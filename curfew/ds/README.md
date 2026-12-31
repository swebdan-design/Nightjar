# Nightjar Curfew for Nintendo DS

The browser concept next door, rebuilt in C as a real DS game. An original setting: the city of Hallowmere, the Sexton, and his own cars, aircraft and boats. It is separate from the Nightjar DS game and shares only its sound-chip driver.

**Build:** `./build.sh` (needs Docker) makes `nightjar-curfew.nds`. `BAKE=1 ./build.sh` first remakes the city, art and pits from the browser version (needs Node and Playwright).

| Button | Driving, flying, sailing | On foot |
|---|---|---|
| Pad | steer; up and down climb and dive | walk and turn |
| A / B | go / brake | jump, then open the cape / run |
| X | the machine's own trick | camera |
| Y | get out | get in, open a door, ring a bell, call a car |
| R | slide, roll, or camera in a boat | throw a line to a roof |
| L | shoot | shoot |
| Select / Start | toll / field book | the same |

Touch the lower screen to pick a machine or set a mark on the map. Aircraft take off only from the runways at Merrow Field but land anywhere. Boats are at the dock.

**How it is drawn:** the 3D chip draws the city nearest first, up to about 1,400 quads, with outlines and fog. It draws less when it cannot hold 30 frames a second. Sky, rain, pits and text are tile layers. Photographs are captured from the screen and last until you switch off; the pages you have filled are saved.

**Left out of the DS version:** the street events of the browser game, mirrors that show traffic behind, and the light shafts.

**Tests:** `./build.sh test`, then `python tests/tour.py drive|air|boat|foot|pages0|pages1|pages2` and `python tests/monkey.py 1` (py-desmume, pillow).
