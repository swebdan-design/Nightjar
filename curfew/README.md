# Nightjar Curfew

A first-person browser concept about urban exploration in Hallowmere, an original harbour city. Fill a field book with photographs of twenty-four forgotten places, on foot, by car, by boat or by air.

Open `index.html` in a browser with WebGL2. There is nothing to build.

- `city.js`, `boats.js`, `delve.js`: the city, the dock and boats, the forgotten places and field book
- `art.js`, `delve-art.js`, `font.js`: every sprite sheet, drawn in code
- `cars.js`, `air.js`, `cockpit.js`: vehicles and what they look like from inside
- `game.js`, `life.js`, `sound.js`, `view.js`, `page.js`: rules, street life, sound, renderer, page

It shares no files with `concept/` or `ds/`, and the DS build does not read this folder.

The page's generative music comes from HUSH, which lives in a private repo. Its built file, `hush.js`, is not included, so this copy plays a simpler tune instead and the browser logs one missing file.
