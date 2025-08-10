// ubicacion del archivo
//  cd /mnt/c/Users/josed/Desktop/este
// el ejecutable
// gcc ProyectoFinal.c -o PF
// ./PF
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define TAMANO_SECTOR 512
#define TABLA_PARTICION 0x1BE
#define TAMANO_ENTRADA_PARTICION 16
#define PARTICIONES_MAXIMAS 4
#define MAX_ARCHIVOS 1024

#pragma pack(push, 1)

typedef struct{
    char firma[4];
    uint16_t offset_fixup;
    uint16_t entradas_fixup;
    uint64_t numero_secuencia_log;
    uint16_t numero_secuencia;
    uint16_t enlaces_duros;
    uint16_t offset_atributos;
    uint16_t banderas;
    uint32_t tamano_usado;
    uint32_t tamano_asignado;
    uint64_t registro_base;
    uint16_t id_siguiente_atributo;
} NTFS_REGISTRO_MFT;

typedef struct{
    uint32_t tipo;
    uint32_t longitud;
    uint8_t no_residente;
    uint8_t longitud_nombre;
    uint16_t offset_nombre;
    uint16_t banderas;
    uint16_t id_atributo;
} NTFS_ATRIBUTO;

typedef struct{
    uint64_t creacion;
    uint64_t modificacion;
    uint64_t mod_mft;
    uint64_t acceso;
} ATRIBUTO_INFO_ESTANDAR;

typedef struct{
    uint64_t referencia_padre;
    uint64_t creacion;
    uint64_t modificado;
    uint64_t mft_modificado;
    uint64_t acceso;
    uint64_t tamano_asignado;
    uint64_t tamano_real;
    uint32_t atributos_archivo;
    uint32_t reparse;
    uint8_t longitud_nombre;
    uint8_t tipo_nombre;
    uint16_t nombre[255];
} ATRIBUTO_NOMBRE_ARCHIVO;

#pragma pack(pop)

int fd_imagen;
long tamano_mapa;
char *mapa_global;

typedef struct{
    char nombre[256];
    long offset_contenido;
    long tamano;
} ArchivoGuardable;
ArchivoGuardable archivos[MAX_ARCHIVOS];
int total_archivos=0;

char *abrirYMapear(const char *ruta){
    fd_imagen=open(ruta, O_RDONLY);
    if(fd_imagen==-1){
        perror("Error abriendo el archivo");
        return NULL;
    }
    struct stat info;
    fstat(fd_imagen, &info);
    tamano_mapa=info.st_size;
    char *mapa=mmap(NULL, tamano_mapa, PROT_READ, MAP_SHARED, fd_imagen, 0);
    if(mapa==MAP_FAILED){
        perror("Error mapeando el archivo");
        close(fd_imagen);
        return NULL;
    }
    return mapa;
}

void mostrarFecha(uint64_t tiempo){
    if(tiempo==0){
        printf("%-20s", "N/A");
        return;
    }
    time_t tiempo_unix=(tiempo/10000000)-11644473600LL;
    struct tm *tm_info=localtime(&tiempo_unix);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    printf("%-20s", buffer);
}

void mostrarTamano(uint64_t tamano){
    if(tamano == 0){
        printf("%-12s", "0 B");
        return;
    }
    
    const char* unidades[] = {"B", "KB", "MB"};
    int unidad = 0;
    double tam = (double)tamano;
    
    while(tam >= 1024 && unidad < 4){
        tam /= 1024;
        unidad++;
    }
    
    char buffer[20];
    if(unidad == 0){
        snprintf(buffer, sizeof(buffer), "%.0f %s", tam, unidades[unidad]);
    } else {
        snprintf(buffer, sizeof(buffer), "%.1f %s", tam, unidades[unidad]);
    }
    printf("%-12s", buffer);
}

