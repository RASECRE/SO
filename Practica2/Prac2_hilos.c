#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

int *arr;  // Arreglo dinámico global
int tam;   // Tamaño del arreglo

typedef struct {
    int inicio;
    int fin;
} parametros;

// Función para ordenar una parte del arreglo con bubble sort
void* ordenar(void* args) {
    parametros *p = (parametros *) args;
    for (int i = p->inicio; i < p->fin - 1; i++) {
        for (int j = p->inicio; j < p->fin - 1 - (i - p->inicio); j++) {
            if (arr[j] > arr[j + 1]) {
                int tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
            }
        }
    }
    pthread_exit(NULL);
}

// Función para mezclar dos mitades ordenadas del arreglo
void merge(int inicio, int medio, int fin) {
    int n1 = medio - inicio + 1;
    int n2 = fin - medio;

    int *L = malloc(n1 * sizeof(int));
    int *R = malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[inicio + i];
    for (int i = 0; i < n2; i++) R[i] = arr[medio + 1 + i];

    int i = 0, j = 0, k = inicio;
    while (i < n1 && j < n2) {
        arr[k++] = (L[i] <= R[j]) ? L[i++] : R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
}

int main() {
    printf("Introduce el tamaño del arreglo: ");
    scanf("%d", &tam);

    arr = malloc(sizeof(int) * tam);
    if (arr == NULL) {
        perror("Error al asignar memoria");
        return 1;
    }

    printf("Tamaño del arreglo: %d\n", tam);

    // Llenar el arreglo con números aleatorios
    srand(time(NULL));
    for (int i = 0; i < tam; i++)
        arr[i] = rand() % 10000;

    printf("Iniciando ordenamiento con hilos...\n");

    struct timeval inicio, fin;
    gettimeofday(&inicio, NULL);

    // Crear y lanzar los hilos
    pthread_t t1, t2;
    parametros p1 = {0, tam / 2};
    parametros p2 = {tam / 2, tam};

    pthread_create(&t1, NULL, ordenar, &p1);
    pthread_create(&t2, NULL, ordenar, &p2);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    // Mezclar las mitades ordenadas
    printf("Hilos terminados, combinando resultados...\n");
    merge(0, tam / 2 - 1, tam - 1);

    gettimeofday(&fin, NULL);

    long segundos = fin.tv_sec - inicio.tv_sec;
    long micros = fin.tv_usec - inicio.tv_usec;
    double tiempo = segundos + micros * 1e-6;

    //validar el arreglo ordenado
    for (int i = 0; i < tam - 1; i++) {
        if (arr[i] > arr[i + 1]) {
            printf("Error: el arreglo no está ordenado correctamente.\n");
            free(arr);
            return 1;
        }
    }
    printf("Arreglo ordenado correctamente.\n");

    // Mostrar el arreglo ordenado (opcional)
    printf("Arreglo ordenado: ");
    for (int i = 0; i < tam; i++) {
      printf("%d ", arr[i]);
    }
    printf("\n");
    printf("Ordenamiento completado.\n"); 

    // Mostrar el tiempo de ordenamiento
    printf("Arreglo ordenado con hilos en %.6f segundos\n", tiempo);

    // Liberar memoria
    free(arr);
    return 0;
  }