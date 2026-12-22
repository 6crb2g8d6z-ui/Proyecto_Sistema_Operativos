#include <stdio.h>
#include <string.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

// Funciones del esqueleto dado por Carlos 
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich);
int Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
int GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
int GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
int GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

// Funciones extra para no repetir lo mismo 
int NombreValido(const char *nombre);
int BuscarEntradaLibre(EXT_ENTRADA_DIR *directorio);
int BuscarInodoLibre(EXT_BYTE_MAPS *bytemaps);
int BuscarBloquesLibres(EXT_BYTE_MAPS *bytemaps, unsigned int *bloques, int cuantos);
int GuardarMetadatos(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *bytemaps, EXT_SIMPLE_SUPERBLOCK *superblock, FILE *fich);
int LeerLinea(char *comando, size_t capacidad);

int main(void) {
    char comando[LONGITUD_COMANDO];
    char orden[LONGITUD_COMANDO];
    char argumento1[LONGITUD_COMANDO];
    char argumento2[LONGITUD_COMANDO];
    EXT_SIMPLE_SUPERBLOCK ext_superblock;
    EXT_BYTE_MAPS ext_bytemaps;
    EXT_BLQ_INODOS ext_blq_inodos;
    EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
    EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
    EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
    FILE *fent;
    int terminar = 0;

    fent = fopen("particion.bin", "r+b");
    if (fent == NULL) {
        printf( "Error: no se pudo abrir particion.bin.\n");
        return 1;
    }

    // Lee los 100 bloques
    if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent) !=
        MAX_BLOQUES_PARTICION) {
        printf( "Error: no se pudo leer toda la particion.\n");
        fclose(fent);
        return 1;
    }


     // Copia los bloques de disco a las estructuras que usa el programa:
     // 0 = superbloque, 1 = bytemaps, 2 = inodos, 3 = directorio, 4-99 = datos.
     // sizeof(memdatos) equivale a 96 bloques de 512 bytes.
    memcpy(&ext_superblock, datosfich[0].dato, SIZE_BLOQUE);
    memcpy(&ext_bytemaps, datosfich[1].dato, SIZE_BLOQUE);
    memcpy(&ext_blq_inodos, datosfich[2].dato, SIZE_BLOQUE);
    memcpy(directorio, datosfich[3].dato, sizeof(directorio));
    memcpy(memdatos, &datosfich[PRIM_BLOQUE_DATOS], sizeof(memdatos));

    while (!terminar) {
        int comando_valido = 0;
        
        // Se vuelve a pedir una linea si la sintaxis o el numero de argumentos no son correctos
        while (!comando_valido && !terminar) {
            int estado_linea;

            printf(">> ");
            fflush(stdout);
            estado_linea = LeerLinea(comando, sizeof(comando));
            if (estado_linea == 0) {
                terminar = 1;
            } else if (estado_linea > 0) {
                comando_valido = ComprobarComando(comando, orden, argumento1, argumento2) == 0;
            }
        }

        if (!terminar) {
            // Las ordenes
            if (strcmp(orden, "info") == 0) {
                LeeSuperBloque(&ext_superblock);
            } else if (strcmp(orden, "bytemaps") == 0) {
                Printbytemaps(&ext_bytemaps);
            } else if (strcmp(orden, "dir") == 0) {
                Directorio(directorio, &ext_blq_inodos);
            } else if (strcmp(orden, "imprimir") == 0) {
                (void)Imprimir(directorio, &ext_blq_inodos, memdatos, argumento1);
            } else if (strcmp(orden, "rename") == 0) {
                if (Renombrar(directorio, &ext_blq_inodos, argumento1, argumento2) == 0) {
                    (void)GuardarMetadatos(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, fent);
                }
            } else if (strcmp(orden, "remove") == 0) {
                (void)Borrar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, argumento1, fent);
            } else if (strcmp(orden, "copy") == 0) {
                (void)Copiar(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, argumento1, argumento2, fent);
            } else if (strcmp(orden, "salir") == 0) {
                terminar = 1;
            } else {
                printf("ERROR: Comando ilegal [bytemaps,copy,dir,info,imprimir,rename,remove,salir]\n");
            }
        }
    }
    
     // Guarda el estado final tambien al salir
    if (GrabarDatos(memdatos, fent) != 0 || GuardarMetadatos(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, fent) != 0) {
        fclose(fent);
        return 1;
    }
    if (fclose(fent) != 0) {
        printf( "Error al cerrar la particion.\n");
        return 1;
    }
    return 0;
}

