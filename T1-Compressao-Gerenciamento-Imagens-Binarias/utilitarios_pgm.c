#include "utilitarios_pgm.h"
#include <string.h>

// FUNÇÕES
// Função para liberar memória da imagem
void liberar_imagem(Image *img) {
    if (img) {
        if (img->pixels) {
            free(img->pixels);
        }
        free(img);
    }
}
// Função para ler uma imagem PGM do arquivo
Image* ler_pgm(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("Erro: Não foi possível abrir o arquivo %s\n", filename);
        return NULL;
    }

    Image *img = (Image*)malloc(sizeof(Image));
    if (!img) {
        printf("Erro: Falha na alocação de memória\n");
        fclose(file);
        return NULL;
    }

    char header_line[256];
    int is_p2_format = 0;  // Flag para indicar se é formato P2 (ASCII)
    
    if (!fgets(header_line, sizeof(header_line), file)) {
        printf("Erro: Falha ao ler cabeçalho PGM\n");
        free(img);
        fclose(file);
        return NULL;
    }
    
    // Verifica se é P2 (ASCII) ou P5 (binário)
    if (strncmp(header_line, "P2", 2) == 0) {
        is_p2_format = 1;
        img->formato = 2;
    } else if (strncmp(header_line, "P5", 2) == 0) {
        is_p2_format = 0;
        img->formato = 5;
    } else {
        printf("Erro: Formato PGM inválido (esperado P2 ou P5)\n");
        free(img);
        fclose(file);
        return NULL;
    }

    do {
        if (!fgets(header_line, sizeof(header_line), file)) {
            printf("Erro: Falha ao ler cabeçalho PGM\n");
            free(img);
            fclose(file);
            return NULL;
        }
    } while (header_line[0] == '#');

    if (sscanf(header_line, "%d %d", &img->header.colunas, &img->header.linhas) != 2) {
        printf("Erro: Falha ao ler dimensões do cabeçalho\n");
        free(img);
        fclose(file);
        return NULL;
    }

    if (!fgets(header_line, sizeof(header_line), file)) {
        printf("Erro: Falha ao ler valor máximo de cinza\n");
        free(img);
        fclose(file);
        return NULL;
    }
    sscanf(header_line, "%d", &img->header.max_gray);

    img->header.tamanho_pixels = img->header.linhas * img->header.colunas;
    img->pixels = (unsigned char*)malloc(img->header.tamanho_pixels);
    if (!img->pixels) {
        printf("Erro: Falha na alocação de memória para pixels\n");
        free(img);
        fclose(file);
        return NULL;
    }

    // Lê os pixels dependendo do formato
    if (is_p2_format) {
        // Formato P2 (ASCII) - lê valores pixel por pixel
        for (size_t i = 0; i < img->header.tamanho_pixels; i++) {
            int pixel_value;
            if (fscanf(file, "%d", &pixel_value) != 1) {
                printf("Erro: Falha ao ler pixel %ld no formato P2\n", i);
                liberar_imagem(img);
                fclose(file);
                return NULL;
            }
            img->pixels[i] = (unsigned char)pixel_value;
        }
    } else {
        // Formato P5 (binário) - lê todos os pixels de uma vez
        if (fread(img->pixels, 1, img->header.tamanho_pixels, file) != img->header.tamanho_pixels) {
            printf("Erro: Falha ao ler pixels da imagem\n");
            liberar_imagem(img);
            fclose(file);
            return NULL;
        }
    }

    fclose(file);
    return img;
}

// Função para escrever uma imagem PGM no arquivo
int escrever_pgm(const char *filename, Image *img) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        printf("Erro: Não foi possível criar o arquivo %s\n", filename);
        return 0;
    }
    
    // Escreve o cabeçalho com base no formato da imagem
    if (img->formato == 2) {
        // Formato P2 (ASCII)
        fprintf(file, "P2\n%d %d\n%d\n", 
                img->header.colunas, img->header.linhas, img->header.max_gray);
        
        // Escreve pixels em formato ASCII
        for (size_t i = 0; i < img->header.tamanho_pixels; i++) {
            fprintf(file, "%d", img->pixels[i]);
            // Adiciona espaço ou nova linha para formatação
            if ((i + 1) % img->header.colunas == 0) {
                fprintf(file, "\n");
            } else {
                fprintf(file, " ");
            }
        }
    } else {
        // Formato P5 (binário) - comportamento original
        fprintf(file, "P5\n%d %d\n%d\n", 
                img->header.colunas, img->header.linhas, img->header.max_gray);
        
        if (fwrite(img->pixels, 1, img->header.tamanho_pixels, file) != img->header.tamanho_pixels) {
            printf("Erro: Falha ao escrever pixels\n");
            fclose(file);
            return 0;
        }
    }
    
    fclose(file);
    return 1;
}

