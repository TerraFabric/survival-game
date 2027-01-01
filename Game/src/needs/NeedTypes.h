#pragma once

#include <cstdint>
#include <string>
#include <vector>

inline constexpr float worstNeed = 100;

// What a mood leaves of his strength and speed: 0.8 is a fifth less, and 1 changes nothing.
struct MoodEffects
{
    float carrying = 1; // what he can hold in his hands
    float working = 1;  // crafting
    float walking = 1;
};

// So much worse another need gets while he has this mood, such as sadness when he is hungry
struct NeedGrowth
{
    std::uint16_t need = 0; // its place in NeedTypes
    float perMinute = 0;
};

// How a player feels once a need is this bad, such as "Hungry"
struct Mood
{
    float from; // above 0, up to worstNeed
    std::string name;
    std::string about; // what it does, and what helps
    MoodEffects effects;
    std::vector<NeedGrowth> adds;
};

// Something that gets worse, such as hunger with time: from 0, which is fine, to worstNeed. Never changes while the game runs.
struct NeedType
{
    std::string id;   // in files
    std::string icon; // in notebook.json
    float perMinute = 0; // less than 0: it gets better by itself
    std::vector<Mood> moods; // the worst one last
};

// 0: he doesn't notice it. 1 is the first mood of this need, and so on
int GetMoodLevel(const NeedType& type, float need);

// Data of the scene, on both sides: all needs from assets/data/needs.json. Works like ItemTypes.
class NeedTypes
{
public:
    explicit NeedTypes(const std::string& path); // throws a std::runtime_error that says what is wrong in the file

    std::uint16_t GetNumber(const std::string& id) const; // throws if there is no such need
    const std::vector<NeedType>& GetAll() const { return m_Types; }

    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<NeedType> m_Types;
    std::string m_Hash;
};
