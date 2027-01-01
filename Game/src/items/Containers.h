#pragma once

#include "items/Item.h"

// The rules that are the same for every Container, whatever it belongs to.

float GetWeight(const ItemTypes& types, const Item& item); // in kg, the whole pile and what is inside
float GetWeight(const ItemTypes& types, const Container& container);

int GetRoomFor(const ItemTypes& types, const Container& container, const Item& item); // how many of the pile fit
void Store(const ItemTypes& types, Container& container, Item item);                  // ask GetRoomFor before