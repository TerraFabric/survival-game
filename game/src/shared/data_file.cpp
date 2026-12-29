#include "data_file.h"
#include <algorithm>
#include <engine/files.h>
#include <stdexcept>

Json parseDataFile(const std::string& file) {
    std::string text = readFile(assetPath("data/" + file));
    try {
        Json all = parseJson(text);
        if (all.kind != Json::Object) throw std::runtime_error("line 1: the file should start with {");
        return all;
    } catch (const std::exception& error) {
        throw std::runtime_error(file + ", " + error.what());
    }
}

Entry::Entry(std::string file, std::string id, const Json& json) : id(std::move(id)), file(std::move(file)), json(json) {
    if (json.kind != Json::Object) fail("this should be an object, between { and }");
}

void Entry::fail(const std::string& problem, int line) const {
    throw std::runtime_error(file + ", line " + std::to_string(line ? line : json.line) + ", \"" + id + "\": " + problem);
}

bool Entry::has(const std::string& name) {
    known.push_back(name);
    return json.find(name) != nullptr;
}

const Json& Entry::get(const std::string& name, Json::Kind kind) {
    if (!has(name)) fail("\"" + name + "\" is missing");
    const Json& value = *json.find(name);
    const char* const kinds[] = {"null", "true or false", "a number", "a text in \"quotes\"", "a list, between [ and ]", "an object, between { and }"};
    if (value.kind != kind) fail("\"" + name + "\" should be " + kinds[kind], value.line);
    return value;
}

std::string Entry::text(const std::string& name) { return get(name, Json::Text).text; }

bool Entry::isText(const std::string& name) { return has(name) && json.find(name)->kind == Json::Text; }

bool Entry::yes(const std::string& name) { return has(name) && get(name, Json::Bool).yes; }

float Entry::number(const std::string& name) {
    const Json& value = get(name, Json::Number);
    if (!(value.number > 0 && value.number < 1e6)) fail("\"" + name + "\" should be more than 0", value.line);
    return float(value.number);
}

int Entry::count(const std::string& name) { return count(name, get(name, Json::Number)); }

int Entry::count(const std::string& name, const Json& value) {
    bool good = value.kind == Json::Number && value.number >= 1 && value.number <= 10000 && value.number == int(value.number);
    if (!good) fail("\"" + name + "\" should be a whole number, 1 or more", value.line);
    return int(value.number);
}

int Entry::level(const std::string& name) {
    if (!has(name)) return 0;
    const Json& value = get(name, Json::Number);
    return value.number == 0 ? 0 : count(name, value);
}

std::vector<std::string> Entry::texts(const std::string& name) {
    std::vector<std::string> result;
    if (!has(name)) return result;
    for (const Json& value : get(name, Json::List).values) {
        if (value.kind != Json::Text) fail("everything in \"" + name + "\" should be a text in \"quotes\"", value.line);
        result.push_back(value.text);
    }
    return result;
}

Entry Entry::inside(const std::string& name) { return Entry(file, id, get(name, Json::Object)); }

Entry Entry::element(const Json& object) const { return Entry(file, id, object); }

int Entry::choice(const std::string& name, const std::vector<std::string>& choices) {
    const Json& value = get(name, Json::Text);
    std::string all;
    for (size_t i = 0; i < choices.size(); ++i) {
        if (choices[i] == value.text) return int(i);
        all += (i ? ", " : "") + choices[i];
    }
    fail("\"" + name + "\" is \"" + value.text + "\", but it should be one of: " + all, value.line);
}

void Entry::checkNames() const {
    for (size_t i = 0; i < json.names.size(); ++i)
        if (std::find(known.begin(), known.end(), json.names[i]) == known.end())
            fail("\"" + json.names[i] + "\" is not something it can have. Is it a typing mistake?", json.values[i].line);
}

glm::vec3 Entry::color(const Json& value) const {
    const std::string problem = "a color is a list of 3 numbers from 0 to 1";
    if (value.kind != Json::List || value.values.size() != 3) fail(problem, value.line);
    glm::vec3 color;
    for (int i = 0; i < 3; ++i) {
        const Json& part = value.values[i];
        if (part.kind != Json::Number || part.number < 0 || part.number > 1) fail(problem, part.line);
        color[i] = float(part.number);
    }
    return color;
}
