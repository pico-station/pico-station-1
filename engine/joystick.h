#pragma once
#include <stdint.h>

/**
 * \brief Registers the 4 joystick pins as buttons. Call once at startup.
 * \param up_pin The pin for the UP direction from the joystick.
 * \param down_pin The pin for the DOWN direction from the joystick.
 * \param right_pin The pin for the RIGHT direction from the joystick.
 * \param left_pin The pin for the LEFT direction from the joystick.
 */
void joystick_register(uint8_t up_pin, uint8_t down_pin, uint8_t right_pin, uint8_t left_pin);

/**
 * \brief Tracks the center and fires its callbacks. Call every loop while a game is running.
 */
void joystick_update();

/**
 * \brief Restarts the hold timer of the center. Call when a game starts.
 */
void joystick_restart_center_hold();
