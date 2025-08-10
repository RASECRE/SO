// ubicacion del archivo
//  cd /mnt/c/Users/josed/Desktop/este
//el ejecutable
// gcc LectorNTFS.c -o LectorNTFS
// ./LectorNTFS imagen
// prueba de ejecucion con la anterior practica
// ./LectorNTFS DISK1.DSK
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <string.h>

#define TAMANO_SECTOR 512
#define TABLA_PARTICION 0x1BE
#define PARTICION_TAMANO_ENTRADA 16
#define PARTICIONES_MAXIMAS 4

int fd;

void mostrarInformacionNTFS(char *mapa, int lba_inicio){
    long offset = lba_inicio * TAMANO_SECTOR;

    printf("\n--- Información del volumen NTFS ---\n");

    short bytes_por_sector = *(short *)&mapa[offset + 11];
    unsigned char sectors_por_cluster = mapa[offset + 13];
    unsigned short sectores_reservados = *(unsigned short *)&mapa[offset + 14];
    unsigned long sectores_totales = *(unsigned long *)&mapa[offset + 40];
    unsigned long mft_cluster = *(unsigned long *)&mapa[offset + 48];

    printf("Bytes por sector: %d\n", bytes_por_sector);
    printf("Sectores por cluster: %d\n", sectors_por_cluster);
    printf("Sectores reservados: %d\n", sectores_reservados);
    printf("Total de sectores: %lu\n", sectores_totales);
    printf("Inicio de la MFT (cluster): %lu\n", mft_cluster);
}

char *mapFile(char *filePath){
    fd = open(filePath, O_RDONLY);
    if (fd == -1){
        perror("Error abriendo el archivo");
        return NULL;
    }

    struct stat st;
    fstat(fd, &st);
    long fs = st.st_size;

    char *mapa = mmap(0, fs, PROT_READ, MAP_SHARED, fd, 0);
    if (mapa == MAP_FAILED){
        close(fd);
        perror("Error mapeando el archivo");
        return NULL;
    }

    return mapa;
}



int main(int argc, char const *argv[]){
    if (argc != 2){
        printf("Uso: %s <imagen_ntfs.img>\n", argv[0]);
        return -1;
    }

    char *mapa = mapFile((char *)argv[1]);
    if (!mapa) return -1;

    printf("Leyendo tabla de particiones (MBR)\n");

    for (int i = 0; i < PARTICIONES_MAXIMAS; i++){
        int entrada_offset = TABLA_PARTICION + i * PARTICION_TAMANO_ENTRADA;
        unsigned char estado = mapa[entrada_offset];
        unsigned char tipo_particion = mapa[entrada_offset + 4];
        int lba_start = *(int *)&mapa[entrada_offset + 8];
        int sectores_totales = *(int *)&mapa[entrada_offset + 12];
        printf("\nPartición %d:\n", i + 1);
        // entra en 0x80 y se activa pero en 0x00 se inactiva
        if (estado == 0x80) {
            printf("  Estado: Activa\n");
        } else {
            printf("  Estado: Inactiva\n");
        }
        printf("  Tipo: 0x%02X ", tipo_particion);
        if (tipo_particion == 0x07) {
            printf("(NTFS)\n");
        } else {
            printf("\n");
        }
        printf("  LBA de inicio: %d\n", lba_start);
        printf("  Sectores totales: %d\n", sectores_totales);

        if (tipo_particion == 0x07){
            mostrarInformacionNTFS(mapa, lba_start);
        }
    }

    munmap(mapa, TAMANO_SECTOR * 100); 
    close(fd);

    return 0;
}
