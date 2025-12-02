#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
#endif

// Структура узла дерева Хаффмана
typedef struct Node {
    unsigned char symbol;
    unsigned int freq;
    struct Node *left, *right;
} Node;

// Структура минимальной кучи
typedef struct MinHeap {
    int size;
    int capacity;
    Node** array;
} MinHeap;

// Структура для хранения кодов Хаффмана
typedef struct HuffmanCode {
    unsigned char symbol;
    char code[256];
    int length;
} HuffmanCode;

// Глобальные переменные
unsigned int frequency_table[256] = {0};
HuffmanCode code_table[256];
int code_table_size = 0;

// Прототипы функций
Node* create_node(unsigned char symbol, unsigned int freq);
MinHeap* create_min_heap(int capacity);
void swap_nodes(Node** a, Node** b);
void heapify(MinHeap* heap, int idx);
Node* extract_min(MinHeap* heap);
void insert_min_heap(MinHeap* heap, Node* node);
void build_min_heap(MinHeap* heap);
MinHeap* build_min_heap_from_freq();
Node* build_huffman_tree();
void generate_codes(Node* root, char* code, int depth);
void build_frequency_table(const char* filename);
void write_bit(FILE* file, int bit, unsigned char* buffer, int* bit_count);
void flush_bits(FILE* file, unsigned char* buffer, int* bit_count);
int read_bit(FILE* file, unsigned char* current_byte, int* bit_pos, int* eof_flag);
void encode_file(const char* input_filename, const char* output_filename);
void decode_file(const char* input_filename, const char* output_filename);
void free_tree(Node* root);
int compare_files(const char* file1, const char* file2);

// Функции для работы с узлами
Node* create_node(unsigned char symbol, unsigned int freq) {
    Node* node = (Node*)malloc(sizeof(Node));
    node->symbol = symbol;
    node->freq = freq;
    node->left = node->right = NULL;
    return node;
}

// Функции для работы с минимальной кучей
MinHeap* create_min_heap(int capacity) {
    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    heap->size = 0;
    heap->capacity = capacity;
    heap->array = (Node**)malloc(capacity * sizeof(Node*));
    return heap;
}

void swap_nodes(Node** a, Node** b) {
    Node* temp = *a;
    *a = *b;
    *b = temp;
}

void heapify(MinHeap* heap, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;

    if (left < heap->size && heap->array[left]->freq < heap->array[smallest]->freq)
        smallest = left;

    if (right < heap->size && heap->array[right]->freq < heap->array[smallest]->freq)
        smallest = right;

    if (smallest != idx) {
        swap_nodes(&heap->array[smallest], &heap->array[idx]);
        heapify(heap, smallest);
    }
}

Node* extract_min(MinHeap* heap) {
    if (heap->size == 0)
        return NULL;

    Node* temp = heap->array[0];
    heap->array[0] = heap->array[heap->size - 1];
    heap->size--;
    heapify(heap, 0);
    return temp;
}

void insert_min_heap(MinHeap* heap, Node* node) {
    heap->size++;
    int i = heap->size - 1;

    while (i > 0 && node->freq < heap->array[(i - 1) / 2]->freq) {
        heap->array[i] = heap->array[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap->array[i] = node;
}

void build_min_heap(MinHeap* heap) {
    int n = heap->size - 1;
    for (int i = (n - 1) / 2; i >= 0; i--)
        heapify(heap, i);
}

// Функции для алгоритма Хаффмана
MinHeap* build_min_heap_from_freq() {
    MinHeap* heap = create_min_heap(256);
    
    for (int i = 0; i < 256; i++) {
        if (frequency_table[i] > 0) {
            heap->array[heap->size] = create_node((unsigned char)i, frequency_table[i]);
            heap->size++;
        }
    }
    
    build_min_heap(heap);
    return heap;
}

Node* build_huffman_tree() {
    MinHeap* heap = build_min_heap_from_freq();
    
    while (heap->size > 1) {
        Node* left = extract_min(heap);
        Node* right = extract_min(heap);
        
        Node* parent = create_node(0, left->freq + right->freq);
        parent->left = left;
        parent->right = right;
        
        insert_min_heap(heap, parent);
    }
    
    Node* root = extract_min(heap);
    free(heap->array);
    free(heap);
    return root;
}

void generate_codes(Node* root, char* code, int depth) {
    if (root == NULL) return;
    
    if (root->left == NULL && root->right == NULL) {
        code[depth] = '\0';
        code_table[code_table_size].symbol = root->symbol;
        strcpy(code_table[code_table_size].code, code);
        code_table[code_table_size].length = depth;
        code_table_size++;
        return;
    }
    
    if (root->left) {
        code[depth] = '0';
        generate_codes(root->left, code, depth + 1);
    }
    
    if (root->right) {
        code[depth] = '1';
        generate_codes(root->right, code, depth + 1);
    }
}

// Функции для работы с файлами
void build_frequency_table(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Error: cannot open file %s\n", filename);
        exit(1);
    }
    
    memset(frequency_table, 0, sizeof(frequency_table));
    
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        frequency_table[(unsigned char)ch]++;
    }
    
    fclose(file);
}

