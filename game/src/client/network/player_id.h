#pragma once
#include <string>

// The random ID that tells a server who we are, so we get our things back when we join again.
// It is made the first time and kept in a file in the user's own folder. It says nothing about the person or the computer.
// Only the server may see it: anyone who has it can join as us.
// Every number is another player, to play with two windows on one computer.
std::string playerId(int number);
