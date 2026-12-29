---
name: add-synced-component
description: Send a new component or value from the server to all players of the survival game, or add a new network message. Use when the client has to know something new about the world, such as a burning fire or a player's health.
---

# Send something new to the players

First choose how:

| It is | Use |
| --- | --- |
| about a thing in the world, and changes now and then | a component in the World message, below |
| about a player, and changes all the time | `PlayerState` in `shared/player.h`, sent with Moves. `stateOf` and `setState` have to handle it |
| only for one player | a message like Skills in `Server::sendSkills` |
| calculated from what the client already has | nothing |

## A component in the World message

1. Make a struct in `game/src/shared`. Plain numbers only: no pointers, `std::string` or `std::vector`, because the bytes are sent as they are.
2. In `shared/world_message.cpp`, add `putPart<Name>` to `putEntity` and `getPart<Name>` to `WorldCopy::read`, **at the same place in the order**.
3. If it has a number that is used as a place in a list, check it after reading, as is done for `Item`.
4. If it has an entity in it, write and read it by hand: the client has other numbers. See how `Container` does it with `putList` and `getList`.
5. On the server, set `changed = true` when it changes. Everything around each player is compared then, and what is different is sent, so don't do that every tick.
6. If it belongs to a player and should stay after they leave, add it to `SavedPlayer`.
7. To keep it when the game closes, write and read it in `server/saved_world.cpp`, also for a player. Use text ids there, and give it a usual value for older files.

## A new message

Add a kind to `MessageKind` with a comment that says who sends it, and never change `Hello`. The server reads it in `Server::receive`, and the client in `WorldScene::read`.
Everything from a client has to be checked: `isAllRead`, numbers in range, `std::isfinite` for floats. `receive` returns false for what no real game would send.

To try it, open two windows on one computer: `--host`, and `--join 127.0.0.1 --player 2`. Look at both.
