#include "text_editor.h"
#include <algorithm>
#include <engine/platform/input.h>

static int widthOf(const std::string& text, int from, int to) { return textWidth(Font::Hand, text.substr(from, to - from)); }

// The start of the word before this place, or the end of the one after it.
static int wordEdge(const std::string& text, int place, int step) {
    const int size = int(text.size());
    auto next = [&] { return step < 0 ? place - 1 : place; }; // the letter we would go over
    while (next() >= 0 && next() < size && text[next()] == ' ') place += step;
    while (next() >= 0 && next() < size && text[next()] != ' ') place += step;
    return place;
}

void TextEditor::replaceSelection(std::string& text, const std::string& with) {
    const int start = std::min(cursor, other);
    text.replace(start, std::abs(cursor - other), with);
    cursor = other = start + int(with.size());
}

void TextEditor::type(const Input& input, std::string& text, const Rules& rules) {
    shift = input.isDown(Key::Shift);
    for (const Typing& typing : input.typing()) {
        const int size = int(text.size());
        cursor = std::clamp(cursor, 0, size);
        other = std::clamp(other, 0, size);
        const bool selected = cursor != other;
        const std::string selection = text.substr(std::min(cursor, other), std::abs(cursor - other));
        auto step = [&](int way) { return typing.word ? wordEdge(text, cursor, way) : std::clamp(cursor + way, 0, size); };
        auto moveTo = [&](int place) {
            cursor = place;
            if (!typing.select) other = place;
        };
        switch (typing.kind) {
        case Typing::Text: {
            std::string added;
            const size_t room = rules.longest - std::min(rules.longest, text.size() - selection.size());
            for (char letter : typing.text)
                if (letter >= (rules.spaces ? ' ' : '!') && letter <= '~' && added.size() < room) added += letter; // what our fonts have
            if (!added.empty()) replaceSelection(text, added);
            break;
        }
        case Typing::Erase:
        case Typing::EraseNext:
            if (!selected) other = step(typing.kind == Typing::Erase ? -1 : 1);
            replaceSelection(text, "");
            break;
        case Typing::Left: moveTo(selected && !typing.select ? std::min(cursor, other) : step(-1)); break;
        case Typing::Right: moveTo(selected && !typing.select ? std::max(cursor, other) : step(1)); break;
        case Typing::Start: moveTo(0); break;
        case Typing::End: moveTo(size); break;
        case Typing::SelectAll: selectAll(text); break;
        case Typing::Copy:
        case Typing::Cut:
            if (!selected || rules.secret) break;
            copyText(selection);
            if (typing.kind == Typing::Cut) replaceSelection(text, "");
            break;
        }
    }
}

void TextEditor::selectAll(const std::string& text) {
    other = 0;
    cursor = int(text.size());
}

int TextEditor::letterAt(const std::string& shown, int x) const {
    if (x < 0) return std::max(first - 1, 0); // outside at the left, so it scrolls that way
    int place = std::min(first, int(shown.size()));
    while (place < int(shown.size())) {
        const int width = widthOf(shown, place, place + 1);
        if (x < width / 2) break; // the closest side of the letter
        x -= width;
        ++place;
    }
    return place;
}

int TextEditor::fitting(const std::string& shown, int room) const {
    int end = std::min(first, int(shown.size()));
    while (end < int(shown.size()) && widthOf(shown, first, end + 1) <= room) ++end;
    return end - std::min(first, int(shown.size()));
}

void TextEditor::keepInView(const std::string& shown, int room) {
    const int size = int(shown.size());
    cursor = std::clamp(cursor, 0, size);
    other = std::clamp(other, 0, size);
    first = std::min(first, cursor);
    while (first < cursor && widthOf(shown, first, cursor) > room) ++first;
    while (first > 0 && widthOf(shown, first - 1, size) <= room) --first; // no empty room at the end
}

void TextEditor::point(const Input& input, const std::string& shown, glm::ivec2 start, int room, glm::ivec2 mouse, bool onField) {
    const bool pressed = input.wasPressed(Key::MouseLeft);
    if (pressed) dragging = onField;
    dragging &= pressed || input.isDown(Key::MouseLeft);
    if (dragging) {
        cursor = std::min(letterAt(shown, mouse.x - start.x), first + fitting(shown, room) + 1); // one further outside, so it scrolls
        if (pressed && !shift) other = cursor;
    }
    keepInView(shown, room);
}

void TextEditor::draw(Ui& ui, const std::string& shown, glm::ivec2 start, int room, bool showCursor) const {
    const int from = std::min(first, int(shown.size())), end = from + fitting(shown, room);
    const int low = std::clamp(std::min(cursor, other), from, end), high = std::clamp(std::max(cursor, other), from, end);
    if (low < high) ui.box(start + glm::ivec2(widthOf(shown, from, low), 4), {widthOf(shown, low, high), 14}, markColor);
    drawText(ui, Font::Hand, start, shown.substr(from, end - from), ink);
    if (showCursor && cursor >= from && cursor <= end) ui.box(start + glm::ivec2(widthOf(shown, from, cursor), 4), {1, 13}, ink);
}
