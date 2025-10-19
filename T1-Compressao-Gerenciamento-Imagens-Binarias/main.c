#include <stdio.h>
#include <stdlib.h>
#include "gerenciador.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h> 
#include <ctype.h>  

/*
 * ==========================================================================
 * DISCIPLINA: Estruturas de Dados II
 * PROFESSOR: Emílio Bergamim Junior
 * ALUNO: JOÃO VITOR BELIZIARIO
 * 
 * ARQUIVO: main.c
 * VISÃO GERAL:
 * Este é o arquivo principal (driver) do Gerenciador de Imagens PGM.
 * Ele é responsável por fornecer a interface de usuário (menu) e
 * invocar as funções de gerenciamento (definidas em gerenciador.c).
 *
 * O programa permite inserir imagens PGM (P2 ou P5), que são
 * binarizadas (limiarização), comprimidas (RLE) e armazenadas em um
 * arquivo de dados binário (images.bin). Um arquivo de índice (keys.bin)
 * rastreia a localização e os metadados de cada imagem.
 *
 * FUNCIONALIDADES IMPLEMENTADAS:
 * 1. Inserir: Comprime e armazena uma nova imagem.
 * 2. Listar: Exibe todas as imagens ativas no banco.
 * 3. Buscar: Procura uma imagem específica por nome e limiar.
 * 4. Exportar: Descomprime uma imagem e salva como um arquivo .pgm.
 * 5. Remover: Marca uma imagem como inativa (remoção lógica).
 * 6. Compactar: Remove fisicamente as imagens inativas do arquivo (O(1) espaço).
 * 7. Reconstruir: Calcula a média de todas as versões (diferentes limiares)
 * de uma imagem armazenada no banco.
 *
 * INSTRUÇÕES DE COMPILAÇÃO:
 * gcc -g main.c gerenciador.c utilitarios_pgm.c -o gerenciador_de_imagens -lm
 * ==========================================================================
 */



// Limpa o buffer de entrada
void limpar_buffer_entrada() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Pede confirmação 
int pedir_confirmacao(const char *mensagem) {
    printf("%s (1=Sim, 0=Não): ", mensagem);
    int confirma = 0;
    if (scanf("%d", &confirma) != 1) {
        confirma = 0; 
    }
    limpar_buffer_entrada();
    return confirma == 1;
}

