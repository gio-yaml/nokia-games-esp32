# nokia-games-esp32

Joguinhos feitos por fãs, no clima dos celulares antigos, para rodar numa ESP32 com tela ILI9341 e botões.

> Projeto de fã, sem ligação com a Nokia. Os jogos, os desenhos e o código são próprios.

## Jogos

| Jogo | Pasta | O que é |
|------|-------|---------|
| SNAKE | [`snake/`](snake/) | A cobrinha: coma, cresça e não bata na parede nem em você mesma. |

## O que você precisa

- Uma **ESP32** (DevKit comum ou ESP32-S3).
- Uma **tela ILI9341** SPI de 2.4" ou 2.8" (240x320).
- **6 botões** (push button comum): cima, baixo, esquerda, direita, A e START.
- Fios jumper e uma protoboard.

## Antes de tudo: monte os botões

Os jogos esperam **botões comuns ligados no GND**. Cada botão tem dois lados:

- um lado vai num **GPIO** da ESP32;
- o outro lado vai no **GND**.

Não precisa de resistor: o jogo liga o pull-up interno da ESP32. Apertou, o pino vai pra 0 e o jogo entende.

Pinos padrão (ESP32 DevKit). Dá pra trocar no `config.h` de cada jogo:

| Botão | GPIO | Pra que serve |
|-------|------|---------------|
| Cima | 32 | direção / escolher no menu |
| Baixo | 33 | direção / escolher no menu |
| Esquerda | 25 | direção / diminuir nível |
| Direita | 26 | direção / aumentar nível |
| A | 27 | confirmar |
| START | 14 | pausar / voltar pro título |

> Na ESP32 clássica, **não use os GPIOs 34 a 39** pros botões: eles não têm pull-up interno.

## Tela ILI9341

| Tela | ESP32 DevKit |
|------|--------------|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO 5 |
| RESET | GPIO 4 |
| DC | GPIO 2 |
| SDI (MOSI) | GPIO 23 |
| SCK | GPIO 18 |
| LED | 3V3 |
| SDO (MISO) | não precisa |

### Usando ESP32-S3

Os pinos da DevKit comum não existem todos na S3. Um jeito que funciona: troque no `config.h` para, por exemplo,
`TELA_SCK 12`, `TELA_MOSI 11`, `TELA_CS 10`, `TELA_DC 9`, `TELA_RST 8`
e os botões para GPIOs livres como 4, 5, 6, 7, 15 e 16.
Evite os GPIOs 0, 3, 45 e 46 (usados na hora de ligar) e, em placas com PSRAM octal (N8R8, N16R8), os GPIOs 33 a 37.

### A imagem saiu espelhada ou com cor estranha?

Algumas telas "clone" de ILI9341 não seguem o padrão. No `config.h`, troque `TELA_MADCTL -1` por um destes valores
e teste até a imagem ficar certa: `0x48`, `0x88`, `0x20`, `0xE8`.

Se aparecer chiado com fios longos, baixe `TELA_SPI_HZ` para `20000000`.

## Como gravar

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software).
2. Em **Placas**, instale **esp32** (da Espressif).
3. Em **Bibliotecas**, instale **Adafruit ILI9341** (ela já instala a Adafruit GFX junto).
4. Abra a pasta do jogo (ex.: `snake/snake.ino`).
5. Ajuste os pinos no `config.h`, se a sua montagem for diferente.
6. Escolha a placa (**ESP32 Dev Module** ou **ESP32S3 Dev Module**), a porta, e clique em **Carregar**.

## SNAKE

- **Setas**: mudam a direção da cobra (dá pra apertar duas curvas rápidas seguidas).
- **START**: pausa.
- **Na tela de título**: cima/baixo escolhem, esquerda/direita mudam o nível (1 a 9), **A** começa.
- **Fim de jogo**: **A** joga de novo, **START** volta pro título.
- Cada comida vale o número do nível em pontos. O nível e o recorde ficam salvos na placa.
