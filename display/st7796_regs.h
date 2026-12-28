#pragma once

#define ST7796_MADCTL_MY 0x80  // mirror rows (flip vertically)
#define ST7796_MADCTL_MX 0x40  // mirror columns (flip horizontally)
#define ST7796_MADCTL_MV 0x20  // swap rows and columns (rotate 90)
#define ST7796_MADCTL_BGR 0x08 // panel is wired blue-green-red

typedef enum {
    ST7796_SWRESET = 0x01, // software reset
    ST7796_SLPIN = 0x10,
    ST7796_SLPOUT = 0x11,  // wake up from sleep
    ST7796_INVON = 0x21,   // invert colors (some panels need it, see below)
    ST7796_DISPON = 0x29,  // turn the display on
    ST7796_DISPOFF = 0x28, // turn the display off
    ST7796_CASET = 0x2A,   // column range ("from x to x")
    ST7796_RASET = 0x2B,   // row range ("from y to y")
    ST7796_RAMWR = 0x2C,   // "here come pixels"
    ST7796_MADCTL = 0x36,  // memory access control: rotation + RGB/BGR order
    ST7796_COLMOD = 0x3A   // pixel format
} st7796_commands;

typedef enum {
    DISPLAY_ROTATION_0 = ST7796_MADCTL_MX | ST7796_MADCTL_BGR,   // portrait
    DISPLAY_ROTATION_90 = ST7796_MADCTL_MV | ST7796_MADCTL_BGR,  // landscape
    DISPLAY_ROTATION_180 = ST7796_MADCTL_MY | ST7796_MADCTL_BGR, // portrait, upside down
    DISPLAY_ROTATION_270 = ST7796_MADCTL_MY | ST7796_MADCTL_MX | ST7796_MADCTL_MV |
        ST7796_MADCTL_BGR, // landscape, the other way
    DISPLAY_ROTATION_COUNT
} display_rotation;
