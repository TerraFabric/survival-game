#include "shape.h"

static glm::vec3 readVector(const Entry& entry, const std::string& name, const Json& box) {
    const Json* list = box.find(name);
    bool good = list && list->kind == Json::List && list->values.size() == 3;
    for (int i = 0; good && i < 3; ++i) good = list->values[i].kind == Json::Number;
    if (!good) entry.fail("each box of the \"shape\" needs \"" + name + "\" with 3 numbers", box.line);
    return {list->values[0].number, list->values[1].number, list->values[2].number};
}

std::vector<Box> readShape(Entry& entry) {
    std::vector<Box> shape;
    for (const Json& box : entry.get("shape", Json::List).values)
        shape.push_back({readVector(entry, "at", box), readVector(entry, "size", box), readVector(entry, "color", box)});
    if (shape.empty()) entry.fail("\"shape\" needs at least one box");
    return shape;
}
