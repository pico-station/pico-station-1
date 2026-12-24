#pragma once
#include "../../libs/engine/engine.h"

#ifndef PICOSTATION1_SD_H
#define PICOSTATION1_SD_H

bool initialize_reader();
bool card_inserted();
const game_header_t* load_game();

#endif //PICOSTATION1_SD_H