void write_bit(FILE* file, int bit, unsigned char* buffer, int* bit_count) {
    if (bit)
        *buffer |= (1 << (7 - *bit_count));
    
    (*bit_count)++;
    
    if (*bit_count == 8) {
        fwrite(buffer, 1, 1, file);
        *buffer = 0;
        *bit_count = 0;
    }
}

void flush_bits(FILE* file, unsigned char* buffer, int* bit_count) {
    if (*bit_count > 0) {
        // Дополняем оставшиеся биты нулями
        while (*bit_count < 8) {
            *buffer |= (0 << (7 - *bit_count));
            (*bit_count)++;
        }
        fwrite(buffer, 1, 1, file);
        *buffer = 0;
        *bit_count = 0;
    }
}

int read_bit(FILE* file, unsigned char* current_byte, int* bit_pos, int* eof_flag) {
    if (*bit_pos == 0) {
        if (fread(current_byte, 1, 1, file) != 1) {
            *eof_flag = 1;
            return -1;
        }
        *bit_pos = 8;
    }
    
    int bit = (*current_byte >> (*bit_pos - 1)) & 1;
    (*bit_pos)--;
    
    return bit;
}

// Функции кодирования
void encode_file(const char* input_filename, const char* output_filename) {
    printf("Encoding mode...\n");
    
    // Построение таблицы частот
    build_frequency_table(input_filename);
    
    // Вывод статистики
    printf("Symbol frequency statistics:\n");
    int total_chars = 0;
    int unique_chars = 0;
    for (int i = 0; i < 256; i++) {
        if (frequency_table[i] > 0) {
            printf("Symbol '%c' (code %d): %d times\n", 
                   i >= 32 && i <= 126 ? i : '.', i, frequency_table[i]);
            total_chars += frequency_table[i];
            unique_chars++;
        }
    }
    printf("Total characters: %d, Unique characters: %d\n", total_chars, unique_chars);
    
    // Построение дерева Хаффмана
    Node* root = build_huffman_tree();
    
    // Генерация кодов
    char code[256] = {0};
    code_table_size = 0;
    generate_codes(root, code, 0);
    
    // Вывод таблицы кодов
    printf("Huffman code table:\n");
    for (int i = 0; i < code_table_size; i++) {
        printf("Symbol '%c' (code %d): %s (length: %d)\n",
               code_table[i].symbol >= 32 && code_table[i].symbol <= 126 ? 
               code_table[i].symbol : '.', code_table[i].symbol, 
               code_table[i].code, code_table[i].length);
    }
    
    // Запись сжатого файла
    FILE* input_file = fopen(input_filename, "rb");
    FILE* output_file = fopen(output_filename, "wb");
    
    if (!input_file || !output_file) {
        printf("Error opening files\n");
        exit(1);
    }
    
    // Запись заголовка: количество уникальных символов и общее количество символов
    fwrite(&unique_chars, sizeof(unsigned short), 1, output_file);
    fwrite(&total_chars, sizeof(int), 1, output_file);
    
    // Запись таблицы частот (только ненулевые)
    for (int i = 0; i < 256; i++) {
        if (frequency_table[i] > 0) {
            unsigned char symbol = (unsigned char)i;
            unsigned short freq = frequency_table[i];
            fwrite(&symbol, 1, 1, output_file);
            fwrite(&freq, sizeof(unsigned short), 1, output_file);
        }
    }
    
    // Кодирование данных
    unsigned char buffer = 0;
    int bit_count = 0;
    int encoded_bits = 0;
    
    int ch;
    rewind(input_file);
    while ((ch = fgetc(input_file)) != EOF) {
        // Поиск кода для символа
        for (int i = 0; i < code_table_size; i++) {
            if (code_table[i].symbol == (unsigned char)ch) {
                // Запись битов кода
                for (int j = 0; j < code_table[i].length; j++) {
                    write_bit(output_file, code_table[i].code[j] == '1', 
                             &buffer, &bit_count);
                    encoded_bits++;
                }
                break;
            }
        }
    }
    
    flush_bits(output_file, &buffer, &bit_count);
    
    fclose(input_file);
    fclose(output_file);
    
    // Вычисление коэффициента сжатия
    FILE* original = fopen(input_filename, "rb");
    fseek(original, 0, SEEK_END);
    long original_size = ftell(original);
    fclose(original);
    
    FILE* compressed = fopen(output_filename, "rb");
    fseek(compressed, 0, SEEK_END);
    long compressed_size = ftell(compressed);
    fclose(compressed);
    
    double compression_ratio = (double)compressed_size / original_size;
    
    printf("\nEncoding results:\n");
    printf("Original size: %ld bytes\n", original_size);
    printf("Compressed size: %ld bytes\n", compressed_size);
    printf("Compression ratio: %.2f\n", compression_ratio);
    if (original_size > 0) {
        double efficiency = (1 - compression_ratio) * 100;
        printf("Compression efficiency: %.1f%%\n", efficiency);
        if (efficiency > 0) {
            printf("NOTE: Positive compression achieved!\n");
        } else {
            printf("NOTE: For small files, overhead may exceed compression benefits.\n");
            printf("      Try with larger files (1KB+) for better results.\n");
        }
    }
    
    // Освобождение памяти
    free_tree(root);
}