void leerMFT(char *mapa, long inicio_particion, long cluster_mft, int bytes_por_sector, int sectores_por_cluster){
    long tamano_cluster=bytes_por_sector*sectores_por_cluster;
    long inicio_mft=inicio_particion +(cluster_mft*tamano_cluster);

    // Encabezado
    printf("%-5s| %-30s| %-10s| %-12s| %-15s| %-20s| %-20s| %-20s| %-20s\n",
           "#", "Nombre", "Tipo", "Tamaño", "Atributos", "Creado", "Modificado", "MFT Modificado", "Acceso");
    printf("-----|--------------------------------|-----------|-------------|----------------|--------------------|--------------------|--------------------|--------------------\n");

    for(int i=0; i<256; i++){
        long offset=inicio_mft +(i*1024);
        if(offset+sizeof(NTFS_REGISTRO_MFT)>tamano_mapa){
            break;
        } 

        NTFS_REGISTRO_MFT *registro=(NTFS_REGISTRO_MFT *)&mapa[offset];
        if(memcmp(registro->firma, "FILE", 4) != 0){
            continue;
        } 

        int offset_atributo=registro->offset_atributos;
        uint64_t creado=0, modificado=0, mft_mod=0, acceso=0;
        uint64_t tamano_archivo=0;  
        char nombre[256]="";
        int es_directorio=registro->banderas&0x02;
        int atributos=0;
        long offset_contenido=0;
        long tamano_contenido=0;

        while(1){
            NTFS_ATRIBUTO *atributo=(NTFS_ATRIBUTO *)&mapa[offset+offset_atributo];
            if(atributo->tipo==0xFFFFFFFF||atributo->longitud==0){
                break;
            } 

            if(atributo->tipo==0x10){
                ATRIBUTO_INFO_ESTANDAR *info=(ATRIBUTO_INFO_ESTANDAR *)&mapa[offset+offset_atributo+0x18];
                creado=info->creacion;
                modificado=info->modificacion;
                mft_mod=info->mod_mft;
                acceso=info->acceso;
            } else if(atributo->tipo==0x30){
                uint16_t offset_nombre=*(uint16_t *)&mapa[offset+offset_atributo+0x14];
                ATRIBUTO_NOMBRE_ARCHIVO *fn=(ATRIBUTO_NOMBRE_ARCHIVO *)&mapa[offset+offset_atributo+offset_nombre];
                for(int j=0; j<fn->longitud_nombre; j++){
                    nombre[j]=fn->nombre[j]&0xFF;
                }
                nombre[fn->longitud_nombre]='\0';
                atributos=fn->atributos_archivo;
                tamano_archivo=fn->tamano_real;
            } else if(atributo->tipo==0x80&&atributo->no_residente==0){
                uint32_t tamano=*(uint32_t *)&mapa[offset+offset_atributo+0x10];
                uint16_t offset_datos=*(uint16_t *)&mapa[offset+offset_atributo+0x14];
                offset_contenido=offset+offset_atributo+offset_datos;
                tamano_contenido=tamano;
                // Si no se encuentra el tamaño se toma este
                if(tamano_archivo == 0){
                    tamano_archivo = tamano;
                }
            }
            offset_atributo+=atributo->longitud;
        }

        if (strlen(nombre) > 0) {
            char tipo[15];
            if (es_directorio) {
                strcpy(tipo, "Directorio");
                tamano_archivo = 0; // Los directorios no tienen tamaño de contenido
            } else {
                strcpy(tipo, "Archivo");
            }

            // Filas con diviciones
            printf("%-5d| %-30s| %-10s| ", i, nombre, tipo);
            
            // Mostrar tamaño
            mostrarTamano(tamano_archivo);
            printf("| ");

            // Atributos
            if (atributos & 0x01) {
                printf("[RO] ");
            } 
            if (atributos & 0x02) {
                printf("[OC] ");
            } 
            if (atributos & 0x04) {
                printf("[SYS] ");
            } 

            printf("%-9s| ", "");

            mostrarFecha(creado);
            printf("| ");
            mostrarFecha(modificado);
            printf("| ");
            mostrarFecha(mft_mod);
            printf("| ");
            mostrarFecha(acceso);
            printf("\n");

            if (tamano_contenido > 0 && total_archivos < MAX_ARCHIVOS) {
                strcpy(archivos[total_archivos].nombre, nombre);
                archivos[total_archivos].offset_contenido = offset_contenido;
                archivos[total_archivos].tamano = tamano_contenido;
                total_archivos++;
            }
        }

    }
}

void visualizarArchivo(){
    if(total_archivos==0) return;

    printf("\nArchivos disponibles para visualizar:\n");
    for(int i=0; i<total_archivos; i++){
        printf("[%d] %s (%ld bytes)\n", i, archivos[i].nombre, archivos[i].tamano);
    }

    int eleccion;
    printf("\nSeleccione un archivo para visualizar: ");
    scanf("%d", &eleccion);

    if(eleccion<0||eleccion>=total_archivos){
        printf("Selección inválida.\n");
        return;
    }

    printf("\nContenido del archivo '%s':\n\n", archivos[eleccion].nombre);
    fwrite(&mapa_global[archivos[eleccion].offset_contenido], 1, archivos[eleccion].tamano, stdout);
    printf("\n\nFin del archivo\n");
}

void guardarArchivo(){
    if(total_archivos==0){
        return;
    } 

    printf("\nArchivos disponibles para guardar:\n");
    for(int i=0; i<total_archivos; i++){
        printf("[%d] %s (%ld bytes)\n", i, archivos[i].nombre, archivos[i].tamano);
    }

    int eleccion;
    printf("\nSeleccione un archivo para guardar: ");
    scanf("%d", &eleccion);

    if(eleccion<0||eleccion>=total_archivos){
        printf("Selección inválida.\n");
        return;
    }

    char salida[260];
    printf("Nombre para el archivo de salida: ");
    scanf("%s", salida);

    FILE *out=fopen(salida, "wb");
    if(!out){
        perror("No se pudo abrir el archivo de salida");
        return;
    }
    fwrite(&mapa_global[archivos[eleccion].offset_contenido], 1, archivos[eleccion].tamano, out);
    fclose(out);
    printf("Archivo guardado como '%s'\n", salida);
}

void mostrarInformacionNTFS(char *mapa, int lba_inicio){
    long offset=(long)lba_inicio*TAMANO_SECTOR;
    short bytes_por_sector=*(short *)&mapa[offset+11];
    unsigned char sectores_por_cluster=mapa[offset+13];
    unsigned long cluster_mft=*(unsigned long *)&mapa[offset+48];

    leerMFT(mapa, offset, cluster_mft, bytes_por_sector, sectores_por_cluster);
}

int main(int argc, char *argv[]){
    if(argc!=2){
        printf("Uso: %s <im_ntfs.img>\n", argv[0]);
        return 1;
    }

    mapa_global=abrirYMapear(argv[1]);
    if(!mapa_global){
        return 1;
    } 

    for(int i=0; i<PARTICIONES_MAXIMAS; i++){
        int offset_entrada=TABLA_PARTICION+i*TAMANO_ENTRADA_PARTICION;
        unsigned char tipo_particion=mapa_global[offset_entrada+4];
        int lba_inicio=*(int *)&mapa_global[offset_entrada+8];
        if(tipo_particion==0x07){
            mostrarInformacionNTFS(mapa_global, lba_inicio);
            break;
        }
    }

    visualizarArchivo();
    guardarArchivo();

    munmap(mapa_global, tamano_mapa);
    close(fd_imagen);
    return 0;
}