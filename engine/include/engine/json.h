#pragma once
#include <string>
#include <vector>

// What is inside a JSON file: a number, a text, a list, an object with named values, and so on.
struct Json {
    enum Kind { Null, Bool, Number, Text, List, Object } kind = Null;
    bool yes = false;
    double number = 0;
    std::string text;
    std::vector<Json> values;       // of a list or an object
    std::vector<std::string> names; // of an object: names[i] belongs to values[i]
    int line = 1;                   // where it starts in the file, for messages about mistakes

    const Json* find(const std::string& name) const; // null if the object doesn't have it
};

// Throws a std::runtime_error that starts with the line, such as "line 12: expected a comma or }".
Json parseJson(const std::string& text);
std::string writeJson(const Json& json); // the other way around
