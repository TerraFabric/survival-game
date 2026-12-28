#include "player_movement.h"
#include "client/settings/settings.h"
#include "player_camera.h"
#include "player_look.h"

void PlayerMovement::update(float seconds) {
    auto isDown = [&](Action action) { return input().isDown(keyOf(action)); };
    Command command;
    const glm::vec2 keys(isDown(Action::Right) - isDown(Action::Left), isDown(Action::Down) - isDown(Action::Up));
    const glm::vec3 walk = wayOnScreen(registry(), keys);
    command.walk = {walk.x, walk.z};
    command.run = isDown(Action::Run);
    command.vault = input().wasPressed(keyOf(Action::Jump));
    command.seconds = seconds;
    const PlayerLook& look = *findBehavior<PlayerLook>(registry(), entity());
    if (std::optional<float> angle = look.angle()) {
        command.look = true;
        command.angle = *angle;
        command.attack = look.attacks();
    }
    const glm::vec2 way = autoWalk.update(registry(), entity(), command.run, seconds);
    if (way != glm::vec2(0) && command.walk == glm::vec2(0) && !command.vault && !command.attack) { // his own keys come first
        command.walk = way;
        command.automatic = true;
    }
    prediction.update(registry(), entity(), command, connection);
}

void PlayerMovement::correct(unsigned lastDone, const PlayerState& state) { prediction.correct(registry(), entity(), lastDone, state); }
