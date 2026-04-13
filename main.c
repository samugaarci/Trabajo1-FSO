#include <stdio.h>      // Para printf, fprintf, fopen, freopen, etc.
#include <stdlib.h>     // Para exit, malloc, free, atoi
#include <string.h>     // Para strtok, strlen, strcpy, strncpy
#include <unistd.h>     // Para fork, execvp
#include <sys/wait.h>   // Para waitpid
#include <pthread.h>    // Para hilos
#include <semaphore.h>  // Para semáforos
#include <ctype.h>      

#define COLOR_RED     "\x1b[31m"
#define COLOR_GREEN   "\x1b[32m"
#define COLOR_RESET   "\x1b[0m"

typedef struct {
    int a; 
    int b; 
    int c; 
    int d; 
} celda_buffer;

int tbuffer; 
celda_buffer *buffer_circular; 

sem_t hay_espacio; 
sem_t hay_datos;  
sem_t mutex;  

typedef struct {
    FILE *fichero;
} args_productor_t;

typedef struct {
    int id_hilo;
    int filas;      
    int columnas;   
    char **matriz;  
} args_consumidor_t;

int pos_consumidor = 0; 
int pos_productor = 0; 
int fin_produccion = 0; 

char mi_toupper(char c) {
    if (c >= 'a' && c <= 'z') return c - 32; 
    return c;
}

char mi_tolower(char c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c;
}

void ejecutar_letras(const char* arc_entrada, const char* arc_salida);  
void ejecutar_tr(const char* arc_entrada, const char* arc_salida);  
void *productor(void *arg);
void *consumidor(void *arg);

int main(int argc, char *argv[]) {

    // Validaciones
    if (argc != 5) {   
        fprintf(stderr, COLOR_RED "Error: Parametros incorrectos.\n" COLOR_RESET);
        exit(EXIT_FAILURE);
    }

    char* modo = argv[1];  
    char* arc_entrada = argv[2];  
    int nhilos = atoi(argv[3]); 
    tbuffer = atoi(argv[4]); 

    if (strlen(modo) != 1 || (modo[0] != 'l' && modo[0] != 't' && modo[0] != 'c')) {  
        fprintf(stderr, COLOR_RED "Error: Modo incorrecto.\n" COLOR_RESET);
        exit(EXIT_FAILURE);
    }

    if (nhilos < 10 || nhilos > 1000 || tbuffer < 10 || tbuffer > 1000) { 
        fprintf(stderr, COLOR_RED "Error: Rangos incorrectos.\n" COLOR_RESET);
        exit(EXIT_FAILURE);
    }

    // Preparar ficheros salida
    char out_letras[512];  
    char out_tr[512];  
    sprintf(out_letras, "letras_%s", arc_entrada);  
    sprintf(out_tr, "tr_%s", arc_entrada);  

    pid_t pid_letras = -1;  
    pid_t pid_tr = -1;  

    // Procesos
    if (modo[0] == 'l' || modo[0] == 'c') {  
        pid_letras = fork(); 
        if (pid_letras == 0) {  
            ejecutar_letras(arc_entrada, out_letras); 
            perror("Error execvp letras");
            exit(EXIT_FAILURE); 
        }
    }

    if (modo[0] == 't' || modo[0] == 'c') {  
        pid_tr = fork(); 
        if (pid_tr == 0) {  
            ejecutar_tr(arc_entrada, out_tr); 
            perror("Error execvp tr");
            exit(EXIT_FAILURE); 
        }
    }

    if (pid_letras > 0) waitpid(pid_letras, NULL, 0);
    if (pid_tr > 0) waitpid(pid_tr, NULL, 0);

    // Hilos
    printf(COLOR_GREEN "main: Iniciando Hito 2...\n" COLOR_RESET);

    char nombre_fichero[256];
    char *prefijo = (argv[1][0] == 't') ? "tr_" : "letras_";
    sprintf(nombre_fichero, "%s%s", prefijo, argv[2]);

    FILE *f_lectura = fopen(nombre_fichero, "r"); 
    if (f_lectura == NULL) {  
        perror("Error abrir fichero salida");
        return EXIT_FAILURE; 
    }

    int filas_img, cols_img; 
    if (fscanf(f_lectura, "%d:%d\n", &filas_img, &cols_img) != 2) {  
        fprintf(stderr, "Error dimensiones\n");
        fclose(f_lectura);
        return EXIT_FAILURE; 
    }

    // Reservar memoria
    char **matriz = (char **)malloc(filas_img * sizeof(char *));
    for (int i = 0; i < filas_img; i++) {  
        matriz[i] = (char *)malloc(cols_img * sizeof(char)); 
    }

    buffer_circular = (celda_buffer *)malloc(tbuffer * sizeof(celda_buffer));
    
    sem_init(&hay_espacio, 0, tbuffer); 
    sem_init(&hay_datos, 0, 0); 
    sem_init(&mutex, 0, 1); 

    pthread_t hilo_productor; 
    args_productor_t args_prod; 
    args_prod.fichero = f_lectura; 

    pthread_t *hilos_consumidores = malloc(nhilos * sizeof(pthread_t));
    args_consumidor_t *args_cons = malloc(nhilos * sizeof(args_consumidor_t));

    // Lanzar hilos
    if (pthread_create(&hilo_productor, NULL, productor, (void *)&args_prod) != 0) {
        perror("Error crear productor");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < nhilos; i++) {
        args_cons[i].id_hilo = i;
        args_cons[i].matriz = matriz;
        args_cons[i].filas = filas_img;
        args_cons[i].columnas = cols_img;
        pthread_create(&hilos_consumidores[i], NULL, consumidor, &args_cons[i]);
    }

    // Esperar hilos
    pthread_join(hilo_productor, NULL); 
    printf("main: Productor ha terminado.\n");

    for (int i = 0; i < nhilos; i++) {
        pthread_join(hilos_consumidores[i], NULL); 
    }

    printf("Guardando resultado en img_resultado.txt...\n");
    FILE *f_salida = fopen("img_resultado.txt", "w");
    if (f_salida) {
        for (int i = 0; i < filas_img; i++) {
            for (int j = 0; j < cols_img; j++) {
                fprintf(f_salida, "%c", matriz[i][j]); 
            }
            fprintf(f_salida, "\n"); 
        }
        fclose(f_salida);
    }

    fclose(f_lectura);
    for (int i = 0; i < filas_img; i++) free(matriz[i]);
    free(matriz);
    free(buffer_circular);
    free(hilos_consumidores); 
    free(args_cons);          
    sem_destroy(&hay_espacio);
    sem_destroy(&hay_datos);
    sem_destroy(&mutex);

    printf("main: Fin del programa.\n");
    return EXIT_SUCCESS;
}


