## Pin configuration for SD card reader
[Reader used](https://www.sparkfun.com/sparkfun-sd-mmc-card-breakout.html)
| READER| PI PICO| Notes                                |
|--------|---------|--------------------------------------|
| VCC | 3V3     |                                      |
| GND | GND     |                                      |
| D0  | MISO (4)|                                      |
| D3  | CS   (5)| 8 * MHZ                              |
| CMD | MOSI (3)|                                      |
| CLK | CLK  (2)|                                      |
| CD  | ANY     | GND of SD Card, add external pullup  |
| D1| N/A    |                                      |
| D2 | N/A    |                                      |
| WP | N/A     |                                      |