// Imprime el bytemap de los inodos y bloques, con 0 y 1
void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps) {
    int i;

    printf("Inodos :");
    for (i = 0; i < MAX_INODOS; ++i) {
        if (i > 0) {
            printf(" ");
        }
        printf("%u", (unsigned int)ext_bytemaps->bmap_inodos[i]);
    }
    printf("\n");

    printf("Bloques [0-25] :");
    for (i = 0; i <= 25; ++i) {
        if (i > 0) {
            printf(" ");
        }
        printf("%u", (unsigned int)ext_bytemaps->bmap_bloques[i]);
    }
    printf("\n");
}

// Imprime informacion general de la partición
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
    printf("Bloque %u Bytes\n", psup->s_block_size);
    printf("inodos particion = %u\n", psup->s_inodes_count);
    printf("inodos libres = %u\n", psup->s_free_inodes_count);
    printf("Bloques particion = %u\n", psup->s_blocks_count);
    printf("Bloques libres = %u\n", psup->s_free_blocks_count);
    printf("Primer bloque de datos = %u\n", psup->s_first_data_block);
}

// Comprueba la sintaxis del comando y separa la orden de sus argumentos
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2) {
    char *comando;
    char *palabra;

    orden[0] = '\0';
    argumento1[0] = '\0';
    argumento2[0] = '\0';

    comando = strtok(strcomando, " ");
    if (comando == NULL) {
        return -1;
    }

    if (strcmp(comando, "info") == 0 || strcmp(comando, "bytemaps") == 0 ||
        strcmp(comando, "dir") == 0 || strcmp(comando, "salir") == 0) {
        if (strtok(NULL, " ") != NULL) {
            return -1;
        }
        strcpy(orden, comando);
        return 0;
    }

    if (strcmp(comando, "remove") == 0 || strcmp(comando, "imprimir") == 0) {
        palabra = strtok(NULL, " ");
        if (palabra == NULL) {
            return -1;
        }
        strcpy(argumento1, palabra);
        if (strtok(NULL, " ") != NULL) {
            return -1;
        }
        strcpy(orden, comando);
        return 0;
    }

    if (strcmp(comando, "rename") == 0 || strcmp(comando, "copy") == 0) {
        palabra = strtok(NULL, " ");
        if (palabra == NULL) {
            return -1;
        }
        strcpy(argumento1, palabra);
        palabra = strtok(NULL, " ");
        if (palabra == NULL) {
            return -1;
        }
        strcpy(argumento2, palabra);
        if (strtok(NULL, " ") != NULL) {
            return -1;
        }
        strcpy(orden, comando);
        return 0;
    }

    strcpy(orden, comando);
    return 0;
}

// Busca un archivo en el directorio a partir de su nombre
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){

    int i = 0;

    if (directorio == NULL || inodos == NULL || nombre == NULL){
        return -1;
    }

    for (i = 0; i < MAX_FICHEROS; i++){
    //Cuando el inodo es distinto de NULL_INODO y el nombre coincide con el buscado, se devuelve la posición{
        if (directorio[i].dir_inodo != NULL_INODO && strcmp(directorio[i].dir_nfich, nombre) == 0)
        {
            return i;
        }
    }
//Si no se encuentra el fichero, se devuelve -1
    return -1;
}

// Muestra los archivos del directorio junto con su información y bloques ocupados
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
    int i;

    for (i = 1; i < MAX_FICHEROS; ++i) {
        unsigned int numero_inodo = directorio[i].dir_inodo;

        if (numero_inodo != NULL_INODO && numero_inodo < MAX_INODOS) {
            EXT_SIMPLE_INODE *inodo = &inodos->blq_inodos[numero_inodo];
            int num_bloques = (int)((inodo->size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE);
            int j;
            
            //Los 16 caracteres es el máximo que cabe en dir_nfich (17 bytes contando el '\0')
            printf("%-16stamaño:%u    inodo:%u bloques:", directorio[i].dir_nfich, inodo->size_fichero, numero_inodo);
            for (j = 0; j < num_bloques; ++j) {
                printf(" %u", (unsigned int)inodo->i_nbloque[j]);
            }
            printf("\n");
        }
    }
}

