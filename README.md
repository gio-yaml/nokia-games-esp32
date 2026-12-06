# nokia-games-esp32

Tiny games for the ESP32 that feel like the phones we carried around in the early 2000s: chunky pixels, a green screen and "just one more round" before bed.

> Fan project, not affiliated with Nokia. Every game, drawing and line of code here is original.

[Leia em português](README.pt-BR.md)

## The games

### [SNAKE](snake/)

<p>
  <img src="images/snake-title.png" width="240" alt="SNAKE title screen">
  <img src="images/snake.gif" width="240" alt="SNAKE gameplay">
</p>

You know this one: eat, grow, and don't bite the wall or yourself. Nine speed levels, and your best score stays saved on the board.

### [SPACE STRIKE](space-strike/)

<p>
  <img src="images/space-strike-title.png" width="240" alt="SPACE STRIKE title screen">
  <img src="images/space-strike.gif" width="240" alt="SPACE STRIKE gameplay">
  <img src="images/space-strike-boss.png" width="240" alt="SPACE STRIKE boss fight">
</p>

Your little ship against waves of enemy ships, with a giant octopus waiting at the end of every stage. Hold **A** to shoot. **B** fires whatever you picked up last: a missile, a laser or a wall that sweeps the screen. Five stages, and once you beat them it all starts again, a bit faster.

### [BOUNCY BALL](bouncy-ball/)

<p>
  <img src="images/bouncy-ball-title.png" width="240" alt="BOUNCY BALL title screen">
  <img src="images/bouncy-ball.gif" width="240" alt="BOUNCY BALL gameplay">
</p>

Roll and jump through brick levels. Grab every gold ring to open the exit, and keep away from spikes and hedgehogs. Touch a flag and that's where you come back if you lose a life.

## What you need

- An **ESP32** (a regular DevKit or an ESP32-S3)
- One of these SPI screens:

  | Screen | Size |
  |--------|------|
  | ILI9341 (2.4" or 2.8") | 240x320, standing up or lying down |
  | ST7789 | 240x320, 240x240 or 170x320 |
  | ST7735 (1.8") | 128x160 |

- **6 push buttons** (SPACE STRIKE takes a 7th for B), each one between a GPIO and GND
- A passive buzzer, if you want sound

Every game folder has a `config.h`. Uncomment your screen, check the pins and upload. The game resizes itself to fit.

```cpp
// #define DISPLAY_ILI9341_240x320
#define DISPLAY_ST7789_240x240
```

<img src="images/screen-sizes.png" alt="BOUNCY BALL on four different screens">

Libraries (all in the Arduino Library Manager): **Adafruit GFX**, **Adafruit ILI9341** and **Adafruit ST7735 and ST7789**.

## Come build with me

This started as a weekend thing and I'd love to see it grow. Made a game in the same spirit? Got one running on a screen that's not on the list? Found a bug, or just have an idea? Open an issue or send a pull request, I read everything. Each game lives in its own folder with the same `config.h` and `hardware.h`, so copying one is the quickest way to start a new one.

Only one rule: keep it original. No art, names or code from the old phone games, just the feeling.