// Função para escrever uma imagem PGM no arquivo com formato específico
int escrever_pgm_formato(const char *filename, Image *img, int formato) {
    // Temporariamente altera o formato da imagem
    int formato_original = img->formato;
    img->formato = formato;
    
    int resultado = escrever_pgm(filename, img);
    
    // Restaura o formato original
    img->formato = formato_original;
    
    return resultado;
}

// Função para aplicar negativo na imagem
void aplicar_negativo(Image *img) {
    if (!img || !img->pixels) return;
    size_t total_pixels = img->header.tamanho_pixels;
    int max_gray = img->header.max_gray;
    for (size_t i = 0; i < total_pixels; i++) {
        img->pixels[i] = max_gray - img->pixels[i];
    }
}

// Função para aplicar limiarização na imagem
void aplicar_limiarizacao(Image *img, int limiar) {
    if (!img || !img->pixels) return;
    size_t total_pixels = img->header.tamanho_pixels;
    int max_gray = img->header.max_gray;
    for (size_t i = 0; i < total_pixels; i++) {
        img->pixels[i] = (img->pixels[i] >= limiar) ? max_gray : 0;
    }
}


int* compress_rle(Image *img, int *num_counts) {
    if (!img || !img->pixels || img->header.tamanho_pixels == 0) {
        *num_counts = 0;
        return NULL;
    }

    size_t total_pixels = img->header.tamanho_pixels;
    
    int capacity = total_pixels / 2 + 1; 
    int *counts = (int*)malloc(capacity * sizeof(int));
    if (!counts) {
        *num_counts = 0;
        return NULL;
    }

    *num_counts = 0;
    unsigned char current_val = img->pixels[0];
    int current_count = 0;

    for (size_t i = 0; i < total_pixels; i++) {
        if (img->pixels[i] == current_val) {
            current_count++;
        } else {
            if (*num_counts >= capacity) {
                capacity *= 2;
                int *new_counts = (int*)realloc(counts, capacity * sizeof(int));
                if (!new_counts) {
                    free(counts);
                    *num_counts = 0;
                    return NULL;
                }
                counts = new_counts;
            }
            counts[*num_counts] = current_count;
            (*num_counts)++;

            // Reseta para o novo valor
            current_val = img->pixels[i];
            current_count = 1;
        }
    }

    // Adiciona a última contagem
    if (*num_counts >= capacity) {
        capacity++;
        int *new_counts = (int*)realloc(counts, capacity * sizeof(int));
        if (new_counts) {
            counts = new_counts;
        }
    }
    counts[*num_counts] = current_count;
    (*num_counts)++;

    //realocar para o tamanho exato
    int *final_counts = (int*)realloc(counts, (*num_counts) * sizeof(int));
    if (!final_counts) return counts;

    return final_counts;
}


unsigned char* decompress_rle(int *counts, int num_counts, unsigned char first_pixel, size_t total_pixels, int max_gray) {
    unsigned char *pixels = (unsigned char*)malloc(total_pixels);
    if (!pixels) {
        return NULL;
    }

    unsigned char current_val = first_pixel;
    unsigned char other_val = (current_val == 0) ? max_gray : 0;
    size_t pixel_index = 0;

    for (int i = 0; i < num_counts; i++) {
        int run_length = counts[i];
        for (int j = 0; j < run_length; j++) {
            if (pixel_index < total_pixels) {
                pixels[pixel_index] = current_val;
                pixel_index++;
            }
        }
        // Alterna o valor
        unsigned char temp = current_val;
        current_val = other_val;
        other_val = temp;
    }

    // Verifica se o número de pixels bate (pra debug)
    if (pixel_index != total_pixels) {
        printf("Aviso: Descompressão RLE gerou %ld pixels, esperado %ld\n", pixel_index, total_pixels);
    }

    return pixels;
}