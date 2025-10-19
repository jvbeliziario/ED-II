#ifndef GERENCIADOR_H
#define GERENCIADOR_H

#include "utilitarios_pgm.h"

#define MAX_FILENAME 100
#define IMAGES_FILE "images.bin"
#define KEYS_FILE "keys.bin"

typedef struct {
    char nome[MAX_FILENAME];
    long offset;
    int tamanho_total; 
    int linhas;
    int colunas;
    int max_gray;
    int limiar; 
    int ativo; 
} KeyRecord;

// Funções de gerenciamento

/**
 * Insere uma nova imagem, aplicando limiarização e compressão.
 * @param pgm_filename Arquivo PGM de entrada.
 * @param nome_imagem Nome lógico para armazenar.
 * @param limiar Valor do limiar (0-255) para binarização.
 */
int insert_image(const char *pgm_filename, const char *nome_imagem, int limiar);

/**
 * Lista todas as imagens ativas no arquivo de chaves.
 */
void list_images();

/**
 * Encontra um registro de chave pelo nome e limiar.
 * @param nome Nome lógico da imagem.
 * @param limiar Limiar usado na binarização.
 * @return Ponteiro para KeyRecord (deve ser liberado com free()) ou NULL.
 */
KeyRecord* find_key_by_name_and_limiar(const char *nome, int limiar);

/**
 * Exporta uma imagem (descomprimida) para um arquivo PGM.
 * @param nome_imagem Nome lógico da imagem.
 * @param limiar Limiar usado na binarização (para encontrar a imagem).
 * @param output_filename Arquivo PGM de saída.
 */
int export_image(const char *nome_imagem, int limiar, const char *output_filename);

/**
 * Remove (logicamente) uma imagem do banco de dados.
 * @param nome_imagem Nome lógico da imagem.
 * @param limiar Limiar usado na binarização (para encontrar a imagem).
 */
int delete_image(const char *nome_imagem, int limiar);

/**
 * Compacta o arquivo 'images.bin', removendo fisicamente os dados de
 * imagens marcadas como inativas.
 */
void compact_images();

// --- Funções Adicionadas/Modificadas para Reconstrução ---

/**
 * Lê e descomprime uma imagem do 'images.bin' a partir de um offset.
 * @param offset O offset no arquivo images.bin.
 * @return Ponteiro para a Imagem (deve ser liberado com liberar_imagem()).
 */
Image* read_image_from_offset(long offset);

/**
 * Encontra todos os registros de chave ativos com um nome específico.
 * @param nome Nome lógico da imagem.
 * @param num_keys Ponteiro para armazenar o número de chaves encontradas.
 * @return Um array de ponteiros para KeyRecord (deve ser liberado).
 */
KeyRecord** find_keys_by_name(const char *nome, int *num_keys);


#endif