// Cambia el nombre de un archivo comprobando que el nuevo nombre sea válido y no esté repetido
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo) {
    int posicion = 0;

    if (directorio == NULL || inodos == NULL || nombreantiguo == NULL || nombrenuevo == NULL){
        return -1;
    }
    //Se comprueba que el nombre nuevo no sea demasiado largo
    if (strlen(nombrenuevo) >= LEN_NFICH){
        printf("Error: el nombre nuevo es demasiado largo.\n");
        return -1;
    }

    //Se busca la posición del fichero con el nombre antiguo
    posicion = BuscaFich(directorio, inodos, nombreantiguo);

    if (posicion == -1){
        printf("ERROR: Fichero %s no encontrado\n", nombreantiguo);
        return -1;
    }
    
    //Se comprueba que no exista un fichero con el nombre nuevo
    if (BuscaFich(directorio, inodos, nombrenuevo) != -1){
        printf("ERROR: El fichero %s ya existe\n", nombrenuevo);
        return -1;
    }

    strcpy(directorio[posicion].dir_nfich, nombrenuevo);

    return 0;
}

// Imprime exactamente size_fichero bytes y los bloques pueden estar en cualquier orden 
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre) {
    int indice = BuscaFich(directorio, inodos, nombre);
    int num_bloques;
    unsigned int restantes;
    int ultimo_byte = '\0';
    int tiene_bytes = 0;
    int i;

    if (indice < 0) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return -1;
    }
    restantes = inodos->blq_inodos[directorio[indice].dir_inodo].size_fichero;
    num_bloques = (int)((restantes + SIZE_BLOQUE - 1) / SIZE_BLOQUE);
    
    for (i = 0; i < num_bloques; ++i) {
        unsigned int numero_bloque = inodos->blq_inodos[directorio[indice].dir_inodo].i_nbloque[i];
        size_t cantidad;
        unsigned char *datos_bloque = memdatos[numero_bloque - PRIM_BLOQUE_DATOS].dato;

        if (restantes < SIZE_BLOQUE) {
            cantidad = restantes;
        } else {
            cantidad = SIZE_BLOQUE;
        }
        if (fwrite(datos_bloque, 1, cantidad, stdout) != cantidad) {
            printf("\nError al imprimir el contenido.\n");
            return -1;
        }
        if (cantidad > 0) {
            ultimo_byte = datos_bloque[cantidad - 1];
            tiene_bytes = 1;
        }
        restantes -= (unsigned int)cantidad;
    }
    if (!tiene_bytes || ultimo_byte != '\n') {
        printf("\n");
    }
    return 0;
}

// Libera el inodo y todos sus bloques
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, char *nombre, FILE *fich) {
    int indice = BuscaFich(directorio, inodos, nombre);
    unsigned int numero_inodo;
    EXT_SIMPLE_INODE *inodo;
    int num_bloques;
    int i;

    if (indice < 0) {
        printf("ERROR: Fichero %s no encontrado\n", nombre);
        return -1;
    }

    numero_inodo = directorio[indice].dir_inodo;
    inodo = &inodos->blq_inodos[numero_inodo];
    num_bloques = (int)((inodo->size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE);
    
    for (i = 0; i < num_bloques; ++i) {
        unsigned int bloque = inodo->i_nbloque[i];
        ext_bytemaps->bmap_bloques[bloque] = 0;
        ++ext_superblock->s_free_blocks_count;
    }
    
    inodo->size_fichero = 0;
    
    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i) {
        inodo->i_nbloque[i] = NULL_BLOQUE;
    }
    
    ext_bytemaps->bmap_inodos[numero_inodo] = 0;
    ++ext_superblock->s_free_inodes_count;
    directorio[indice].dir_nfich[0] = '\0';
    directorio[indice].dir_inodo = NULL_INODO;

    if (GuardarMetadatos(directorio, inodos, ext_bytemaps, ext_superblock, fich) != 0) {
        return -1;
    }
    return 0;
}

