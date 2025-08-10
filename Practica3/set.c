#include <stdio.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

// Nombre del objeto de memoria compartida
#define STORAGE_ID "/MensajesMemoriaCompartida"

// Cantidad máxima de mensajes y tamaño por mensaje
#define MAX_MESSAGES 10
#define MESSAGE_SIZE 50

// Estructura que contiene la cola circular de mensajes
typedef struct {
    int in;    // índice de escritura
    int out;   // índice de lectura
    int count; // cantidad actual de mensajes
    char messages[MAX_MESSAGES][MESSAGE_SIZE]; 
} MessageQueue;

int main() {
    int men;                
    MessageQueue *queue;    // Puntero a la estructura compartida

    // Crear o abrir el objeto de memoria compartida
    men = shm_open(STORAGE_ID, O_CREAT | O_RDWR, 0666);
    if (men == -1) {
        perror("shm_open"); // Error si no se puede abrir o crear
        return 1;
    }

    // Asigna el tamaño necesario al objeto (estructura completa)
    if (ftruncate(men, sizeof(MessageQueue)) == -1) {
        perror("ftruncate"); // Error si no puede ajustar el tamaño
        return 2;
    }

    // Mapea el objeto de memoria compartida al espacio del proceso
    queue = mmap(NULL, sizeof(MessageQueue), PROT_READ | PROT_WRITE, MAP_SHARED, men, 0);
    if (queue == MAP_FAILED) {
        perror("mmap"); // Error al mapear
        return 3;
    }

    // Inicializa la estructura solo si todo está en cero (primera vez)
    if (queue->in == 0 && queue->out == 0 && queue->count == 0)
        memset(queue, 0, sizeof(MessageQueue));

    // Verifica si la cola está llena
    if (queue->count == MAX_MESSAGES) {
        printf("Cola llena. No se puede escribir más mensajes.\n");
        return 4;
    }

    // Solicita al usuario que ingrese un mensaje
    char msg[MESSAGE_SIZE];
    printf("Ingrese su mensaje: ");
    fgets(msg, MESSAGE_SIZE, stdin);

    // Elimina el salto de línea al final si es que hay
    msg[strcspn(msg, "\n")] = '\0';

    // Copia el mensaje en el in
    strncpy(queue->messages[queue->in], msg, MESSAGE_SIZE);

    // Actualiza el índice de escritura y la cantidad de mensajes
    queue->in = (queue->in + 1) % MAX_MESSAGES;
    queue->count++;

    printf("Mensaje enviado correctamente.\n");

    // Libera el mapeo de memoria
    munmap(queue, sizeof(MessageQueue));

    // Cierra el descriptor de memoria compartida
    close(men);

    return 0;
}
