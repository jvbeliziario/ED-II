#include "gerenciador.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

// Função para ler uma imagem do arquivo de imagens a partir do offset
Image* read_image_from_offset(long offset) {
    FILE *images_file = fopen(IMAGES_FILE, "rb");
    if (!images_file) {
        printf("Erro: Não foi possível abrir %s\n", IMAGES_FILE);
        return NULL;
    }
    
    if (fseek(images_file, offset, SEEK_SET) != 0) {
        printf("Erro: Falha ao posicionar no arquivo\n");
        fclose(images_file);
        return NULL;
    }
    
    Image *img = (Image*)malloc(sizeof(Image));
    if (!img) {
        printf("Erro: Falha na alocação de memória\n");
        fclose(images_file);
        return NULL;
    }
    
    // 1. Leitura do cabeçalho PGM 
    if (fread(&img->header, sizeof(ImageHeader), 1, images_file) != 1) {
        printf("Erro: Falha ao ler cabeçalho da imagem\n");
        free(img);
        fclose(images_file);
        return NULL;
    }

    // 2. Ler os dados RLE
    unsigned char first_pixel;
    size_t compressed_size;
    
    if (fread(&first_pixel, sizeof(unsigned char), 1, images_file) != 1) { /*...*/ }
    if (fread(&compressed_size, sizeof(size_t), 1, images_file) != 1) { /*...*/ }
    
    int *counts = (int*)malloc(compressed_size);
    if (!counts) { /*...*/ }
    
    if (fread(counts, compressed_size, 1, images_file) != 1) {
        printf("Erro: Falha ao ler dados RLE da imagem\n");
        liberar_imagem(img);
        free(counts);
        fclose(images_file);
        return NULL;
    }
    
    fclose(images_file); 
    
    // 3. Descomprimir
    int num_counts = compressed_size / sizeof(int);
    img->pixels = decompress_rle(counts, num_counts, first_pixel, 
                                 img->header.tamanho_pixels, img->header.max_gray);
    
    free(counts);
    
    if (!img->pixels) {
        printf("Erro: Falha ao descomprimir pixels\n");
        free(img);
        return NULL;
    }
    
    // Define formato padrão P5 para imagens carregadas
    img->formato = 5;
    
    return img;
}

// Busca por nome e limiar
KeyRecord* find_key_by_name_and_limiar(const char *nome, int limiar) {
    FILE *keys_file = fopen(KEYS_FILE, "rb");
    if (!keys_file) {
        return NULL; // caso o arquivo não exista
    }
    
    KeyRecord *key = (KeyRecord*)malloc(sizeof(KeyRecord));
    if (!key) {
        fclose(keys_file);
        return NULL;
    }
    
    while (fread(key, sizeof(KeyRecord), 1, keys_file) == 1) {
        if (strcmp(key->nome, nome) == 0 && key->limiar == limiar && key->ativo) {
            fclose(keys_file);
            return key; // caso o arquivo seja encontrado
        }
    }
    
    fclose(keys_file);
    free(key);
    return NULL; // caso o arquivo não exista
}

// Encontra todas as chaves ativas por nome
KeyRecord** find_keys_by_name(const char *nome, int *num_keys) {
    *num_keys = 0;
    FILE *keys_file = fopen(KEYS_FILE, "rb");
    if (!keys_file) {
        return NULL;
    }
    
    KeyRecord** keys = NULL;
    KeyRecord temp_key;
    
    while (fread(&temp_key, sizeof(KeyRecord), 1, keys_file) == 1) {
        if (temp_key.ativo && strcmp(temp_key.nome, nome) == 0) {
            (*num_keys)++;
            KeyRecord** new_keys = (KeyRecord**)realloc(keys, (*num_keys) * sizeof(KeyRecord*));
            
            if (!new_keys) {
                printf("Erro: Falha ao alocar memória para lista de chaves\n");
                for (int i = 0; i < (*num_keys) - 1; i++) {
                    free(keys[i]);
                }
                free(keys);
                fclose(keys_file);
                *num_keys = 0;
                return NULL;
            }
            keys = new_keys;
            
            keys[(*num_keys) - 1] = (KeyRecord*)malloc(sizeof(KeyRecord));
            if (!keys[(*num_keys) - 1]) {
                 printf("Erro: Falha ao alocar memória para chave individual\n");
                 fclose(keys_file);
                 *num_keys = 0;
                 return NULL;
            }
            memcpy(keys[(*num_keys) - 1], &temp_key, sizeof(KeyRecord));
        }
    }
    
    fclose(keys_file);
    return keys;
}


