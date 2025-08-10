#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

// Configuración
#define STORAGE_ID "/MensajesMemoriaCompartida"
#define MAX_MESSAGES 10 // Cantidad máxima de mensajes
#define MESSAGE_SIZE 50 // Tamaño de cada mensaje

// Estructura de la cola
typedef struct {
    int in;
    int out;
    int count; // Cantidad actual de mensajes
    char messages[MAX_MESSAGES][MESSAGE_SIZE];
} MessageQueue;

int main() {
    int mem;
    MessageQueue *queue;

    // Abre la memoria compartida
    mem = shm_open(STORAGE_ID, O_RDWR, 0666);
    if (mem == -1) {
        perror("shm_open");
        return 1;
    }

    // Mapea la memoria compartida
    queue = mmap(NULL, sizeof(MessageQueue), PROT_READ | PROT_WRITE, MAP_SHARED, mem, 0);
    if (queue == MAP_FAILED) {
        perror("mmap");
        return 2;
    }

    // mensaje de bienvenida
    printf("Bienvenido al sistema de gestión de mensajes.\n");

    int opcion;

    // Bucle del menú de mensajes
    do {
        printf("\n---- MENÚ DE MENSAJES ----\n");
        printf("1. Leer siguiente mensaje\n");
        printf("2. Ver cantidad de mensajes\n");
        printf("3. Eliminar mensaje sin leer\n");
        printf("4. Eliminar todos los mensajes\n");
        printf("5. Salir\n");
        printf("Seleccione una opción: ");
        scanf("%d", &opcion);
        getchar(); // limpia el salto de línea del buffer

        switch (opcion) {
            // Manejo de las opciones del menú
            // Opción 1: Leer siguiente mensaje
            case 1:
                if (queue->count == 0) {
                    printf("No hay mensajes para leer.\n");
                } else {
                    printf("Mensaje leído: \"%s\"\n", queue->messages[queue->out]);
                    memset(queue->messages[queue->out], 0, MESSAGE_SIZE);
                    queue->out = (queue->out + 1) % MAX_MESSAGES;
                    queue->count--;
                    printf("Mensaje leído correctamente. Mensajes restantes: %d\n", queue->count);
                }
                break;

            // Opción 2: Eliminar mensaje sin leer (elimina el mensaje actual sin leerlo)
            case 2:
                printf("Cantidad actual de mensajes: %d\n", queue->count);
                break;

            // Opción 3: Ver cantidad de mensajes
            case 3:
                if (queue->count == 0) {
                    printf("No hay mensajes para eliminar.\n");
                } else {
                    memset(queue->messages[queue->out], 0, MESSAGE_SIZE);
                    queue->out = (queue->out + 1) % MAX_MESSAGES;
                    queue->count--;
                    printf("Mensaje eliminado sin leer. Mensajes restantes: %d\n", queue->count);
                }
                break;

            // Opción 4: Eliminar todos los mensajes    
            case 4:
                if (queue->count == 0) {
                    printf("No hay mensajes que eliminar.\n");
                } else {
                    for (int i = 0; i < queue->count; i++) {
                        memset(queue->messages[(queue->out + i) % MAX_MESSAGES], 0, MESSAGE_SIZE);
                    }
                    queue->out = 0;
                    queue->in = 0;
                    queue->count = 0;
                    printf("Todos los mensajes han sido eliminados.\n");
                }
                break;

            // Opción 5: Salir del programa
            case 5:
                printf("Saliendodel programa...\n");
                break;

            default:
                printf("Opcion no valida\n");
        }

    } while (opcion != 5);

    munmap(queue, sizeof(MessageQueue));
    close(mem);
    return 0;
}