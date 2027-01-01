#include "needs/Needs.h"

#include <algorithm>

MoodEffects GetEffects(vox::Scene& scene, const Moods& moods)
{
    const std::vector<NeedType>& types = scene.Get<NeedTypes>().GetAll();
    MoodEffects together;
    for (std::size_t i = 0; i < types.size() && i < moods.levels.size(); ++i)
    {
        const int level = std::min(moods.levels[i], static_cast<int>(types[i].moods.size()));
        if (level <= 0) continue; // he feels fine
        const MoodEffects& effects = types[i].moods[level - 1].effects;
        together.carrying *= effects.carrying;
        together.working *= effects.working;
        together.walking *= effects.walking;
    }
    return together;
}
