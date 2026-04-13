#include <stdio.h>  // Para E/S de ficheros (fopen, fgetc, fputc, fclose, stderr, stdout)
#include <stdlib.h> // Para exit(), EXIT_SUCCESS, EXIT_FAILURE
#include <string.h> // Para strlen() (para validar el modo)
#include <ctype.h>  // Para islower(), isupper(), tolower(), toupper()

#define COLOR_RED   "\033[0;31m"
#define COLOR_GREEN "\033[0;32m"
#define COLOR_RESET "\033[0m"

// Mensajes de error y exito
#define ERROR_ARGS_NUM   COLOR_RED "Error: Número de parámetros incorrecto.\nUso: ./letras <modo> <arc_entrada> <arc_salida>\n" COLOR_RESET
#define ERROR_MODO       COLOR_RED "Error: el primer parámetro debe ser 'a' o 'A'.\n" COLOR_RESET
#define ERROR_OPEN_IN    COLOR_RED "Error: no existe el fichero %s. Compruebe la ruta y el nombre.\n" COLOR_RESET
#define ERROR_OPEN_OUT   COLOR_RED "Error: no se pudo abrir el fichero de salida %s. Verifique los permisos de escritura.\n" COLOR_RESET
#define ERROR_LECTURA    COLOR_RED "Error: Ocurrió un problema al leer el fichero de entrada.\n" COLOR_RESET
#define MSG_SUCCESS      COLOR_GREEN "letras: Procesado el fichero %s. Resultado escrito en %s.\n" COLOR_RESET


int main(int argc, char *argv[]) {
    // Comprobar argumentos
    if (argc != 4) {
        fprintf(stderr, ERROR_ARGS_NUM); 
        exit(EXIT_FAILURE);
    }

    // Comprobar modo
    char *modo_str = argv[1]; 
    if (strlen(modo_str) != 1 || (modo_str[0] != 'a' && modo_str[0] != 'A')) {  
        fprintf(stderr, ERROR_MODO);   
        exit(EXIT_FAILURE);
    }

    char modo = modo_str[0];
    char *fichero_entrada = argv[2]; 
    char *fichero_salida = argv[3];  

    FILE *fin = NULL;  // Puntero al fichero de entrada
    FILE *fout = NULL; // Puntero al fichero de salida

    fin = fopen(fichero_entrada, "r"); // Abrir en modo lectura
    if (fin == NULL) {  
        fprintf(stderr, ERROR_OPEN_IN, fichero_entrada);  
        exit(EXIT_FAILURE); 
    }

    fout = fopen(fichero_salida, "w");  // Abrir en modo escritura 
    if (fout == NULL) {
        fprintf(stderr, ERROR_OPEN_OUT, fichero_salida);
        fclose(fin);
        exit(EXIT_FAILURE);  
    }

    int c;
    
    while ((c = fgetc(fin)) != EOF) {
        char char_a_escribir = c; 
        if (modo == 'a' && islower(c)) { 
            char_a_escribir = toupper(c); 
        } else if (modo == 'A' && isupper(c)) {
            char_a_escribir = tolower(c);
        }

        fputc(char_a_escribir, fout); 
    }

 
    if (ferror(fin)) {  
        fprintf(stderr, ERROR_LECTURA);
        fclose(fin); 
        fclose(fout);
        exit(EXIT_FAILURE);
    }

    fclose(fin);  
    fclose(fout);
    printf(MSG_SUCCESS, fichero_entrada, fichero_salida); 
    exit(EXIT_SUCCESS);


}