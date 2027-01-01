#include "needs/Meal.h"

#include "needs/NeedTypes.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

Meal ReadMeal(const nlohmann::json& json, bool isDrink, const NeedTypes& needs)
{
    Meal meal{.isDrink = isDrink, .seconds = json.at("seconds").get<float>(), .leaves = json.value("leaves", "")};
    for (const auto& [need, amount] : json.at("lowers").items()) meal.lowers.push_back({needs.GetNumber(need), amount.get<float>()}); // throws if there is no such need
    if (meal.seconds <= 0) throw std::runtime_error("the seconds have to be more than 0");
    return meal;
}
