# nokia-games-esp32

Joguinhos do celular Nokia adaptados para a ESP32.

> Projeto feito por fã, sem qualquer vínculo com a Nokia. Todos os jogos, desenhos e linhas de código aqui presentes são originais.

[Read in English](README.md)

## Os jogos

### [SNAKE](snake/)

<p>
  <img src="images/snake-title.png" width="240" alt="Tela de título do SNAKE">
  <img src="images/snake.gif" width="240" alt="SNAKE rodando">
</p>

Nove níveis de velocidade, e sua melhor pontuação fica salva.

### [SPACE STRIKE](space-strike/)

<p>
  <img src="images/space-strike-title.png" width="240" alt="Tela de título do SPACE STRIKE">
  <img src="images/space-strike.gif" width="240" alt="SPACE STRIKE rodando">
  <img src="images/space-strike-boss.png" width="240" alt="Chefe do SPACE STRIKE">
</p>

Sua pequena nave contra ondas de naves inimigas, com um polvo gigante esperando no final de cada fase. Segure **A** para atirar. **B** dispara o último item que você coletou: um míssil, um laser ou uma parede que varre a tela.

### [BOUNCY BALL](bouncy-ball/)

<p>
  <img src="images/bouncy-ball-title.png" width="240" alt="Tela de título do BOUNCY BALL">
  <img src="images/bouncy-ball.gif" width="240" alt="BOUNCY BALL rodando">
</p>

Role e pule por fases de tijolo. Pegue todas as argolas douradas pra abrir a saída e fuja dos espinhos e dos ouriços. Encostou numa bandeira, é dali que você volta se perder uma vida.

## O que você precisa

- Uma **ESP32** (DevKit comum ou ESP32-S3)
- Uma destas telas SPI (recomendadas, mas se quiser adaptar para outra tela, sem problema. Sugiro até contribuir com o repositório com outras adaptações de tela):

  | Tela | Tamanho |
  |------|---------|
  | ILI9341 (2.4" ou 2.8") | 240x320, em pé ou deitada |
  | ST7789 | 240x320, 240x240 ou 170x320 |
  | ST7735 (1.8") | 128x160 |

- **6 botões** (o SPACE STRIKE usa um 7º, o B), cada um entre um GPIO e o GND
- Uma campainha passiva, se quiser som (opcional)

Cada pasta de jogo tem um `config.h`. Tire o `//` da linha da sua tela, confira os pinos e grave. O jogo se ajusta sozinho ao tamanho.

```cpp
// #define DISPLAY_ILI9341_240x320
#define DISPLAY_ST7789_240x240
```

<img src="images/screen-sizes.png" alt="BOUNCY BALL em quatro telas diferentes">

Bibliotecas (todas no Gerenciador de Bibliotecas da Arduino IDE): **Adafruit GFX**, **Adafruit ILI9341** e **Adafruit ST7735 and ST7789**.

## Bora fazer junto

Isso começou como uma brincadeira para rodar no meu projeto do Brick Game e eu adoraria ver crescer. Se você criou um jogo no mesmo espírito, conseguiu rodar um em uma tela que não está na lista, encontrou um bug ou simplesmente tem uma ideia, abra uma issue ou envie um pull request. Cada jogo fica em sua própria pasta com os mesmos arquivos `config.h` e `hardware.h`, então copiar um é a forma mais rápida de começar um novo.

Só tem uma regra: nada de copiar. Arte, nome e código dos jogos antigos ficam de fora, só o clima vem junto.
