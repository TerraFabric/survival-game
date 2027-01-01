#pragma once

#include <nlohmann/json_fwd.hpp>

#include <cstdint>
#include <string>
#include <vector>

class NeedTypes;

// One need gets better by this much. Less than 0 makes it worse, such as chips, which make him thirsty
struct NeedRelief
{
    std::uint16_t need = 0; // its place in NeedTypes
    float amount = 0;
};

// What happens when he eats or drinks something: one item, or out of a well
struct Meal
{
    bool isDrink = false;
    float seconds = 0;
    std::vector<NeedRelief> lowers;
    std::string leaves; // the id of an item that he keeps, such as an empty bottle. Empty: nothing
};

// Such as { "seconds": 4, "lowers": { "hunger": 15, "thirst": -10 } }. Throws a std::runtime_error if something is wrong in it
Meal ReadMeal(const nlohmann::json& json, bool isDrink, const NeedTypes& needs);
