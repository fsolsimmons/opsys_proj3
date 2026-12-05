#include "../include/create.h"
#include "../include/fat32.h"
#define BYTES 16

void printC(char bytes[BYTES]) {
    for(int i=0;i<BYTES;i++) {
        char c = bytes[i];
        /* Make format chars into '.' */
        if (c < 40)
            c = '.';
        printf("%c", c);
    }
}

void printX(char bytes[BYTES]) {
    for(int i=0;i<BYTES;i++)
        printf("%02hhx  ", (unsigned char)bytes[i]);
}

/* Outputs the content of a file in HEX along with its ASCII representation */
void dump(char* target) {
    /* Make name compatible with SNDE */
    char* name = legalizeDirName(target, 'e');
    if (name == NULL) { return; }
    /* Check for name in dir */
    unsigned int cluster = getClusInDir(name, currentCluster);
    if (cluster == 0) {
        free(name);
        printf("ERROR: file/dir not found\n");
        return;
    }
    /* Dump every cluster */
    char bytes[BYTES];
    FILE* fp = fopenAt(dataClusPos(cluster));
    forClusInFile(fp) {
        for(int i = 0; i<(BytesPerClus/BYTES); i++) {
            fread(&bytes, BYTES, 1, fp);
            printX(bytes);
            printf("  ");
            printC(bytes);
            printf("\n");
        }
    }
    free(fp);
    free(name);
}