// Функции декодирования
void decode_file(const char* input_filename, const char* output_filename) {
    printf("Decoding mode...\n");
    
    FILE* input_file = fopen(input_filename, "rb");
    FILE* output_file = fopen(output_filename, "wb");
    
    if (!input_file || !output_file) {
        printf("Error opening files\n");
        exit(1);
    }
    
    // Чтение заголовка
    unsigned short unique_chars;
    int total_chars;
    if (fread(&unique_chars, sizeof(unsigned short), 1, input_file) != 1 ||
        fread(&total_chars, sizeof(int), 1, input_file) != 1) {
        printf("Error reading header\n");
        fclose(input_file);
        fclose(output_file);
        return;
    }
    
    // Восстановление таблицы частот
    memset(frequency_table, 0, sizeof(frequency_table));
    for (int i = 0; i < unique_chars; i++) {
        unsigned char symbol;
        unsigned short freq;
        if (fread(&symbol, 1, 1, input_file) != 1 ||
            fread(&freq, sizeof(unsigned short), 1, input_file) != 1) {
            printf("Error reading frequency table\n");
            fclose(input_file);
            fclose(output_file);
            return;
        }
        frequency_table[symbol] = freq;
    }
    
    // Построение дерева Хаффмана
    Node* root = build_huffman_tree();
    
    // Декодирование данных
    Node* current = root;
    unsigned char current_byte = 0;
    int bit_pos = 0;
    int eof_flag = 0;
    int decoded_chars = 0;
    int bit;
    
    while (decoded_chars < total_chars && !eof_flag) {
        bit = read_bit(input_file, &current_byte, &bit_pos, &eof_flag);
        if (bit == -1) break;
        
        if (bit == 0) {
            current = current->left;
        } else {
            current = current->right;
        }
        
        if (current->left == NULL && current->right == NULL) {
            fputc(current->symbol, output_file);
            decoded_chars++;
            current = root;
        }
    }
    
    fclose(input_file);
    fclose(output_file);
    
    if (decoded_chars == total_chars) {
        printf("Decoding completed successfully. Decoded %d characters.\n", decoded_chars);
    } else {
        printf("Error: decoded %d characters, expected %d\n", decoded_chars, total_chars);
    }
    
    // Освобождение памяти
    free_tree(root);
}

