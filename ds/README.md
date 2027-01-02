# Nightjar for Nintendo DS

By Synth Centric.

A real `.nds` homebrew ROM, written in C with [BlocksDS](https://blocksds.skylyrac.net).

## A night (Play only)

A night starts in Luna at nine in the evening and lasts fifteen minutes. Three jobs out of seven, in any order, and a different three each night of the week. Each is on the map in a white square, and an arrowhead or a wedge at the edge of the picture shows the way.

| Job | What to do |
|---|---|
| Follow a car | Stay close enough to see where he goes, and far enough not to be seen |
| Catch the runner | He crosses the city by the roofs |
| The rifle case | One contract, one mark |
| The smuggler | A launch on the east river. Take a boat, get alongside and hold it there, or drop aboard |
| The night mail | Sweep a parcel off a roof from the air, then land with it at the airfield before they leave |
| The getaway | Stop beside him in any car, then drive. They are after him from the moment the door shuts |
| Three parcels | Three roofs on foot against the clock, by line, wing or wheel. No engines in the air |

- The smuggler, the mail and the parcels can be done without anyone noticing, and then they are banked on the spot.
- Every third night it snows: white streets, lawns and roofs, and tyres that hold half as well. On the City page, touch the word Rain to change it to Snow at any time.
- After the other jobs somebody comes looking: searchlights, then patrol cars, then a helicopter. The three triangles show how badly. Get out of the light and out of sight until they are gone, or go home to Luna. Loud things bring them too. Standing still in the light gets him caught, which costs that job and about an hour.
- Getting clean away banks the job. The night opens with everyone playing but the lead; the first job brings that in, and the others move the band on to its next part. Each job also marks a hidden vehicle on the map. The Mixer page can bring the lead in early.
- Two jobs earn a choice of upgrade at dawn: longer line, faster dive, one more nitro, a fourth round, or being forgotten sooner. Later nights are harder.
- Let go of R when the dots appear ahead of him: a clean release carries more speed, and linked ones add up. Keep Up held on landing and the speed carries into the run.
- Close under a wall, with nothing to swing from, hold R: the line goes straight up and pulls him to the edge.

The night number, upgrades and marked vehicles are saved. The hour and the jobs are not. Code: `arm9/night.c`.

## Play or Listen

The game asks at the start. **Play** has the rifle contracts, the races and a lighter band. **Listen** has free roam and all of the music, with no contracts and no races. X in the menu changes it.

The contracts begin at a rifle case on a roof, marked by a beam and a sight on the map: walk up and press Y. A fires, B zooms, R holds the breath, and the stylus aims. Three rounds, ninety seconds, six targets; hit a passer-by and the contract is void.

## Build

You need Node and Docker, nothing else:

    ./build.sh

This bakes the art from `../concept/`, synthesises the instrument samples, and writes `nightjar.nds`.

## Controls

The same buttons do the same kind of thing in everything he rides, flies or drives:

| Button | Always |
|---|---|
| D-pad | Steer, or walk |
| A | Go: boost, throttle, jump |
| B | Brake, or sprint on foot |
| R | The trick: whatever this vehicle does that no other can |
| Y | In and out: get in, land, stop, get out, go through a door, call something |
| X | The second thing: wheels, horn, whistle, drop to the street, back to the start |
| L | Turn the page on the touch screen |
| Select | Change the ink colour |
| Start | Menu |

| | Flying | On foot |
|---|---|---|
| D-pad | Steer | Run, or steer the glide or swing |
| A | Boost | Jump. Again in the air: open wings, fold wings. On a line: jump off |
| B | Brake | Sprint |
| R | Hold: turn hard | Hold: throw a line and swing. Let go on the way up to launch |
| L | Next page | Next page |
| Y | Land and get out | Beside the car: drive it. Beside the jet: get in. Anywhere else: call the jet |
| X | Drop to the street, or climb | Whistle for the Poorwill or the Hawkmoth |
| Select | Change ink colour | Change ink colour |
| Start | Menu | Menu |

The white corners ahead of the jet show where Y will land. Above the streets it prefers a flat roof.

The jet goes where it is pointed. Let go of the D-pad and it holds its heading and its height. The one help it gives is in a street: let go within a few degrees of straight and it settles straight. Touch the map and it flies to the mark, and says so; any touch of the D-pad takes over.

The pages (flight, synth, melody, album, mixer, city) sit on the touch screen while the flight goes on above, so the D-pad and buttons always fly and the stylus always tweaks. About, the last item in the menu, has three pages to read: Nightjar, Synth Centric and the music. L turns them, or touch a tab.

## Driving

The Dorhawk, his car, waits at a kerb and shows on the map as a small coupe, held at the edge when it is off the map. If he lands far from it, it is parked again a short walk away.

| | At the wheel |
|---|---|
| Left, right | Steer |
| A or up | Go |
| B or down | Brake, then reverse |
| R | Slide |
| Y | Stop and get out |
| X | Horn: traffic ahead gets moving |
| L | Next page |

The speed lever on the touch screen sets the top speed. With the stick centred the car straightens itself along the street. Walls, the embankment, traffic and the parked jet are solid; people jump clear. On foot, he can stand on the roof.

## The garage

One of each is hidden in the city. A `?` shows on the map when he is near one he has not found; after that it has its own mark, the find is saved, and Luna can send it down. Y beside a vehicle gets in; anywhere else Y calls the jet. A vehicle stays where he leaves it until he is far away, then goes home. The list, the homes and the handling are in `arm9/fleet.c`; the models are in `concept/garage.js`.

| | Good at | Its own trick |
|---|---|---|
| Dorhawk | A bit of everything | R slides |
| Poorwill | Tight gaps and pavements | R spins it right round and it keeps its speed. X, on foot, whistles it to him |
| Potoo | Pushing through traffic | Stopped, R throws him up to roof height |
| Hawkmoth | Any roof or ledge | A up, B down. Hold R to hang on a line under it, let go to launch. X whistles it over, and Y in mid-air has it catch him |
| Swift | Straight-line speed; needs a long way to stop | Hold R for wings: near top speed it lifts off the road and passes over the traffic. Hit something hard and he is thrown clear, high enough to glide |
| Frogmouth | Going through things | R fires a nitro burst, and cars ride up the nose and over the back. Two bursts, then it runs hot and slides until it cools |
| Oilbird | Finding things | Touch a street on the map and it drives there. R sends out a click that shows every vehicle for a few seconds. The horn parts the traffic |
| Pennant | Crossing the city; the fastest thing here | Hold R to cut the engine and glide: a dive buys speed, a climb spends it. Lands on the wider roofs |
| Bullbat | Flying in the streets | R loops, R with left or right rolls. Pull out of a long steep dive close to the ground and the boom lights every window |

The Pennant and the Bullbat stand on roofs by the two rivers, and are flown in place of the jet. Get out, walk away and press Y, and the jet comes instead; the plane waits where he left it. Luna cannot send those two down.

### The airfield and the Peregrine

Across the east river, level with the park, is an airfield: one long runway, a taxiway, a tower, a terminal and a hangar. The little aeroplane on the map points to it. In the hangar stands the Peregrine, a stealth fighter on the lines of the F-22. Walk up to it and press Y.

The jet, the Pennant and the Bullbat can land there by hand too, with the same buttons as the Peregrine: fly down with Up, and a cushion of air softens the last few metres. On the ground A is power, B brakes, and Down lifts off. Y stops and gets out. In the air Y lands them by itself, on the field as anywhere else.

The Peregrine never lands by itself.

| | On the ground | In the air |
| --- | --- | --- |
| D-pad | Left and right steer. Down lifts the nose | Left and right bank. Down pulls, Up pushes |
| A | Power | Afterburner |
| B | Brakes | Air brake |
| R | | Tilts the nozzles: turns tighter than the wings can, and costs speed |
| Y | Stop and climb out | Twice: eject |
| X | | Wheels up or down |

- It turns by banking and pulling. A hard turn bleeds speed; below about 80 on the dial it stalls and drops its nose. Push down and add power.
- To take off: line up, hold A, and pull Down past 95.
- To land: slow to about 150, wheels down, and point the little circle at the near end of the runway. Four lamps show the slope: two lit is right, more is too high, fewer is too low. Pull gently just before the ground.
- Pass Mach 1 low down and the boom wakes the street, and the police.
- Hit something, or come down too hard, and he is thrown clear with his wings. The fighter is back in its hangar when he next goes there. Land it anywhere on the field and it waits where he left it, until he is far away.

### The marina and the boats

On the west bank of the east river, across the water from the airfield, is a wooden pier with five boats. The anchor on the map points to it. Walk up to a boat and press Y.

| Boat | What it is | R |
| --- | --- | --- |
| Grebe | A jet ski. It only steers with the throttle on, like the real thing | In the air, with the D-pad: flip or barrel roll |
| Shearwater | A wooden runabout. It climbs onto the plane and holds a line | Trims the bow up: faster, and turns less |
| Gannet | An offshore racing catamaran, the fastest thing on the water. It needs room to turn | Both engines at full |
| Pelican | A harbour tug. Slow and heavy, turns on the spot, and pulls the biggest wake | Water cannon |
| Tern | A sailing dinghy with no engine. Steer across the wind; straight into it she stops | Up on the foils |

- A is the throttle and B is astern. There are no brakes on a boat: let off early, or go astern.
- In the Tern, A leans out against the heel and B spills the wind. Heel too far and she goes over.
- Below its planing speed a boat pushes water and labours. Above it, it skims. The bow comes round first and the rest slides after.
- The river has a swell, bigger in the rain. Ferries and barges run up and down it and leave steep wakes: cross one fast to jump. A boat's own wake can be jumped too, if he turns back for it.
- In the air there is nothing to steer with. Up and Down move the bow; land level or lose speed. A roll that is not finished tips him out.
- Y steps ashore at the pier or either bank, once slow. In midstream Y dives in, or at speed throws him up to open his wings. A boat stays where he leaves it until he is far away, then goes back to the pier.

### In the water

Anyone who comes down in either river swims.

- D-pad swims and B swims hard. A kicks up out of the water, high enough to throw a line with R.
- Y calls a boat: the last one he used comes to him. Y again while it is on its way sends a different one. When it is alongside, Y climbs aboard.
- X calls the jet. It comes down and waits just over the water; Y gets in.
- Swim at a bank or the pier to climb out.

Luna is the airship. She drifts round the city and is always on the map. From above her, Y lands on her back, or glide down onto it. On deck, X picks which vehicle is sent down to him where he next lands; that one then waits near him in place of the Dorhawk. In the air close by, R can catch one of her tails.

From beside or below her, Y flies into Luna: the hatch under her stern drops open and he is taken up into the hangar. It works in the jet, the Pennant, the Bullbat and the Hawkmoth, and on foot from her deck ("Go below"). The hangar is a 1950s garage he walks about in: a bar and an armchair at one end, the jet on its turntable at the other, and his vehicles down both sides with the Pennant hung from the roof. The ones he has not found are under dust sheets. Walk up to one and it is outlined and named; Y takes it out. Touching a name on the lower screen walks him to it. Planes and the Hawkmoth leave astern, cars drop under a canopy, and left and right pick the avenue to land on. The jet then waits on her back. The stairs by the bar (or X) go up on deck.

## The places

Lamp posts and food carts go over when something hits them at speed, and are mended once he is well away. The towers and deck of the bridges are solid.

Three doors in the city, each with its own sign on the map: a wheel, a board, a peak. Walk up and press Y; the doors slide open, he goes in, and great doors close over both screens while the place is made ready. Inside, Y at the doors goes out again. At the arena he can also drop through the roof. The city loops, so a long flight comes round to the same three. Each place has a vehicle that never leaves it, and the jet cannot follow him in. The music, the pages and the ribbon carry on. Y gets on and off, X goes back to the start (on the snowboard X is the boost, so stop first), and the way out is the way in.

| | Where | To ride | The point |
|---|---|---|---|
| The Roost | An arena in Midtown, west side | Pauraque, a dirt bike | A motocross course of 2 km. Best lap, longest jump, best run of tricks; in Play, a race of two laps against three rivals |
| Coldwing | The cable car uptown, west side, or jump from Luna when she says so (stay aboard and she makes for it) | Noctule, a snowboard | Fastest run down, best run of tricks |
| Underspan | Under the bridge, east bank | Pipistrelle, a skateboard | Best run of tricks, longest jump |

- **Dirt bike:** A goes, B brakes. In the air, up and down tip the bike: match the slope and it lands faster, nose in and he comes off. B with a direction is a trick. Hold R for a wheelie, up and down to balance, which joins one jump to the next.
- **Skateboard:** up pushes. Hold A and let go to jump. In the air, left and right spin him, B with a direction is a trick, and R close to a rail grinds it. On the ground R is a manual. The balance shows on the touch screen.
- **Snowboard:** left and right carve, up tucks, down or B brakes. Hold A and let go to jump, steer to spin, B with a direction grabs. R is a butter: he leans on the tail and turns slowly on it. Three runs: Moonlight (left, rolls and kickers), Timberline (middle, trees and logs), the Flume (right, a half pipe). The lodge at the bottom takes him back up.
- **On the bike:** A goes, B brakes. Hold R to load the springs and let the lip throw you higher; lean off the lip to stay low. Up and down tip the bike in the air: match the slope you land on. B does a trick. A bank holds you round a corner, the flat does not. It waits just inside the doors; stop behind the start line to begin a race.
- **On the skateboard:** Up pushes. Hold A to crouch and let go to pop. In the air, B with a direction is a flip (eight of them), and B again while it turns takes it round twice; off a steep wall the same buttons are grabs. R near an edge grinds, and how you come at it and where you lean names it. R on the ground is a manual, with Up a nose manual.
- **On the snowboard:** turn while crouching to wind up a spin, then let go of A. Up and down flip, B grabs, R presses. Tricks and rails fill the boost; X spends it.
- **On the mountain:** a trick close to one of the three owls is photographed, and saved to the memory card as `postcard1.bmp` to `postcard3.bmp`. The bell at the top starts an avalanche.
- Each trick adds a note in the key of the music. `Trick notes` turns that off. A fall ends the run, never the song.

`arm9/place.c` is the riding, shared by every place; the ground is a function, `place_h`. The mountain's ground, trees and rules are in `arm9/cold.c`. The other models are in `concept/parks.js`, packed by `tools/bake.js` and unpacked by `arm9/mesh.c`. While he is inside, the city's block cache is lent to the place, so nothing there may call `cell()`.

## Swinging

Hold R in the air, or on the ground to jump into it. The line only holds on a straight wall it can really reach, ahead of him and above. Hold the D-pad forward for speed, left or right to turn and to choose a side. Keep R held and he lets go at the top of each arc and throws the next line. Let go on the way up and he launches into a somersault. Nothing to hold above the rooftops: glide down first.

The line is a simulated rope of ten beads: it curls on the way out, bows behind him, pulls straight at the bottom of the arc and falls away when he lets go. He falls freely until it bites. His body hangs from it on a spring and takes six shapes along the arc.

## Music pages

- **Synth:** tabs for pad, lead, bass, drums, arpeggio, song and mood. Three sounds and four sliders each; Song adds key, scale and a new song; Mood adds the bass note, whose district sets the style, and a jump to the next part.
- **Melody:** 16 steps by 8 notes, always in the key of the moment. Tap to place or remove, drag right to hold a note. Four patterns, played alone or in a chain of two or four. The band's own lead can rest or join in.
- **Album:** fourteen songs, played on or repeated, and four places for your own (tap Save, then a number).
- **Mixer:** tap a layer to mute it, or the chord for a new piece.

Drag the ribbon on any of them to bend the lead and open the brass. Settings, melody and songs are kept in `nightjar.sav` on the memory card, written when you change page.

## The street

People part around the pilot, talk, wave when he glides over and hold umbrellas in the rain. Cars obey the lights, stop for him and sound the horn; he can stand on their roofs and ride. Steam vents lift an open coat. Pigeons scatter.

## How it works

- `arm9/render.c` draws the city in greys with the 3D hardware, captures it, and turns it into two-colour ink in software. 30 frames a second. Distance haze is mixed in by the hardware at every corner, and buildings hidden behind nearer ones are skipped, so walls keep their windows and the dots stay put.
- `arm9/city.c` generates the same street plan as the concept, from the same hash, with more flat-roofed towers to land on.
- `arm9/play.c` holds flight, landing and the pilot. `arm9/ui.c` draws the touch screen.
- `arm9/drive.c` is the car: grip, collisions and parking. Its model is `../concept/car.js`, 218 flat faces.
- `arm9/street.c` runs traffic and crowds; `arm9/album.c` holds the songs and saving.
- The music runs from its own timer interrupt, so a slow picture cannot interrupt it. When pictures run late, distant detail is reduced until they catch up.
- `arm7/main.c` copies channel settings to the sound chip.

## Music

The generative composer is HUSH, a private engine, so it is not in this repository. If its folder is present at `ds/hush/`, the build includes it; otherwise the ROM is silent. The samples in `tools/samples.js` are original.

## Limits

- Tested in the melonDS core, not yet on a real DS.
- Not included: link flight and the concept's full-colour nights.
