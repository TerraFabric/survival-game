---
name: add-ui-window
description: Add or change a window, list, button or menu in the interface of the survival game. Covers Panel, the notebook look, search fields, keys, the button column and the order of windows.
---

# Add a window

`client/skills/skills_screen` is the smallest example, and `client/crafting/craft_screen` has a list, a search field and buttons.

1. Make a class with a `Panel`, and the functions `toggle`, `update`, `render`, `isOpen` and `hasMouse`. Add the .cpp to `game/CMakeLists.txt`.
2. In `update`, call `Panel::update` first. Use `panel.isOver(place)` for clicks: it already knows about windows in front.
3. In `render`, call `panel.draw(ui, title)`, and then draw inside `Panel::side`, `titleHeight` and `bottom`. All numbers are UI pixels.
4. Put it in `WorldScene`: a member, `update` in `updateInterface` at its place from front to back with `covered`, and `render` in the opposite order.
   Add its `hasMouse` to `covered` for the windows behind it.
5. A key to open it: a new `Action` in `client/settings/settings.h`, with `actionCount`, its usual key, and its name in the options and in `settings.cpp`.
6. A button for it: `Hud::Button`, and the lists at the top of `client/ui/hud.cpp`.
7. A list to search: a `SearchField`, and add it to `WorldScene::typingIn`, or the keys also move the player.

The look:
- Small and dense, on paper, with ink and red pencil. Use the colors and functions in `client/ui/style.h`, and don't invent new ones for one window.
- `Font::Hand` for names, `Font::Small` for numbers and details. Cut long text with `fitText`.
- It has to fit in the smallest screen, `Ui::leastWidth` x `Ui::leastHeight`.
- Only show recipes and buildings that the player knows. Don't tell them that there are more.

The window never changes the world. It returns what the player asks for, such as a `Task`, and `WorldScene` sends it to the server.
Add new keys to `cmake/how to play.txt`.
