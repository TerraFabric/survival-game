#pragma once
#include "art.h"
#include <vector>

// The looks that all parts of the interface share: a notebook, with ink, pencil and tape.

// On paper
const glm::vec4 ink(0.231f, 0.204f, 0.251f, 1), softInk(0.478f, 0.416f, 0.361f, 1);
const glm::vec4 redInk(0.690f, 0.227f, 0.188f, 1), greenInk(0.263f, 0.420f, 0.196f, 1), brownInk(0.620f, 0.380f, 0.080f, 1);
const glm::vec4 markColor(0.910f, 0.722f, 0.227f, 0.55f), shadeColor(0.36f, 0.25f, 0.12f, 0.09f); // a text marker, and a pencil
const glm::vec4 ruleColor(0.50f, 0.64f, 0.66f, 0.55f); // the blue lines of the paper
const glm::vec4 paperColor(0.902f, 0.851f, 0.710f, 1);
// Over the game, without paper
const glm::vec4 bright(0.95f, 0.93f, 0.86f, 1), dim(0.70f, 0.69f, 0.65f, 1);
const glm::vec4 yellow(0.93f, 0.76f, 0.36f, 1), green(0.50f, 0.68f, 0.40f, 1);

void drawSheet(Ui& ui, Rect rect); // a torn page with tape and a shadow: the back of a window
void drawTitle(Ui& ui, glm::ivec2 position, const std::string& text); // underlined. 22 pixels high
void drawLabel(Ui& ui, Rect rect); // a small piece of paper, for a few words
void drawBar(Ui& ui, Rect rect, float part, glm::vec4 color); // part of it is filled, from 0 to 1
void drawRing(Ui& ui, glm::ivec2 position, int width, int lineHeight = 20); // around a line of text at this position, by hand in red pencil
void drawScroll(Ui& ui, Rect list, int first, int shown, int count); // at its right side: which part of a long list you see

std::string fitText(std::string text, int width, Font font = Font::Small); // cuts off the end if it is too long
void drawTextRight(Ui& ui, glm::ivec2 end, const std::string& text, glm::vec4 color, Font font = Font::Small); // end is its top right corner
// Lines of text next to the mouse, moved so that all of it is on the screen. The first line is darker.
void drawTooltip(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen, const std::vector<std::string>& lines);
