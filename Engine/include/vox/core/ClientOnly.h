#pragma once

// Headers that are only for the game include this. Everything that uses the "engine" library has VOX_CLIENT.
#ifndef VOX_CLIENT
#error "This is only for the game. A server has no window, no input and no pictures. See the lines above for who included it."
#endif
