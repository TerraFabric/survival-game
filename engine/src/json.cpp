#include "engine/json.h"
#include <charconv>
#include <cstring>
#include <stdexcept>

const Json* Json::find(const std::string& name) const {
    for (size_t i = 0; i < names.size(); ++i)
        if (names[i] == name) return &values[i];
    return nullptr;
}

// Goes through the text once, from start to end. A value can hold other values, so value() calls itself.
struct JsonReader {
    const std::string& text;
    size_t place = 0;
    int line = 1;

    [[noreturn]] void fail(const std::string& problem) const {
        throw std::runtime_error("line " + std::to_string(line) + ": " + problem);
    }

    char next() { // the next character that is not a space, without taking it. 0 at the end
        for (; place < text.size() && std::strchr(" \t\r\n", text[place]); ++place)
            if (text[place] == '\n') ++line;
        return place < text.size() ? text[place] : '\0';
    }
    bool take(char wanted) {
        if (next() != wanted) return false;
        ++place;
        return true;
    }
    bool takeWord(const char* word) {
        size_t length = std::strlen(word);
        if (text.compare(place, length, word) != 0) return false;
        place += length;
        return true;
    }

    std::string quoted() {
        if (!take('"')) fail("expected a text in \"quotes\"");
        std::string result;
        while (true) {
            if (place >= text.size() || text[place] == '\n') fail("a text has no \" at its end");
            char letter = text[place++];
            if (letter == '"') return result;
            if (letter == '\\') {
                char after = place < text.size() ? text[place++] : '\0';
                if (after == 'n') letter = '\n';
                else if (after == '"' || after == '\\' || after == '/') letter = after;
                else fail("only \\n, \\\", \\/ and \\\\ can come after a \\");
            }
            result += letter;
        }
    }

    Json value() {
        Json result;
        char first = next();
        result.line = line;
        if (first == '{') {
            ++place;
            result.kind = Json::Object;
            if (take('}')) return result;
            do {
                next(); // so a message is about the right line
                std::string name = quoted();
                if (result.find(name)) fail("\"" + name + "\" is there twice");
                if (!take(':')) fail("expected a : after \"" + name + "\"");
                result.names.push_back(name);
                result.values.push_back(value());
            } while (take(','));
            if (!take('}')) fail("expected a comma or }");
        } else if (first == '[') {
            ++place;
            result.kind = Json::List;
            if (take(']')) return result;
            do result.values.push_back(value());
            while (take(','));
            if (!take(']')) fail("expected a comma or ]");
        } else if (first == '"') {
            result.kind = Json::Text;
            result.text = quoted();
        } else if (takeWord("true")) {
            result.kind = Json::Bool;
            result.yes = true;
        } else if (takeWord("false")) {
            result.kind = Json::Bool;
        } else if (!takeWord("null")) {
            result.kind = Json::Number;
            const char* start = text.data() + place;
            auto [end, error] = std::from_chars(start, text.data() + text.size(), result.number);
            if (error != std::errc() || end == start) fail("expected a value, such as a number or a text in \"quotes\"");
            place += end - start;
        }
        return result;
    }
};

Json parseJson(const std::string& text) {
    JsonReader reader{text};
    Json result = reader.value();
    if (reader.next() != '\0') reader.fail("there is something after the end");
    return result;
}
