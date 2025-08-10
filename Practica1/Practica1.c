#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <dirent.h>
#include <stdlib.h>

// Prototipos de funciones
void ejecuta(const char *prog);
void *asigna(long memoria);
long tiempo(void (*funcion)());
char *leeDir(const char *dir);

// Ejecuta un programa externo
void ejecuta(const char *prog) {
    int pid = fork();
    if (pid == 0) {
        // Proceso hijo
        execl(prog, prog, NULL);
        perror("Error al ejecutar el programa");
        exit(1);
    } else if (pid > 0) {
        // Proceso padre
        int st;
        wait(&st);
    } else {
        perror("Error al hacer fork()");
    }
}

// Asigna memoria dinámica
void *asigna(long memoria) {
    void *asignar = malloc(memoria);
    if (asignar == NULL) {
        perror("Error al asignar memoria");
    }
    return asignar;
}

// Mide el tiempo de ejecución de una función sin parámetros
long tiempo(void (*funcion)()) {
    clock_t inicio = clock();
    funcion();
    clock_t final = clock();
    return (final - inicio) * 1000 / CLOCKS_PER_SEC;
}

// Lee e imprime el contenido de un directorio 
char *leeDir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) {
        perror("No se pudo abrir el directorio");
        return NULL;
    }

    static char buffer[4096];
    size_t pos = 0;
    struct dirent *entrada;

    while ((entrada = readdir(d)) != NULL) {
        if (entrada->d_name[0] == '.') continue;
        size_t len = strlen(entrada->d_name);
        if (pos + len + 2 >= sizeof(buffer)) break; 
        memcpy(buffer + pos, entrada->d_name, len);
        pos += len;
        buffer[pos++] = '\n';
    }
    buffer[pos] = '\0';
    closedir(d);
    return buffer;
}