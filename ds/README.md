# Nightjar for Nintendo DS

By Synth Centric.

A real `.nds` homebrew ROM, written in C with [BlocksDS](https://blocksds.skylyrac.net).

## Build

You need Node and Docker, nothing else:

    ./build.sh

This bakes the art from `../concept/`, synthesises the instrument samples, and writes `nightjar.nds`.

## Controls

| | Flying | On foot |
|---|---|---|
| D-pad | Steer | Run, or steer the glide or swing |
| A | Boost | Jump. Again in the air: open wings, fold wings. On a line: jump off |
| B | Brake | Sprint |
| R | Next page | Hold: throw a line and swing. Let go on the way up to launch |
| L | Previous page | Next page |
| Y | Land and get out | Beside the car: drive it. Beside the jet: get in. Anywhere else: call the jet |
| Select | Drop to the street, or climb | |
| X | Change ink colours | Change ink colours |
| Start | Menu | Menu |

The white corners ahead of the jet show where Y will land. Above the streets it prefers a flat roof.

The pages (flight, synth, melody, album, mixer, city) sit on the touch screen while the flight goes on above, so the D-pad and buttons always fly and the stylus always tweaks.

## Driving

The Dorhawk, his car, waits at a kerb and shows on the map as a small coupe, held at the edge when it is off the map. If he lands far from it, it is parked again a short walk away.

| | At the wheel |
|---|---|
| Left, right | Steer |
| A or up | Go |
| B or down | Brake, then reverse |
| R | Slide |
| Y | Stop and get out |
| Select | Horn: traffic ahead gets moving |
| L | Next page |

The speed lever on the touch screen sets the top speed. With the stick centred the car straightens itself along the street. Walls, the embankment, traffic and the parked jet are solid; people jump clear. On foot, he can stand on the roof.

## The garage

One of each is hidden in the city. A `?` shows on the map when he is near one he has not found; after that it has its own mark, the find is saved, and Luna can send it down. Y beside a vehicle gets in; anywhere else Y calls the jet. A vehicle stays where he leaves it until he is far away, then goes home. The list, the homes and the handling are in `arm9/fleet.c`; the models are in `concept/garage.js`.

| | Good at | Its own trick |
|---|---|---|
| Dorhawk | A bit of everything | R slides |
| Poorwill | Tight gaps and pavements | R spins it right round and it keeps its speed. Select, on foot, whistles it to him |
| Potoo | Pushing through traffic | Stopped, R throws him up to roof height |
| Hawkmoth | Any roof or ledge | A up, B down. Hold R to hang on a line under it, let go to launch. Select whistles it over, and Y in mid-air has it catch him |

Luna is the airship. She drifts round the city and is always on the map. Fly close above the roofs and Y lands on her back, or glide down onto it. On deck, Select picks which vehicle is sent down to him where he next lands; that one then waits near him in place of the Dorhawk. In the air close by, R can catch one of her tails.

## Swinging

Hold R in the air, or on the ground to jump into it. The line only holds on a straight wall it can really reach, ahead of him and above. Hold the D-pad forward for speed, left or right to turn and to choose a side. Keep R held and he lets go at the top of each arc and throws the next line. Let go on the way up and he launches into a somersault. Nothing to hold above the rooftops: glide down first.

The line is a simulated rope of ten beads: it curls on the way out, bows behind him, pulls straight at the bottom of the arc and falls away when he lets go. He falls freely until it bites. His body hangs from it on a spring and takes six shapes along the arc.

## Music pages

- **Synth:** tabs for pad, lead, bass, drums, arpeggio, song and mood. Three sounds and four sliders each; Song adds key, scale and a new song; Mood adds the bass note, whose district sets the style, and a jump to the next part.
- **Melody:** 16 steps by 8 notes, always in the key of the moment. Tap to place or remove, drag right to hold a note. Four patterns, played alone or in a chain of two or four. The band's own lead can rest or join in.
- **Album:** ten songs, played on or repeated, and four places for your own (tap Save, then a number).
- **Mixer:** tap a layer to mute it, or the chord for a new piece.

Drag the ribbon on any of them to bend the lead and open the brass. Settings, melody and songs are kept in `nightjar.sav` on the memory card, written when you change page.

## The street

People part around the pilot, talk, wave when he glides over and hold umbrellas in the rain. Cars obey the lights, stop for him and sound the horn; he can stand on their roofs and ride. Steam vents lift an open coat. Pigeons scatter.

## How it works

- `arm9/render.c` draws the city in greys with the 3D hardware, captures it, and turns it into two-colour ink in software. 30 frames a second.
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
- The jet is a Batwing homage and needs its own design before any release.