// Productor
void *productor(void *arg) {
    args_productor_t *mis_argumentos = (args_productor_t *)arg;
    FILE *f = mis_argumentos->fichero; 
    
    int a, b, d;
    char c[20];
    char linea[256];
    char *token;
    const char delimitador[2] = ":";
    
    while (fgets(linea, sizeof(linea), f)) {
        a = 0; b = 0; d = 0; 
        
        for(int k=0; k<20; k++) c[k] = '\0'; 
        
        int contador_campos = 1;
        token = strtok(linea, delimitador); 

        while (token != NULL) {
            switch (contador_campos){
            case 1: a = atoi(token); break;
            case 2: b = atoi(token); break;
            case 3: 
                strncpy(c, token, 19); 
                c[19] = '\0'; // Aseguramos el nulo
                break;
            case 4: d = atoi(token); break;
            }
            token = strtok(NULL, delimitador); 
            contador_campos++;
        }

        if (contador_campos < 5) continue; 

        sem_wait(&hay_espacio); 
        sem_wait(&mutex); 

        buffer_circular[pos_productor].a = a;
        buffer_circular[pos_productor].b = b; 
        
        if (strlen(c) > 0) { 
             if (isdigit(c[0]) && strlen(c) > 1) 
                 buffer_circular[pos_productor].c = atoi(c);
             else 
                 buffer_circular[pos_productor].c = c[0];
        } else {
             buffer_circular[pos_productor].c = ' '; 
        }

        buffer_circular[pos_productor].d = d;
        pos_productor = (pos_productor + 1) % tbuffer; 

        sem_post(&mutex);       
        sem_post(&hay_datos);   
    }

    sem_wait(&mutex);
    fin_produccion = 1;
    sem_post(&mutex);
    
    sem_post(&hay_datos); 

    return NULL;
}


// Consumidor
void *consumidor(void *arg) {
    args_consumidor_t *datos = (args_consumidor_t *)arg;
    int id = datos->id_hilo;
    
    while (1) {
        sem_wait(&hay_datos);
        sem_wait(&mutex); 

        if (fin_produccion && pos_consumidor == pos_productor) {
            sem_post(&mutex);
            sem_post(&hay_datos); 
            break; 
        }

        celda_buffer item = buffer_circular[pos_consumidor];

        long a_temp = (item.a - 13) * 28087; 
        int fila_real = a_temp % 65536;
        if (fila_real < 0) fila_real += 65536;

        if ((fila_real % 10) == (id % 10)) {
            
            pos_consumidor = (pos_consumidor + 1) % tbuffer;
            sem_post(&mutex);
            sem_post(&hay_espacio); 

            long b_temp = (item.b - 5) * 35747;
            int col_real = b_temp % 65536;
            if (col_real < 0) col_real += 65536;

            if (fila_real >= 0 && fila_real < datos->filas && 
                col_real >= 0 && col_real < datos->columnas &&
                (item.d >= 0 && item.d <= 2)) {
                
                char c_final = (char)item.c;

                if (item.d == 0) c_final = mi_tolower(c_final);      
                else if (item.d == 1) c_final = mi_toupper(c_final); 

                datos->matriz[fila_real][col_real] = c_final;
            }

        } else {
            sem_post(&mutex); 
            sem_post(&hay_datos); 
        }
    }
    return NULL;
}

// Ejecutar letras

void ejecutar_letras(const char* arc_entrada, const char* arc_salida) {
    char* args[] = { "./letras", "a", (char*)arc_entrada, (char*)arc_salida, NULL };
    execvp(args[0], args);
}

// Ejecutar tr
void ejecutar_tr(const char* arc_entrada, const char* arc_salida) {
    if (freopen(arc_entrada, "r", stdin) == NULL) {
        perror("Error freopen entrada");
        exit(EXIT_FAILURE);
    }
    if (freopen(arc_salida, "w", stdout) == NULL) {
        perror("Error freopen salida");
        exit(EXIT_FAILURE);
    }

    char* args[] = { "tr", "a-z", "A-Z", NULL };
    execvp(args[0], args);
}