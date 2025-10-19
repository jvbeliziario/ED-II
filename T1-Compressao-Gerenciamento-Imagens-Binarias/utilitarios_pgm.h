#ifndef UTILITARIOS_PGM_H
#define UTILITARIOS_PGM_H

#include <stdio.h>
#include <stdlib.h>

// Structs
typedef struct {
    int linhas;
    int colunas;
    int max_gray;
    size_t tamanho_pixels;
} ImageHeader;

// Selecione 2 para P2 (ASCII), 5 para P5 (binário)
typedef struct {
    ImageHeader header;
    unsigned char *pixels;
    int formato; 
} Image;

// Protótipos das funções PGM
Image* ler_pgm(const char *filename);
int escrever_pgm(const char *filename, Image *img);
int escrever_pgm_formato(const char *filename, Image *img, int formato);
void aplicar_negativo(Image *img);
void aplicar_limiarizacao(Image *img, int limiar);
void liberar_imagem(Image *img);

/**
 * Comprime os pixels de uma imagem (que deve ser binarizada)
 * @param img A imagem (binarizada) a ser comprimida.
 * @param num_counts Ponteiro para armazenar o número de contagens (tamanho do array retornado).
 * @return Um array de inteiros (int*) com as contagens das sequências.
 */
int* compress_rle(Image *img, int *num_counts);

/**
 * Descomprime dados RLE de volta para um array de pixels.
 * @param counts Array de contagens RLE.
 * @param num_counts O número de elementos no array 'counts'.
 * @param first_pixel O valor do primeiro pixel (0 ou max_gray) para iniciar a sequência.
 * @param total_pixels Número total de pixels que a imagem final deve ter.
 * @param max_gray O valor máximo de cinza (para alternar).
 * @return Um array de pixels (unsigned char*).
 */
unsigned char* decompress_rle(int *counts, int num_counts, unsigned char first_pixel, size_t total_pixels, int max_gray);

#endif