// Copia el contenido a un inodo y bloques NUEVOS. Primero reserva todos los recursos y si no hay espacio, no cambia ningun bytemap ni contador
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino, FILE *fich) {
    int indice_origen = BuscaFich(directorio, inodos, nombreorigen);
    int indice_destino;
    int numero_inodo_nuevo;
    unsigned int numero_inodo_origen;
    unsigned int bloques_nuevos[MAX_NUMS_BLOQUE_INODO];
    EXT_SIMPLE_INODE *inodo_origen;
    EXT_SIMPLE_INODE *inodo_nuevo;
    int num_bloques;
    int i;

    if (indice_origen < 0) {
        printf("ERROR: Fichero %s no encontrado\n", nombreorigen);
        return -1;
    }

    if (!NombreValido(nombredestino)) {
        printf( "Error: nombre destino invalido (maximo %d caracteres, sin espacios).\n", LEN_NFICH - 1);
        return -1;
    }

    if (BuscaFich(directorio, inodos, nombredestino) >= 0) {
        printf("ERROR: El fichero %s ya existe\n", nombredestino);
        return -1;
    }

    indice_destino = BuscarEntradaLibre(directorio);
    numero_inodo_nuevo = BuscarInodoLibre(ext_bytemaps);
    
    if (indice_destino < 0) {
        printf( "Error: no quedan entradas libres en el directorio.\n");
        return -1;
    }

    if (numero_inodo_nuevo < 0) {
        printf( "Error: no quedan inodos libres.\n");
        return -1;
    }

    num_bloques = (int)((inodos->blq_inodos[directorio[indice_origen].dir_inodo].size_fichero + SIZE_BLOQUE - 1) / SIZE_BLOQUE);
    
    if (BuscarBloquesLibres(ext_bytemaps, bloques_nuevos, num_bloques) != 0) {
        printf( "Error: no hay bloques libres suficientes.\n");
        return -1;
    }

    numero_inodo_origen = directorio[indice_origen].dir_inodo;
    inodo_origen = &inodos->blq_inodos[numero_inodo_origen];
    inodo_nuevo = &inodos->blq_inodos[numero_inodo_nuevo];

    inodo_nuevo->size_fichero = inodo_origen->size_fichero;

    for (i = 0; i < MAX_NUMS_BLOQUE_INODO; ++i) {
        inodo_nuevo->i_nbloque[i] = NULL_BLOQUE;
    }

    for (i = 0; i < num_bloques; ++i) {
        unsigned int bloque_origen = inodo_origen->i_nbloque[i];
        unsigned int bloque_nuevo = bloques_nuevos[i];

        memcpy(&memdatos[bloque_nuevo - PRIM_BLOQUE_DATOS], &memdatos[bloque_origen - PRIM_BLOQUE_DATOS], SIZE_BLOQUE);
        inodo_nuevo->i_nbloque[i] = (unsigned short int)bloque_nuevo;
        ext_bytemaps->bmap_bloques[bloque_nuevo] = 1;
        --ext_superblock->s_free_blocks_count;
    }

    ext_bytemaps->bmap_inodos[numero_inodo_nuevo] = 1;
    --ext_superblock->s_free_inodes_count;
    strcpy(directorio[indice_destino].dir_nfich, nombredestino);
    directorio[indice_destino].dir_inodo = (unsigned short int)numero_inodo_nuevo;

    // Primero se escriben los datos nuevos y despues los metadatos que los referencian
    if (GrabarDatos(memdatos, fich) != 0 || GuardarMetadatos(directorio, inodos, ext_bytemaps, ext_superblock, fich) != 0) {
        return -1;
    }

    return 0;
}

