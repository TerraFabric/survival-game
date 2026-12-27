#pragma once
#include <entt/entt.hpp>
#include <string>

// The time of the day, and sleeping. The server counts the days, and tells every client.

const float minutesPerDay = 60;  // real minutes for 24 hours in the game
const double firstMorning = 9.0 / 24; // when a new world begins, in days
const float sleepSpeed = 30;     // how much faster time goes while all players sleep

float hourOf(double days);   // from 0 up to 24
float darkness(float hour);  // 0 in the day, 1 at night, and in between at dawn and dusk

std::string sleepProblem(const entt::registry& registry, entt::entity player, entt::entity bed); // empty if he can
bool isAsleep(const entt::registry& registry, entt::entity player);
bool isEveryoneAsleep(const entt::registry& registry); // false if nobody is there
