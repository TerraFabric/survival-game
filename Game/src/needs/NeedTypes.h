#pragma once

#include <cstdint>
#include <string>
#include <vector>

inline constexpr float worstNeed = 100;

// How a player feels once a need is this bad, such as "Hungry"
struct Mood
{
    float from; // above 0, up to worstNeed
    std::string name;
    std::string about; // what he should do
};

// Something that gets worse with time, such as hunger: from 0, which is fine, to worstNeed. Never changes while the game runs.
struct NeedType
{
    std::string id;   // in files
    std::string icon; // in notebook.json
    float perMinute;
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