void handle_inserir_imagem() {
    char pgm_filename[256];
    char nome_imagem[MAX_FILENAME];
    int limiar;

    printf("\nDigite o caminho do arquivo PGM de entrada: ");
    if (scanf("%255s", pgm_filename) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    printf("Digite um nome para armazenar a imagem: ");
    if (scanf("%99s", nome_imagem) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();
    
    printf("Digite o valor do limiar (0-255) para binarização: ");
    if (scanf("%d", &limiar) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    if (insert_image(pgm_filename, nome_imagem, limiar)) {
        printf("Imagem '%s' (Limiar %d) inserida com sucesso!\n", nome_imagem, limiar);
    }
}


void handle_buscar_imagem() {
    char nome_imagem[MAX_FILENAME];
    int limiar;

    printf("\nDigite o nome da imagem a buscar: ");
    if (scanf("%99s", nome_imagem) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();
    
    printf("Digite o limiar da imagem: ");
    if (scanf("%d", &limiar) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    KeyRecord *key = find_key_by_name_and_limiar(nome_imagem, limiar);
    if (key) { 
        printf("\n=== INFORMAÇÕES DA IMAGEM ===\n");
        printf("Nome: %s\n", key->nome);
        printf("Limiar: %d\n", key->limiar);
        printf("Dimensões: %d x %d pixels\n", key->colunas, key->linhas);
        printf("Max Gray: %d\n", key->max_gray);
        printf("Tamanho Comprimido: %d bytes\n", key->tamanho_total);
        printf("Offset no arquivo: %ld\n", key->offset);
        printf("Status: Ativo\n");
    } else {
        printf("Imagem '%s' (Limiar %d) não encontrada ou está inativa.\n", nome_imagem, limiar);
    }
    
    if (key) free(key);
}

void handle_exportar_imagem() {
    char nome_imagem[MAX_FILENAME];
    char output_filename[256];
    int limiar;

    printf("\nDigite o nome da imagem a exportar: ");
    if (scanf("%99s", nome_imagem) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    printf("Digite o limiar da imagem (para encontrá-la): ");
    if (scanf("%d", &limiar) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    printf("Digite o nome do arquivo PGM de saída: ");
    if (scanf("%255s", output_filename) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();
    
    if (export_image(nome_imagem, limiar, output_filename)) {
        printf("Imagem '%s' (Limiar %d) exportada para '%s' com sucesso!\n", nome_imagem, limiar, output_filename);
    }
}

void handle_remover_imagem() {
    char nome_imagem[MAX_FILENAME];
    int limiar;
    
    printf("\nDigite o nome da imagem a remover: ");
    if (scanf("%99s", nome_imagem) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();
    
    printf("Digite o limiar da imagem: ");
    if (scanf("%d", &limiar) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    char msg[300];
    sprintf(msg, "Tem certeza que deseja remover '%s' (Limiar %d)?", nome_imagem, limiar);

    if (pedir_confirmacao(msg)) {
        if (delete_image(nome_imagem, limiar)) {
            printf("Imagem removida (logicamente) com sucesso.\n");
            printf("Use a opção de compactação para liberar o espaço em disco.\n");
        } else {
            printf("Erro: Imagem não foi encontrada ou já está inativa.\n");
        }
    } else {
        printf("Operação cancelada.\n");
    }
}

// Compactar imagens
void handle_compactar() {
    printf("\nA compactação reorganiza o arquivo de imagens para remover espaços vazios.\n");
    if (pedir_confirmacao("Deseja continuar?")) {
        compact_images();
    } else {
        printf("Operação cancelada.\n");
    }
}

// Reconstruir imagem (média de cada arquivo no banco de dados)
void handle_reconstruir() {
    char nome_imagem[MAX_FILENAME];
    char output_filename[256];
    char output_path[1024];

    long *sum_pixels = NULL; 
    size_t total_pixels = 0;
    ImageHeader header; 
    int num_versions = 0;
    KeyRecord** keys = NULL;
    Image** images = NULL;

    printf("\n--- Reconstrução de Imagem (Média do Banco de Dados) ---\n");
    printf("Digite o nome base da imagem a reconstruir (ex: 'lena'): ");
    if (scanf("%99s", nome_imagem) != 1) { limpar_buffer_entrada(); return; }
    limpar_buffer_entrada();

    keys = find_keys_by_name(nome_imagem, &num_versions);

    if (num_versions == 0 || !keys) {
        printf("Erro: Nenhuma imagem encontrada no banco com o nome '%s'.\n", nome_imagem);
        if (keys) free(keys);
        return;
    }

    printf("Encontradas %d versões da imagem '%s'. Processando:\n", num_versions, nome_imagem);

    images = (Image**)malloc(num_versions * sizeof(Image*));
    if (!images) {
        printf("Erro: Falha ao alocar memória para lista de imagens\n");
        for (int i = 0; i < num_versions; i++) free(keys[i]);
        free(keys);
        return;
    }

    int loaded_count = 0;

    // Carrega todas as imagens
    for (int i = 0; i < num_versions; i++) {
        printf("... Carregando versão (Limiar %d)...", keys[i]->limiar);
        images[i] = read_image_from_offset(keys[i]->offset);
        
        if (images[i]) {
            if (loaded_count == 0) {
                // Define o padrão pela primeira imagem
                header = images[i]->header;
                total_pixels = header.tamanho_pixels;
                printf(" (Dim: %dx%d)\n", header.colunas, header.linhas);
                
                sum_pixels = (long*)calloc(total_pixels, sizeof(long));
                if (!sum_pixels) {
                    printf("Erro: Falha ao alocar memória para soma de pixels\n");
                    liberar_imagem(images[i]);
                    images[i] = NULL;
                    break; 
                }
            } else {
                // Verifica se as outras batem
                if (images[i]->header.tamanho_pixels != total_pixels) {
                    printf("Aviso: Dimensões diferentes (%dx%d). Ignorando.\n", 
                           images[i]->header.colunas, images[i]->header.linhas);
                    liberar_imagem(images[i]);
                    images[i] = NULL; 
                    continue;
                }
                 printf(" (OK)\n");
            }
            loaded_count++;
        } else {
             printf("Aviso: Falha ao carregar. Ignorando.\n");
             images[i] = NULL;
        }
    }

    if (loaded_count == 0) {
        printf("Erro: Nenhuma versão pôde ser carregada ou processada.\n");
    } else {
        for (int i = 0; i < num_versions; i++) {
            if (images[i]) { 
                for (size_t j = 0; j < total_pixels; j++) {
                    sum_pixels[j] += images[i]->pixels[j];
                }
            }
        }

        // Prepara a imagem média
        Image *avg_img = (Image*)malloc(sizeof(Image));
        avg_img->header = header;
        avg_img->pixels = (unsigned char*)malloc(total_pixels);
        avg_img->formato = 5; 

        for (size_t i = 0; i < total_pixels; i++) {
            avg_img->pixels[i] = (unsigned char)(sum_pixels[i] / loaded_count);
        }

        // Salva
        printf("Qual o nome do arquivo de saída? (ex: 'reconstruido.pgm'): ");
        if (scanf("%255s", output_filename) != 1) { 
            limpar_buffer_entrada();
            printf("Nome de saída inválido.\n");
        } else {
            limpar_buffer_entrada();
            
            #ifdef _WIN32
                _mkdir("output");
            #else 
                mkdir("output", 0777); 
            #endif
            sprintf(output_path, "output/%s", output_filename);

            if (escrever_pgm(output_path, avg_img)) {
                printf("Reconstrução concluída! Imagem média salva em '%s' (baseada em %d imagens).\n", output_path, loaded_count);
            } else {
                printf("Erro: Falha ao salvar a imagem média.\n");
            }
        }
        liberar_imagem(avg_img);
    }


    // Limpeza final
    if (sum_pixels) free(sum_pixels);
    if (images) {
        for (int i = 0; i < num_versions; i++) {
            if (images[i]) liberar_imagem(images[i]);
        }
        free(images);
    }
    if (keys) {
        for (int i = 0; i < num_versions; i++) {
            free(keys[i]);
        }
        free(keys);
    }
}


// Menu
void mostrar_menu() {
    printf("\n==================== GERENCIADOR DE IMAGENS PGM (COMPRIMIDO) ====================\n");
    printf("1. Inserir nova imagem (binarizada e comprimida)\n");
    printf("2. Listar todas as imagens\n");
    printf("3. Buscar imagem por nome e limiar\n");
    printf("4. Exportar imagem (descomprimida)\n");
    printf("5. Remover imagem (remoção lógica)\n");
    printf("6. Compactar arquivo de imagens (remoção física)\n");
    printf("7. Reconstruir imagem (Média do Banco de Dados)\n");
    printf("0. Sair\n");
    printf("===================================================================================\n");
    printf("Escolha uma opção: ");
}

int main() {
    int opcao = -1;
    
    do {
        mostrar_menu();
        if (scanf("%d", &opcao) != 1) {
            opcao = -1; // Pra tratar entrada inválida
        }
        limpar_buffer_entrada(); // Limpa o \n ou caracteres inválidos

        switch (opcao) {
            case 1:
                handle_inserir_imagem();
                break;
            case 2:
                list_images();
                break;
            case 3:
                handle_buscar_imagem();
                break;
            case 4:
                handle_exportar_imagem();
                break;
            case 5:
                handle_remover_imagem();
                break;
            case 6: 
                handle_compactar();
                break;
            case 7: 
                handle_reconstruir();
                break;
            case 0:
                printf("\nSaindo do programa...\n");
                break;
            default:
                printf("\nOpção inválida! Tente novamente.\n");
                break;
        }
        
        if (opcao != 0) {
            printf("\nPressione Enter para continuar...");
            getchar(); 
        }
        
    } while (opcao != 0);
    
    return 0;
}

// Compile com: gcc -g main.c gerenciador.c utilitarios_pgm.c -o gerenciador_de_imagens -lm