// Вспомогательные функции
void free_tree(Node* root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

int compare_files(const char* file1, const char* file2) {
    FILE* f1 = fopen(file1, "rb");
    FILE* f2 = fopen(file2, "rb");
    
    if (!f1 || !f2) {
        printf("Error opening files for comparison\n");
        return 0;
    }
    
    int ch1, ch2;
    int equal = 1;
    long pos = 0;
    
    while (1) {
        ch1 = fgetc(f1);
        ch2 = fgetc(f2);
        pos++;
        
        if (ch1 != ch2) {
            equal = 0;
            printf("Files differ at position %ld: ", pos);
            if (ch1 == EOF) printf("EOF vs ");
            else printf("'%c'(%d) vs ", ch1 >= 32 && ch1 <= 126 ? ch1 : '.', ch1);
            if (ch2 == EOF) printf("EOF\n");
            else printf("'%c'(%d)\n", ch2 >= 32 && ch2 <= 126 ? ch2 : '.', ch2);
            break;
        }
        
        if (ch1 == EOF) break;
    }
    
    fclose(f1);
    fclose(f2);
    
    return equal;
}

void print_menu() {
    printf("\n=== Huffman Algorithm ===\n");
    printf("1. Encode file\n");
    printf("2. Decode file\n");
    printf("3. Check correctness (encode + decode)\n");
    printf("4. Exit\n");
    printf("Choose mode: ");
}

int main() {
    // Для Windows устанавливаем кодировку консоли
    #ifdef _WIN32
    SetConsoleOutputCP(65001);  // UTF-8
    #endif
    
    int choice;
    char input_file[256], output_file[256], decoded_file[256];
    
    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            printf("Input error\n");
            while (getchar() != '\n');
            continue;
        }
        getchar(); // consume newline
        
        switch (choice) {
            case 1:
                printf("Enter input file name: ");
                fgets(input_file, sizeof(input_file), stdin);
                input_file[strcspn(input_file, "\n")] = 0;
                
                printf("Enter output compressed file name: ");
                fgets(output_file, sizeof(output_file), stdin);
                output_file[strcspn(output_file, "\n")] = 0;
                
                encode_file(input_file, output_file);
                break;
                
            case 2:
                printf("Enter compressed file name: ");
                fgets(input_file, sizeof(input_file), stdin);
                input_file[strcspn(input_file, "\n")] = 0;
                
                printf("Enter output decoded file name: ");
                fgets(output_file, sizeof(output_file), stdin);
                output_file[strcspn(output_file, "\n")] = 0;
                
                decode_file(input_file, output_file);
                break;
                
            case 3:
                printf("Enter input file name: ");
                fgets(input_file, sizeof(input_file), stdin);
                input_file[strcspn(input_file, "\n")] = 0;
                
                printf("Enter compressed file name: ");
                fgets(output_file, sizeof(output_file), stdin);
                output_file[strcspn(output_file, "\n")] = 0;
                
                printf("Enter decoded file name: ");
                fgets(decoded_file, sizeof(decoded_file), stdin);
                decoded_file[strcspn(decoded_file, "\n")] = 0;
                
                // Кодирование
                encode_file(input_file, output_file);
                
                // Декодирование
                decode_file(output_file, decoded_file);
                
                // Проверка корректности
                if (compare_files(input_file, decoded_file)) {
                    printf("\n✓ Check passed: original and decoded files are identical!\n");
                } else {
                    printf("\n✗ Error: original and decoded files are different!\n");
                }
                break;
                
            case 4:
                printf("Exiting program.\n");
                return 0;
                
            default:
                printf("Invalid choice. Try again.\n");
        }
        
        printf("\nPress Enter to continue...");
        getchar();
    }
    
    return 0;
}