// Escribe el bloque 2 de inodos y el bloque 3 del directorio
int Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich) {
    unsigned char bloque_directorio[SIZE_BLOQUE] = {0};

    // Bloque 2, la lista de inodos ocupa exactamente un bloque
    if (fseek(fich, 2L * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(inodos, 1, SIZE_BLOQUE, fich) != SIZE_BLOQUE) {
        printf( "Error al guardar el bloque de inodos.\n");
        return -1;
    }

    // El array del directorio puede ocupar menos de 512 bytes. Se rellena un bloque temporal para no escribir fuera del array de entradas
    memcpy(bloque_directorio, directorio, sizeof(EXT_ENTRADA_DIR) * MAX_FICHEROS);
    
    // Bloque 3, se escribe el directorio completo rellenando con ceros el espacio restante hasta completar el bloque
    if (fseek(fich, 3L * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(bloque_directorio, 1, SIZE_BLOQUE, fich) != SIZE_BLOQUE) {
        printf( "Error al guardar el bloque del directorio.\n");
        return -1;
    }
    return 0;
}

// Bloque 1, bytemap de bloques y bytemap de inodos
int GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
    if (fseek(fich, 1L * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(ext_bytemaps, 1, SIZE_BLOQUE, fich) != SIZE_BLOQUE) {
        printf( "Error al guardar los bytemaps.\n");
        return -1;
    }
    return 0;
}

// Bloque 0, superbloque y contadores de espacio
int GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
    if (fseek(fich, 0, SEEK_SET) != 0 ||
        fwrite(ext_superblock, 1, SIZE_BLOQUE, fich) != SIZE_BLOQUE) {
        printf( "Error al guardar el superbloque.\n");
        return -1;
    }
    return 0;
}

// Bloques 4-99, los 96 bloques de datos
int GrabarDatos(EXT_DATOS *memdatos, FILE *fich) {
    if (fseek(fich, (long)PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET) != 0 ||
        fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich) != MAX_BLOQUES_DATOS) {
        printf( "Error al guardar los bloques de datos.\n");
        return -1;
    }
    return 0;
}

// Devuelve 1 si el nombre cabe o si se acepta, ya que si contiene espacio se considera como otro argumento 
int NombreValido(const char *nombre) {
    size_t i;
    size_t longitud;

    if (nombre == NULL || (longitud = strlen(nombre)) == 0 || longitud >= LEN_NFICH) {
        return 0;
    }
    
    for (i = 0; i < longitud; ++i) {
        if (nombre[i] == ' ' || nombre[i] == '/' || nombre[i] == '\\') {
            return 0;
        }
    }
    return 1;
}

// Primera posicion vacia del directorio, sin contar la raiz que es la 0
int BuscarEntradaLibre(EXT_ENTRADA_DIR *directorio) {
    int i;
    for (i = 1; i < MAX_FICHEROS; ++i) {
        if (directorio[i].dir_inodo == NULL_INODO) {
            return i;
        }
    }
    return -1;
}

// Primer inodo libre, los indices 0, 1 y 2 estan reservados
int BuscarInodoLibre(EXT_BYTE_MAPS *bytemaps) {
    int i;
    for (i = 3; i < MAX_INODOS; ++i) {
        if (bytemaps->bmap_inodos[i] == 0) {
            return i;
        }
    }
    return -1;
}

// Reune primero todos los bloques necesarios
int BuscarBloquesLibres(EXT_BYTE_MAPS *bytemaps, unsigned int *bloques, int cuantos) {
    int encontrados = 0;
    int i;

    for (i = PRIM_BLOQUE_DATOS; i < MAX_BLOQUES_PARTICION && encontrados < cuantos; ++i) {
        if (bytemaps->bmap_bloques[i] == 0) {
            bloques[encontrados++] = (unsigned int)i;
        }
    }
    if (encontrados == cuantos) {
        return 0;
    }
    return -1;
}

// Guarda todos los metadatos en sus bloques
int GuardarMetadatos(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *bytemaps, EXT_SIMPLE_SUPERBLOCK *superblock, FILE *fich) {
    if (Grabarinodosydirectorio(directorio, inodos, fich) != 0 || GrabarByteMaps(bytemaps, fich) != 0 || GrabarSuperBloque(superblock, fich) != 0 || fflush(fich) != 0) {
        return -1;
    }
    return 0;
}

// Lee una linea y descarta el resto si excede el buffer
int LeerLinea(char *comando, size_t capacidad) {
    size_t longitud;
    int estado;
    int caracter;

    // Como la longitud de comando lo hemos puesto a 100 y queremos leer hasta los salto de lineas
    estado = scanf("%99[^\n]", comando);
    if (estado == EOF) {
        return 0;
    }
    if (estado == 0) {
        caracter = getchar();
        if (caracter == EOF) {
            return 0;
        }
        return -1;
    }

    longitud = strlen(comando);
    caracter = getchar();
    if (longitud == capacidad - 1 && caracter != '\n' && caracter != EOF) {
        while (caracter != '\n' && caracter != EOF) {
            caracter = getchar();
        }
        printf("Error: comando demasiado largo.\n");
        return -1;
    }
    return 1;
}
