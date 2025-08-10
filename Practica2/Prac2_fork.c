#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/mman.h>
#include <time.h>
#include <sys/time.h>

// Ordenamiento por bubble sort
void ordenar(int *arr, int inicio, int fin) {
    for (int i = inicio; i < fin - 1; i++)
        for (int j = inicio; j < fin - 1 - (i - inicio); j++)
            if (arr[j] > arr[j + 1]) {
                int t = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = t;
            }
}

// Merge para combinar dos mitades ordenadas
void merge(int *arr, int n) {
    int *temp = malloc(n * sizeof(int));
    int i = 0, j = n / 2, k = 0;
    while (i < n / 2 && j < n)
        temp[k++] = (arr[i] < arr[j]) ? arr[i++] : arr[j++];
    while (i < n / 2) temp[k++] = arr[i++];
    while (j < n) temp[k++] = arr[j++];
    for (i = 0; i < n; i++) arr[i] = temp[i];
    free(temp);
}

int main() {
    int n;
    printf("Ingrese el tamaño del arreglo: ");
    scanf("%d", &n);

    printf("Tamaño del arreglo: %d\n", n);

    // Reservar memoria compartida
    int *arr = mmap(NULL, n * sizeof(int),
                    PROT_READ | PROT_WRITE,
                    MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (arr == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    srand(time(NULL));
    for (int i = 0; i < n; i++)
        arr[i] = rand() % 100000;

    struct timeval inicio, fin;
    gettimeofday(&inicio, NULL); // Tiempo inicial

    printf("Iniciando ordenamiento con fork...\n");

    pid_t pid = fork();
    if (pid == 0) {
        // Proceso hijo: ordenar segunda mitad
        ordenar(arr, n / 2, n);
        printf("Hijo(PID: [%d]): terminó de ordenar la segunda mitad.\n", pid);
        exit(0);
    } else {
        // Proceso padre: ordenar primera mitad
        ordenar(arr, 0, n / 2);
        printf("Padre(PID: [%d]): terminó de ordenar la primera mitad.\n", pid);

        int status;
        wait(&status);
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
            printf("Hijo terminó correctamente.\n");
        else
            printf("Error en el hijo.\n");

        // Unir mitades ordenadas
        merge(arr, n);

        gettimeofday(&fin, NULL); // Tiempo final

        printf("Ordenamiento completado.\n");
        printf("Arreglo ordenado: ");
        for (int i = 0; i < n; i++) {
            printf("%d ", arr[i]);
        }
        printf("\n");

        // Calcular tiempo en segundos y microsegundos
        double tiempo = (fin.tv_sec - inicio.tv_sec) +
                        (fin.tv_usec - inicio.tv_usec) / 1e6;
        printf("Tiempo de ordenamiento: %.6f segundos\n", tiempo);
    }

    munmap(arr, n * sizeof(int));
    return 0;
}