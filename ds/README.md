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
| D-pad | Steer | Run, or steer the glide |
| A | Boost | Jump. Again in the air: open wings, fold wings |
| B | Brake | Sprint |
| Y | Land and get out | Call the jet, or get in |
| Select | Drop to the street, or climb | |
| X | Change ink colours | Change ink colours |
| Start | Menu | Menu |

Touch: tap the map to set a course, the tower to pick a height (its base is street level), the lever for speed, and drag the ribbon to bend the lead and open the brass. On the Score screen, tap a layer to mute it, or the chord for a new piece.

## Synth screen

From the menu. Tabs for pad, lead, bass and song; everything changes live, and the ribbon plays along.

- **Pad:** brass, choir or glass. Bright, attack, release, level.
- **Lead:** saw, flute or square. Bright, glide, vibrato, level.
- **Bass:** round, pulse or sub. Attack, glide, release, level.
- **Song:** key, scale and a new song. Tempo, notes, harmony, melody.

Without the stylus: L and R change tab, up and down pick a row, left and right change it, A plays a note (or starts a new song on the Song tab).

## How it works

- `arm9/render.c` draws the city in greys with the 3D hardware, captures it, and turns it into two-colour ink in software. 30 frames a second.
- `arm9/city.c` generates the same city as the concept, from the same hash.
- `arm9/play.c` holds flight, landing and the pilot. `arm9/ui.c` draws the touch screen.
- `arm7/main.c` copies channel settings to the sound chip.

## Music

The generative composer is HUSH, a private engine, so it is not in this repository. If its folder is present at `ds/hush/`, the build includes it; otherwise the ROM is silent. The samples in `tools/samples.js` are original.

## Limits

- Tested in the melonDS core and DeSmuME, not yet on a real DS.
- Not included: link flight, saving, and the concept's full-colour nights.
- The jet is a Batwing homage and needs its own design before any release.
