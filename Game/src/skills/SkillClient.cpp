#include "skills/Skills.h"

#include "notice/NoticeClient.h"
#include "skills/SkillTypes.h"
#include "ui/ArtClient.h"

#include <vox/network/Client.h>

#include <string>

static void ReceiveSkills(vox::Scene& scene, const SkillsMessage& message)
{
    auto& skills = scene.Get<Skills>();
    const auto& types = scene.Get<SkillTypes>().GetAll();
    for (std::size_t i = 0; i < skills.list.size() && i < message.skills.size() && i < types.size(); ++i) // the first message is no news, the list is still empty
        if (const int level = message.skills[i].level; level > skills.list[i].level) ShowNotice(scene, types[i].name + " is now level " + std::to_string(level));
    skills.list = message.skills;
}

void AddSkillsToClient(vox::Scene& scene)
{
    for (const SkillType& type : scene.Get<SkillTypes>().GetAll()) CheckPicture(scene, type.icon); // now, and not when someone opens the recipes
    scene.Add<Skills>();
    scene.Get<vox::Client>().On<SkillsMessage>([&scene](const SkillsMessage& message) { ReceiveSkills(scene, message); });
}
