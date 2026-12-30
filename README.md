# Pajitnov CYD

A falling-block game for a 4.0" "Cheap Yellow Display" (ESP32), played with an Xbox One controller over Bluetooth. Inspired by Tetris and named after its creator, Alexey Pajitnov.

## What you need
- 4.0" ESP32-32E display board, 320x480, ST7796 screen (tested on a Hosyond)
- Xbox One controller, model 1708 (the only one tested)
- USB cable
- [PlatformIO](https://platformio.org/)

There is nothing to wire up. The touchscreen is not used.

## Flash it
```
pio run -t upload
```
The first build downloads several hundred MB of tools and libraries.

## Connect a controller
1. Turn the controller on.
2. Hold its small pair button until the Xbox light blinks fast.

After that, the Xbox button is enough to reconnect.

To switch to a different controller, hold BOOT on the board for 3 seconds. This forgets the current one. Then pair the new one as above.

## Controls
| Button | Action |
|---|---|
| D-pad or left stick, left/right | Move; hold to slide |
| D-pad or left stick, down | Fall faster |
| A | Start, rotate |
| B | Drop instantly |
| Menu | Pause, resume |
| B, while paused | Restart, after asking |

If the controller disconnects, the game pauses until it is back.

## Scoring
| Rows at once | Points |
|---|---|
| 1 | 100 x level |
| 2 | 300 x level |
| 3 | 500 x level |
| 4 | 800 x level |

The level goes up every 10 rows, and pieces fall faster until level 12. The best score is saved on the board. It survives power-off and normal flashing, but not a full flash erase.

## The code
- `src/core`: the rules, button timing and screen flow. No hardware code, so it can be tested on a PC.
- `src/hw`: screen, controller, saved score.
- `test/host`: tests for `src/core`. To run them all with `g++`:
```
for t in game app advert; do
  g++ -std=c++11 -Wall -Wextra -Isrc test/host/test_$t.cpp src/core/*.cpp -o /tmp/test && /tmp/test
done
```

Built with [Bluepad32](https://github.com/ricardoquesada/bluepad32), through [pio-framework-bluepad32](https://github.com/maxgerhardt/pio-framework-bluepad32), and [LovyanGFX](https://github.com/lovyan03/LovyanGFX).
