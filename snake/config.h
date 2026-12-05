// Configuracao do SNAKE: troque aqui os pinos pra combinar com a sua montagem.
// Os numeros sao GPIOs da ESP32 (o "G" ou "IO" escrito na placa).
#pragma once

// ---------------------------------------------------------------- tela ILI9341 (SPI)
// Padrao pra ESP32 DevKit comum (SPI "VSPI"). Pra ESP32-S3, veja o README.
#define TELA_SCK   18
#define TELA_MOSI  23
#define TELA_CS     5
#define TELA_DC     2
#define TELA_RST    4    // se o RESET da tela estiver ligado no EN/3V3, use -1

// Velocidade do SPI. 40 MHz funciona na maioria das telas; com fios jumper longos,
// se aparecer chiado ou cor errada, baixe pra 20000000.
#define TELA_SPI_HZ 40000000

// Algumas telas "clone" de ILI9341 ficam com a imagem espelhada ou com as cores trocadas.
// Se for o seu caso, troque -1 pelo valor que funciona na sua tela (ex.: 0x20, 0x48, 0x88).
#define TELA_MADCTL -1

// ---------------------------------------------------------------- botoes
// Cada botao vai de um GPIO ate o GND (sem resistor: a ESP32 liga o pull-up interno).
// Nao use os GPIOs 34-39 da ESP32 classica: eles nao tem pull-up interno.
#define BOTAO_CIMA      32
#define BOTAO_BAIXO     33
#define BOTAO_ESQUERDA  25
#define BOTAO_DIREITA   26
#define BOTAO_A         27   // confirma nas telas
#define BOTAO_START     14   // pausa no jogo / volta pro titulo no fim de jogo
