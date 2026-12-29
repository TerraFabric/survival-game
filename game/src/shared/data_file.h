#pragma once
#include <engine/json.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// One item or recipe in a data file, such as "axe": { "name": "Axe", ... }.
// Everything here throws when something is wrong, with a message that says in which file, line and entry.
class Entry {
public:
    Entry(std::string file, std::string id, const Json& json);

    const std::string id;

    bool has(const std::string& name);
    std::string text(const std::string& name);
    float number(const std::string& name);  // more than 0
    int count(const std::string& name);     // a whole number, at least 1
    int count(const std::string& name, const Json& value); // the same, for one that is somewhere inside this entry
    int level(const std::string& name);     // a whole number, 0 or more. 0 if it isn't there
    std::vector<std::string> texts(const std::string& name); // a list of them. Empty if it isn't there
    bool isText(const std::string& name); // or something else, for what can be written in two ways
    bool yes(const std::string& name);    // true or false. False if it isn't there
    const Json& get(const std::string& name, Json::Kind kind); // anything else
    int choice(const std::string& name, const std::vector<std::string>& choices); // which one of these it is

    Entry inside(const std::string& name);    // an object in this entry, to read in the same way
    glm::vec3 color(const Json& value) const; // such as [0.27, 0.42, 0.30]
    Entry element(const Json& object) const;  // the same for one in a list of this entry

    void checkNames() const; // call it last: a name that nobody asked for is a typing mistake
    [[noreturn]] void fail(const std::string& problem, int line = 0) const; // 0: where the entry starts

private:
    std::string file;
    const Json& json;
    std::vector<std::string> known; // the names that were asked for
};

// Reads assets/data/<file> and calls read(entry) for each entry, in the order of the file.
template <typename Read>
void readDataFile(const std::string& file, Read read);

Json parseDataFile(const std::string& file); // used by readDataFile

template <typename Read>
void readDataFile(const std::string& file, Read read) {
    Json all = parseDataFile(file);
    for (size_t i = 0; i < all.values.size(); ++i) {
        Entry entry(file, all.names[i], all.values[i]);
        read(entry);
        entry.checkNames();
    }
}
