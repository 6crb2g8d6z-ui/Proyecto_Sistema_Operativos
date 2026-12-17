#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cabeceras.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main(void)
{
	 char comando[LONGITUD_COMANDO];
	 char orden[LONGITUD_COMANDO];
	 char argumento1[LONGITUD_COMANDO];
	 char argumento2[LONGITUD_COMANDO];
	 
	 int i,j;
	 unsigned long int m;
     EXT_SIMPLE_SUPERBLOCK ext_superblock;
     EXT_BYTE_MAPS ext_bytemaps;
     EXT_BLQ_INODOS ext_blq_inodos;
     EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
     EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
     EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
     int entradadir;
     int grabardatos;
     FILE *fent;
     
     fent = fopen("particion.bin","r+b");
     if (fent == NULL)
         return 1;
     fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    
     
     
     memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
     memcpy(&directorio,(EXT_ENTRADA_DIR *)&datosfich[3], SIZE_BLOQUE);
     memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
     memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
     memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
     
     // Buce de tratamiento de comandos
     for (;;){
		 do {
		 printf (">> ");
		 fflush(stdin);
		 fgets(comando, LONGITUD_COMANDO, stdin);
		 } while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);
	     if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
            continue;
            }
         // Escritura de metadatos en comandos rename, remove, copy     
         Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
         GrabarByteMaps(&ext_bytemaps,fent);
         GrabarSuperBloque(&ext_superblock,fent);
         if (grabardatos)
           GrabarDatos(&memdatos,fent);
         grabardatos = 0;
         //Si el comando es salir se habrán escrito todos los metadatos
         //faltan los datos y cerrar
         if (strcmp(orden,"salir")==0){
            GrabarDatos(&memdatos,fent);
            fclose(fent);
            return 0;
         }
     }
}


void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps){
    for (int i = 0; i < 24; i++)
        printf("Inodo %d: %d\n", i, ext_bytemaps->bmap_inodos[i]);

    for (int i = 0; i < 25; i++)
        printf("Bloque %d: %d\n", i, ext_bytemaps->bmap_bloques[i]);

}
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup) {
    if (psup == NULL)
        return;

    FILE *fent = fopen("particion.bin", "rb");
    if (fent == NULL)
        return;

    fread(psup, SIZE_BLOQUE, 1, fent);
    fclose(fent);
}

int ComprobarComando(char *strcomando, char *orden,char *argumento1, char *argumento2){
    char *comando;
    char *palabra;

//Limpiar las cadenas de orden y argumentos
    strcpy(orden, "");
    strcpy(argumento1, "");
    strcpy(argumento2, "");

    comando = strtok(strcomando, " \n");

    if (comando == NULL){
        return -1;
    }

    if (strcmp(comando, "dir") == 0 ||strcmp(comando, "salir") == 0){

        if (strtok(NULL, " \n") != NULL){
            return -1;
        }

        strcpy(orden, comando);
        return 0;
    }

    if (strcmp(comando, "remove") == 0 || strcmp(comando, "imprimir") == 0){

        palabra = strtok(NULL, " \n");

        if (palabra == NULL){
            return -1;
        }

        strcpy(argumento1, palabra);

        if (strtok(NULL, " \n") != NULL){
            return -1;
        }

        strcpy(orden, comando);
        return 0;
    }

    if (strcmp(comando, "rename") == 0 ||strcmp(comando, "copy") == 0){

        palabra = strtok(NULL, " \n");

        if (palabra == NULL){
            return -1;
        }

        strcpy(argumento1, palabra);

        palabra = strtok(NULL, " \n");

        if (palabra == NULL){
            return -1;
        }

        strcpy(argumento2, palabra);

        if (strtok(NULL, " \n") != NULL){
            return -1;
        }

        strcpy(orden, comando);
        return 0;
    }

    return -1;
}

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

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos)
{
    int i = 0;
    int j = 0;
    int numero_inodo = 0;
    int bloque = 0;

    for (i = 0; i < MAX_FICHEROS; i++){

        //Se obtiene el número de inodo de la entrada del directorio
        numero_inodo = directorio[i].dir_inodo;

        //Si el número de inodo es distinto de NULL_INODO, distinto de 2 (directorio) y menor que MAX_INODOS, se imprime la información del fichero
        if (numero_inodo != NULL_INODO && numero_inodo != 2 && numero_inodo < MAX_INODOS){

            //Se imprime el nombre del fichero, el tamaño del fichero y el número de inodo
            printf("%s\t %u\t %d\t", directorio[i].dir_nfich, inodos->blq_inodos[numero_inodo].size_fichero,numero_inodo);
            
            for (j = 0; j < MAX_NUMS_BLOQUE_INODO; j++){

                //Se obtiene el número de bloque del inodo
                bloque = inodos->blq_inodos[numero_inodo].i_nbloque[j];

                if (bloque != NULL_BLOQUE){

                    //Se imprime el número de bloque
                    printf("%d ", bloque);
                }
            }
        }
    }
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo)
{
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
        printf("Error: el fichero de origen no existe.\n");
        return -1;
    }
    
    //Se comprueba que no exista un fichero con el nombre nuevo
    if (BuscaFich(directorio, inodos, nombrenuevo) != -1){
        printf("Error: ya existe un fichero con ese nombre.\n");
        return -1;
    }

    strcpy(directorio[posicion].dir_nfich, nombrenuevo);

    return 0;
}