//Inserção da imagem binarizada e comprimida
int insert_image(const char *pgm_filename, const char *nome_imagem, int limiar) {
    KeyRecord *existing = find_key_by_name_and_limiar(nome_imagem, limiar);
    if (existing) {
        printf("Erro: Já existe uma imagem ativa com o nome '%s' e limiar %d\n", nome_imagem, limiar);
        free(existing);
        return 0;
    }
    
    // 1. Ler a imagem PGM
    Image *img = ler_pgm(pgm_filename);
    if (!img) {
        return 0;
    }
    
    // 2. Aplicar Limiarização 
    aplicar_limiarizacao(img, limiar);
    
    #ifdef _WIN32
        _mkdir("output");
    #else 
        mkdir("output", 0777);
    #endif

    char debug_filename[1024];
    sprintf(debug_filename, "output/%s_%d.pgm", nome_imagem, limiar);
    
    if (escrever_pgm(debug_filename, img)) {
        printf("Debug: Imagem limiarizada salva em '%s'\n", debug_filename);
    } else {
        printf("Aviso: Falha ao salvar imagem limiarizada de debug em '%s'\n", debug_filename);
    }
    
    // 3. Comprimir 
    unsigned char first_pixel = 0;
    if (img->header.tamanho_pixels > 0) {
        first_pixel = img->pixels[0];
    }
    
    int num_counts = 0;
    int *counts = compress_rle(img, &num_counts);
    if (!counts) {
        printf("Erro: Falha ao comprimir a imagem\n");
        liberar_imagem(img);
        return 0;
    }
    size_t compressed_size = num_counts * sizeof(int);

    // 4. Salvar dados comprimidos em images.bin
    FILE *images_file = fopen(IMAGES_FILE, "ab");
    if (!images_file) {
        printf("Erro: Não foi possível abrir %s\n", IMAGES_FILE);
        liberar_imagem(img);
        free(counts);
        return 0;
    }
    
    fseek(images_file, 0, SEEK_END);
    long offset = ftell(images_file);
    

    if (fwrite(&img->header, sizeof(ImageHeader), 1, images_file) != 1) { /* Erro */ }
    if (fwrite(&first_pixel, sizeof(unsigned char), 1, images_file) != 1) { /* Erro */ }
    if (fwrite(&compressed_size, sizeof(size_t), 1, images_file) != 1) { /* Erro */ }
    if (fwrite(counts, compressed_size, 1, images_file) != 1) { /* Erro */ }
    
    fclose(images_file);
    
    // 5. Salvar o registro em keys.bin
    KeyRecord key;
    strncpy(key.nome, nome_imagem, MAX_FILENAME - 1);
    key.nome[MAX_FILENAME - 1] = '\0';
    key.offset = offset;
    key.tamanho_total = sizeof(ImageHeader) + sizeof(unsigned char) + sizeof(size_t) + compressed_size;
    key.linhas = img->header.linhas;
    key.colunas = img->header.colunas;
    key.max_gray = img->header.max_gray;
    key.limiar = limiar; 
    key.ativo = 1;
    
    FILE *keys_file = fopen(KEYS_FILE, "ab");
    if (!keys_file) { /* Erro */ }
    
    if (fwrite(&key, sizeof(KeyRecord), 1, keys_file) != 1) { /* Erro */ }
    
    fclose(keys_file);
    
    // 6. Limpar memória
    liberar_imagem(img);
    free(counts);

    return 1;
}

// Listar imagens
void list_images() {
    FILE *keys_file = fopen(KEYS_FILE, "rb");
    if (!keys_file) {
        printf("Nenhuma imagem encontrada. Arquivo de chaves não existe.\n");
        return;
    }
    
    KeyRecord key;
    int count = 0;
    
    printf("\n============================ LISTA DE IMAGENS ============================\n");
    printf("%-20s %-8s %-10s %-10s %-8s %-10s\n", "Nome", "Limiar", "Linhas", "Colunas", "Max Gray", "Tamanho (bytes)");
    printf("--------------------------------------------------------------------------\n");
    
    while (fread(&key, sizeof(KeyRecord), 1, keys_file) == 1) {
        if (key.ativo) {
            printf("%-20s %-8d %-10d %-10d %-8d %-10d\n", 
                   key.nome, key.limiar, key.linhas, key.colunas, key.max_gray, key.tamanho_total);
            count++;
        }
    }
    
    if (count == 0) {
        printf("Nenhuma imagem ativa encontrada.\n");
    } else {
        printf("--------------------------------------------------------------------------\n");
        printf("Total: %d imagens ativas\n", count);
    }
    
    fclose(keys_file);
}

