# Notebook style: how to use the art

Target look: `target-look.png` and `main-menu-2560x1080.png`.
The game needs only `notebook.png` (RGBA, 1024 wide; the part above 678 is the original art) and `notebook.json`. `licenses/` belongs to the two fonts in it.

**notebook.json**
- `pictures`: `at` and `size` in pixels from the top left of the image.
  - `border`: nine-slice. The edges and the middle repeat every 64 px, don't stretch them. `ring`, `ring_big` and `underline` only grow in width: slice them in 3 columns.
  - `repeats`: tile it (`menu_desk`, `hatch`).
  - An item names its picture as its `sprite` in items.json, 16 px, and a need its sign in needs.json, 24 px. `icon_<name>` is 24 px, `icon_<name>_small` is 16 px.
- `fonts`: `hand` (14 px), `hand_big`, `marker`, `title`. For each letter: `at`, `size`, `offset` from the top left of the line, `advance`.
- Letters and `hatch` are white, to be tinted.

**Engine**: `Ui` needs a color texture beside the font, a tint, and calls for a picture and a nine-slice.
A shadow is the same picture drawn first in a dark color with low alpha, at an offset of 3,4.
`source/demo.py` (in the project files, /mnt/project-files/ui-notebook) builds windows from only the two files, so it shows the slicing and where letters go.

**Sizes and colors in the mockup**: item rows 18 px, inventory 262 x 186 with 7 rows.
Ink 3b3440, soft text 7a6a5c, red b03a30. Small gray text keeps the 5 x 7 font.

**Not in the mockup**: Address and Password still need a place, for example on the empty lines under the photo.
Skills, crafting, building, tooltips and the task bar should use the same parts.
