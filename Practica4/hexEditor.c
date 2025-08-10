#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <string.h>
#include <curses.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <signal.h>

/* Globales */
int fd;
long filesize;
char *map;
int offsetLinea = 0;

// Cierra el visor al poner Ctrl+C
void cierre(int sig) {
    endwin();
    if (map && map != MAP_FAILED) munmap(map, filesize);
    if (fd > 0) close(fd);
    exit(0);
}

char *hazLinea(char *base, int dir) {
    char linea[200];
    int o = 0;
    o += sprintf(linea, "%08x ", dir);

    // Muestra 16 bytes en grupos de 4
    for (int i = 0; i < 4; i++) {
        unsigned char a = base[dir + 4*i + 0];
        unsigned char b = base[dir + 4*i + 1];
        unsigned char c = base[dir + 4*i + 2];
        unsigned char d = base[dir + 4*i + 3];
        o += sprintf(&linea[o], "%02x %02x %02x %02x ", a, b, c, d);
    }
    for (int i = 0; i < 16; i++) {
        unsigned char ch = base[dir + i];
        o += sprintf(&linea[o], "%c", isprint(ch) ? ch : '.');
    }
    return strdup(linea);
}

// Abre y mapea un archivo para lectura
char *mapFile(char *filePath) {
    fd = open(filePath, O_RDONLY);
    if (fd == -1) {
        perror("Error abriendo el archivo");
        return NULL;
    }

    struct stat st;
    fstat(fd, &st);
    filesize = st.st_size;

    map = mmap(0, filesize, PROT_READ, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        close(fd);
        perror("Error mapeando archivo");
        return NULL;
    }

    return map;
}

// Imprime el bloque visible actual del archivo
void mostrarPantalla() {
    clear();
    for (int i = 0; i < LINES - 1; i++) {
        int pos = (offsetLinea + i) * 16;
        if (pos >= filesize) break;
        char *linea = hazLinea(map, pos);
        mvaddstr(i, 0, linea);
        free(linea);
    }
    mvprintw(LINES - 1, 0, "Menu de interaciones: || <: Inicio || >: Fin || G: Buscar || Ctrl+Z: Salir");
    refresh();
}

// Pide dirección al usuario y salta allí si es válida
void buscarDireccion() {
    endwin();   //Sale del modo curses para permitir entrada normal
    int pos;
    printf("\nDireccion (hex): ");
    scanf("%x", &pos);  // Leer dirección en hexadecimal
    getchar(); // limpiar buffer

    // Volver a iniciar curses
    initscr();
    raw();
    keypad(stdscr, TRUE);
    noecho();

    // Si es válida, actualizar offsetLinea y mostrar pantalla
    if (pos >= 0 && pos < filesize) {
        offsetLinea = pos / 16;
        mostrarPantalla();
    } else {
        mvprintw(LINES - 1, 0, "Direccion fuera de rango");
        refresh();
        sleep(1);
    }
}

int edita(const char *filename) {
    if (mapFile((char *)filename) == NULL) exit(EXIT_FAILURE);
    signal(SIGINT, cierre);

    mostrarPantalla();

    int cursorX = 9, cursorY = 0;
    move(cursorY, cursorX);
    int c = getch();

    while (c != 26) { // Ctrl+Z para salir alternativo
        switch (c) {
            
            case KEY_UP:
            if (cursorY > 0) cursorY--;
            else if (offsetLinea > 0) { offsetLinea--; mostrarPantalla(); }
            break;
            
            case KEY_DOWN:
            if (cursorY < LINES - 2) cursorY++;
            else if ((offsetLinea + LINES - 1) * 16 < filesize) {
                offsetLinea++;
                mostrarPantalla();
            }
            break;
            
            case KEY_LEFT:
            if (cursorX >= 3 + 9) cursorX -= 3;
            break;
            
            case KEY_RIGHT:
            if (cursorX < 9 + (16 * 3)) cursorX += 3;
            break;
            
            case 1: // Ctrl+Z
            cierre(SIGINT);
            break;
            
            case 'g': // tecla 'g' → Buscar dirección
            buscarDireccion();
            break;
            
            case '<': // Tecla '<' → Inicio
            offsetLinea = 0;
            mostrarPantalla();
            cursorY = 0;
            break;
            
            case '>': // Tecla '>' → Final
            offsetLinea = filesize / 16 - (LINES - 1);
            if (offsetLinea < 0) offsetLinea = 0;
            mostrarPantalla();
            cursorY = LINES - 2;
            break;
        }
        move(cursorY, cursorX);
        c = getch();
    }

    cierre(SIGINT);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Uso: %s <archivo>\n", argv[0]);
        return -1;
    }

    initscr();
    raw();
    keypad(stdscr, TRUE);
    noecho();

    edita(argv[1]);

    endwin();
    return 0;
}