// Exportar imagens
int export_image(const char *nome_imagem, int limiar, const char *output_filename) {
    KeyRecord *key = find_key_by_name_and_limiar(nome_imagem, limiar);
    if (!key) {
        printf("Erro: Imagem '%s' (Limiar %d) não encontrada ou está inativa\n", nome_imagem, limiar);
        return 0;
    }
    
    // read_image_from_offset lida tambem com descompressão
    Image *img = read_image_from_offset(key->offset);
    if (!img) {
        free(key);
        return 0;
    }
    
    // Escreve a imagem descomprimida em formato PGM
    int resultado = escrever_pgm(output_filename, img);
    
    liberar_imagem(img);
    free(key);
    return resultado;
}

int delete_image(const char *nome_imagem, int limiar) {
    FILE *keys_file = fopen(KEYS_FILE, "r+b"); 
    if (!keys_file) {
        printf("Erro: Não foi possível abrir %s\n", KEYS_FILE);
        return 0;
    }
    
    KeyRecord key;
    long pos = 0;
    int encontrado = 0;
    
    while (fread(&key, sizeof(KeyRecord), 1, keys_file) == 1) {
        if (strcmp(key.nome, nome_imagem) == 0 && key.limiar == limiar && key.ativo) {
            key.ativo = 0; 
            fseek(keys_file, pos, SEEK_SET); 
            fwrite(&key, sizeof(KeyRecord), 1, keys_file); 
            
            encontrado = 1;
            break;
        }
        pos = ftell(keys_file);
    }
    
    fclose(keys_file);
    return encontrado;
}


//Compactação 
void compact_images() {
    printf("Iniciando compactação do arquivo de imagens...\n");
    FILE *keys_file = fopen(KEYS_FILE, "rb");
    if (!keys_file) {
        printf("Erro: Arquivo de chaves não encontrado\n");
        return;
    }

    FILE *old_images = fopen(IMAGES_FILE, "rb");
    if (!old_images) {
        printf("Erro: Arquivo de imagens não encontrado\n");
        fclose(keys_file);
        return;
    }

    FILE *new_keys = fopen("keys_temp.bin", "wb");
    if (!new_keys) {
        printf("Erro: Não foi possível criar keys_temp.bin\n");
        fclose(keys_file);
        fclose(old_images);
        return;
    }

    FILE *new_images = fopen("images_temp.bin", "wb");
    if (!new_images) {
        printf("Erro: Não foi possível criar images_temp.bin\n");
        fclose(keys_file);
        fclose(old_images);
        fclose(new_keys);
        return;
    }

    KeyRecord key;
    int active_keys_count = 0;
    
    // Buffer fixo para cópia O(1)
    char buffer[4096]; 
    size_t bytes_to_copy;
    size_t bytes_read;
    long current_new_offset = 0;

    while (fread(&key, sizeof(KeyRecord), 1, keys_file) == 1) {
        if (key.ativo) {
            if (fseek(old_images, key.offset, SEEK_SET) != 0) {
                 printf("Erro: Falha ao ler bloco de dados (seek) da imagem %s\n", key.nome);
                 continue; 
            }
            
            // Marca o novo offset
            current_new_offset = ftell(new_images);
            bytes_to_copy = key.tamanho_total;

            // Copia o bloco de dados em chunks
            while (bytes_to_copy > 0) {
                size_t chunk_size = (bytes_to_copy > sizeof(buffer)) ? sizeof(buffer) : bytes_to_copy;
                bytes_read = fread(buffer, 1, chunk_size, old_images);
                
                if (bytes_read != chunk_size) {
                    printf("Erro: Falha ao ler bloco de dados (read) da imagem %s\n", key.nome);
                    current_new_offset = -1; // Flag pra erro
                    break; 
                }
                
                if (fwrite(buffer, 1, bytes_read, new_images) != bytes_read) {
                     printf("Erro: Falha ao escrever bloco de dados (write) da imagem %s\n", key.nome);
                     current_new_offset = -1; // Flag pra erro
                     break;
                }
                bytes_to_copy -= bytes_read;
            }

            if (current_new_offset == -1) {
                // Se deu erro, não salva esta chave
                printf("... Imagem %s não pôde ser copiada.\n", key.nome);
                fseek(new_images, current_new_offset, SEEK_SET);
            } else {
                // Atualiza o offset da chave
                key.offset = current_new_offset;
                
                // Escreve a chave atualizada no novo arquivo de chaves
                fwrite(&key, sizeof(KeyRecord), 1, new_keys);
                active_keys_count++;
            }
        }
    }
    
    fclose(keys_file);
    fclose(old_images);
    fclose(new_keys);
    fclose(new_images);
    
    // Substitui os arquivos antigos pelos novos
    remove(KEYS_FILE);
    rename("keys_temp.bin", KEYS_FILE);
    
    remove(IMAGES_FILE);
    rename("images_temp.bin", IMAGES_FILE);
    
    printf("Compactação concluída! %d imagens mantidas.\n", active_keys_count);
}