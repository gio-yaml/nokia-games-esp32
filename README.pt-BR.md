# nokia-games-esp32

Joguinhos pra ESP32 com cara dos celulares que a gente levava no bolso no começo dos anos 2000: pixel grandão, tela verde e aquele "só mais uma partida" antes de dormir.

> Projeto de fã, sem ligação com a Nokia. Todos os jogos, desenhos e o código daqui são próprios.

[Read in English](README.md)

## Os jogos

### [SNAKE](snake/)

<p>
  <img src="images/snake-title.png" width="240" alt="Tela de título do SNAKE">
  <img src="images/snake.gif" width="240" alt="SNAKE rodando">
</p>

Esse você conhece: coma, cresça e não bata na parede nem em você mesma. São nove velocidades, e o recorde fica salvo na placa.

### [SPACE STRIKE](space-strike/)

<p>
  <img src="images/space-strike-title.png" width="240" alt="Tela de título do SPACE STRIKE">
  <img src="images/space-strike.gif" width="240" alt="SPACE STRIKE rodando">
  <img src="images/space-strike-boss.png" width="240" alt="Chefe do SPACE STRIKE">
</p>

Sua navezinha contra ondas de naves inimigas, com um polvo gigante esperando no fim de cada fase. Segure **A** pra atirar. O **B** usa o último item que você pegou: míssil, laser ou uma parede que limpa a tela. São cinco fases e, quando você zera, tudo recomeça um pouco mais rápido.

### [BOUNCY BALL](bouncy-ball/)

<p>
  <img src="images/bouncy-ball-title.png" width="240" alt="Tela de título do BOUNCY BALL">
  <img src="images/bouncy-ball.gif" width="240" alt="BOUNCY BALL rodando">
</p>

Role e pule por fases de tijolo. Pegue todas as argolas douradas pra abrir a saída e fuja dos espinhos e dos ouriços. Encostou numa bandeira, é dali que você volta se perder uma vida.

## O que você precisa

- Uma **ESP32** (DevKit comum ou ESP32-S3)
- Uma destas telas SPI:

  | Tela | Tamanho |
  |------|---------|
  | ILI9341 (2.4" ou 2.8") | 240x320, em pé ou deitada |
  | ST7789 | 240x320, 240x240 ou 170x320 |
  | ST7735 (1.8") | 128x160 |

- **6 botões** (o SPACE STRIKE usa um 7º, o B), cada um entre um GPIO e o GND
- Um buzzer passivo, se quiser som

Cada pasta de jogo tem um `config.h`. Tire o `//` da linha da sua tela, confira os pinos e grave. O jogo se ajusta sozinho ao tamanho.

```cpp
// #define DISPLAY_ILI9341_240x320
#define DISPLAY_ST7789_240x240
```

<img src="images/screen-sizes.png" alt="BOUNCY BALL em quatro telas diferentes">

Bibliotecas (todas no Gerenciador de Bibliotecas da Arduino IDE): **Adafruit GFX**, **Adafruit ILI9341** e **Adafruit ST7735 and ST7789**.

## Bora fazer junto

Isso começou como brincadeira de fim de semana e eu adoraria ver crescer. Fez um jogo nesse clima? Botou pra rodar numa tela que não está na lista? Achou um bug ou só teve uma ideia? Abre uma issue ou manda um pull request, eu leio tudo. Cada jogo fica na sua pasta com o mesmo `config.h` e `hardware.h`, então copiar um deles é o jeito mais rápido de começar outro.

Só tem uma regra: nada de copiar. Arte, nome e código dos jogos antigos ficam de fora, só o clima vem junto.
