#include "icons.h"
#include <engine/renderer/ui.h>

// Every letter is a color, and a dot is nothing.
static glm::vec3 colorOf(char letter) {
    switch (letter) {
    case 'k': return {0.13f, 0.12f, 0.13f}; // black
    case 'b': return {0.42f, 0.29f, 0.20f}; // bark
    case 'B': return {0.30f, 0.20f, 0.15f};
    case 'w': return {0.78f, 0.60f, 0.38f}; // wood
    case 'W': return {0.60f, 0.44f, 0.28f};
    case 'g': return {0.72f, 0.74f, 0.78f}; // metal
    case 'G': return {0.46f, 0.48f, 0.54f};
    case 'r': return {0.78f, 0.30f, 0.24f}; // red
    case 'R': return {0.55f, 0.20f, 0.18f};
    case 'j': return {0.34f, 0.47f, 0.70f}; // jeans
    case 'J': return {0.23f, 0.33f, 0.53f};
    case 'o': return {0.50f, 0.57f, 0.36f}; // olive
    case 'O': return {0.34f, 0.40f, 0.25f};
    case 's': return {0.85f, 0.62f, 0.46f}; // skin
    case 'S': return {0.65f, 0.44f, 0.32f};
    case 'e': return {0.45f, 0.62f, 0.30f}; // grass
    case 'E': return {0.32f, 0.47f, 0.24f};
    default: return {0.92f, 0.90f, 0.84f};  // white
    }
}

// In the same order as Icon.
static const char* const pictures[][iconSize] = {
    {"..........", // Log
     "..........",
     ".bbbbbbb..",
     "bbBbbbbww.",
     "bbbbBbwWWw",
     "bBbbbbwWww",
     "bbbbbBwWWw",
     "BBbBBBBww.",
     "..........",
     ".........."},
    {"..........", // Plank
     ".......www",
     ".....wwwwW",
     "...wwwWwW.",
     ".wwwwwwW..",
     "wwWwwWW...",
     "wwwwW.....",
     "WwWW......",
     ".W........",
     ".........."},
    {"..........", // Nails
     ".ggg......",
     "..G...ggg.",
     "..G....G..",
     "..G.gggG..",
     "..G..G.G..",
     "..G..G.G..",
     ".....G.G..",
     ".....G....",
     ".........."},
    {"..........", // Food
     "..gggggg..",
     ".gGGGGGGg.",
     ".rgggggGR.",
     ".rrrrrrRR.",
     ".rccccrRR.",
     ".rccccrRR.",
     ".rrrrrrRR.",
     ".gGGGGGGG.",
     "..GGGGGG.."},
    {"..........", // Hammer
     "..GgggG...",
     ".gggggggG.",
     ".Gg.wW..G.",
     "....wW....",
     "....wW....",
     "....wW....",
     "....wW....",
     "....wW....",
     "....WW...."},
    {"....gg....", // Axe
     "..ggggw...",
     ".gggggwW..",
     ".ggGGgwW..",
     ".gG..GwW..",
     "......wW..",
     "......wW..",
     "......wW..",
     "......wW..",
     "......WW.."},
    {"..jjjjjj..", // Jeans
     "..JjjjjJ..",
     "..jjjjjj..",
     "..jjJJjj..",
     "..jjJ.jj..",
     "..jj..jj..",
     "..jj..jj..",
     "..jj..jj..",
     "..jJ..Jj..",
     "..JJ..JJ.."},
    {"....OO....", // Backpack
     "..OooooO..",
     ".OooooooO.",
     ".OooooooO.",
     ".OOOOOOOO.",
     ".OooggooO.",
     "OOoooooOOO",
     "OOoOOOoOOO",
     ".OooooooO.",
     "..OOOOOO.."},
    {"...s.s....", // Hands
     ".s.s.s.s..",
     ".s.s.s.s..",
     ".s.s.s.s..",
     ".sssssss..",
     ".sssssssss",
     ".ssssssSS.",
     ".Ssssss S.",
     "..SsssS...",
     "..SSSSS..."},
    {"..........", // Crate
     "wwwwwwwwww",
     "wWBBBBBBWw",
     "wwwwwwwwww",
     "wBWwBBWwBw",
     "wBBWwWwBBw",
     "wBBBWwBBBw",
     "wwwwwwwwww",
     "WWWWWWWWWW",
     ".........."},
    {"..........", // Ground
     "..........",
     "..e.....e.",
     ".e.e..e.e.",
     "eeEeeeeEee",
     "EeeeEeeeeE",
     "bbEbbbbEbb",
     "bBbbbBbbbb",
     "BbbBbbbBbB",
     ".........."},
    {"...gggg...", // Weight
     "...g..g...",
     "...g..g...",
     "..gggggg..",
     ".ggggggGG.",
     ".ggkkkgGG.",
     "gggkggggGG",
     "gggkkkggGG",
     "ggggggggGG",
     "GGGGGGGGGG"},
};

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid) {
    for (int y = 0; y < iconSize; ++y) {
        const char* row = pictures[int(icon)][y];
        for (int x = 0; x < iconSize;) { // pixels of the same color in a row become one box
            int end = x;
            while (end < iconSize && row[end] == row[x]) ++end;
            if (row[x] != '.' && row[x] != ' ') ui.box(position + glm::ivec2(x, y), {end - x, 1}, glm::vec4(colorOf(row[x]), solid));
            x = end;
        }
    }
}
