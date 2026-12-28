#include "prediction.h"
#include "client/network/connection.h"

void Prediction::update(entt::registry& registry, entt::entity player, const Command& now, Connection& connection) {
    if (!started) start = stateOf(registry, player);
    started = true;
    if (unanswered.size() >= mostUnanswered) return; // the server is not answering, so wait for it

    // Turning the camera while walking changes the direction a bit in every frame. That is like the angle below.
    bool otherKeys = glm::distance(now.walk, current.walk) > 0.1f || now.run != current.run || now.look != current.look || now.attack != current.attack || now.automatic != current.automatic || now.vault;
    if (current.seconds > 0 && (otherKeys || current.seconds + now.seconds > tickSeconds)) finish(registry, player, connection);

    current.walk = now.walk;
    current.run = now.run;
    current.look = now.look;
    current.attack = now.attack;
    current.angle = now.angle; // the newest one counts. A command for every bit that the mouse moves would be too many
    current.automatic = now.automatic;
    current.vault |= now.vault;
    current.seconds += now.seconds;

    // Always from the start of the command, so the server gets exactly the same result with one step.
    setState(registry, player, start);
    stepPlayer(registry, player, current);
}

void Prediction::finish(entt::registry& registry, entt::entity player, Connection& connection) {
    setState(registry, player, start);
    stepPlayer(registry, player, current);
    start = stateOf(registry, player);
    unanswered.push_back(current);
    current = {};
    ++number;

    // Send all that are unanswered, so it doesn't matter if a message gets lost.
    Message message(MessageKind::Commands);
    message.put(number - unsigned(unanswered.size()) + 1); // the number of the first one
    message.put(static_cast<unsigned char>(unanswered.size()));
    for (const Command& command : unanswered) message.putCommand(command);
    connection.send(message, false);
}

void Prediction::correct(entt::registry& registry, entt::entity player, unsigned lastDone, const PlayerState& state) {
    while (!unanswered.empty() && number - unanswered.size() < lastDone) unanswered.pop_front();

    // The answer is a bit old. Start there, and do again what the server has not seen yet.
    setState(registry, player, state);
    for (const Command& command : unanswered) stepPlayer(registry, player, command);
    start = stateOf(registry, player);
    started = true;
}
