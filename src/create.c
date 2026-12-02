#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include "../include/bpb.h"
#include "../include/snde.h"

// upper 4 bits of FAT entry are reserved and need to be masked out
#define hi4BitMask 0xF0000000
#define EOF 0xFFFFFFF

extern char* fname;

// Opens the file (with mode r+) at pos and returns the FILE*.
FILE* fopenAt(long pos) {
    FILE* fp = fopen(fname, "r+");
    fseek(fp, pos, SEEK_SET);
    return fp;
}

/* Gets the byte position of the fatEntNum fat entry
 */
unsigned int fatEntPos(unsigned int fatEntNum) {
    return SecToBytes(FirstFatSec) + (fatEntNum* Fat32BytesPerEntry);
}

/* Gets the byte position of the data cluster corresponding to the fatEntNum.
 */
unsigned int dataClusPos(unsigned int fatEntNum) {
    return SecToBytes(FirstDataSec) + ((fatEntNum-2)*BytesPerClus);
}

/* Gets the next cluster number from the FAT.
 * Clusters 0~1 are the reserved clusters.
 */
unsigned int nextCluster(unsigned int cluster) {
    unsigned int nextClus;
    FILE* fp = fopenAt(fatEntPos(cluster));
    fread(&nextClus, sizeof(unsigned int), 1, fp);
    fclose(fp);
    return nextClus;
}

int dirEntIsEmpty(SNDE entry){
    if( (entry.DIR_Name[0] == 0xE5) || (entry.DIR_Name[0] == 0x00) )
        return 1;
    return 0;
}

// Grab the cluster from the file positon
long ftellCluster(FILE* fp) {
    return (ftell(fp)-SecToBytes(FirstDataSec))/BytesPerClus + 2;
}

// Moves the file pos to the next cluster.
// Assumes the entire cluster has been read, and the file position is on cluster + 1.
FILE* fpToNextClus(FILE* fp) {
    long cluster = ftellCluster(fp) - 1;
    fseek(fp, dataClusPos(nextCluster(cluster)) - dataClusPos(cluster + 1), SEEK_CUR);
    return fp;
}

// Iterates through clusters in a file/directory
#define forClusInFile(fp) for(; ftellCluster(fp) < MaxValidClusInclRes; fpToNextClus(fp))

/* Returns a FILE* to the first empty directory entry in a given cluster.
 * Returns NULL if there are no empty entries.
 */
FILE* getEmptyDirEnt(unsigned int cluster) {
    FILE* fp = fopenAt(dataClusPos(cluster));

    // Iterate through clusters...
    forClusInFile(fp) {
        // Iterate through entries in the cluster...
        SNDE entry;
        for (int i = 0; i < ( BytesPerClus / sizeof(SNDE) ); i++) {
            fread(&entry, sizeof(SNDE), 1, fp);
            if (dirEntIsEmpty(entry)) {
                // Set file position back to start of entry
                fseek(fp, -sizeof(SNDE), SEEK_CUR);
                return fp;
            }
        }
    }

    if (fp != NULL)
        fclose(fp);
    return NULL;
}

/* Returns the cluster number of the first empty cluster,
 * returns 0 if an empty cluster was not found.
 */
unsigned int findEmptyClus() {
    // Allocate FAT table
    unsigned int* fat = (unsigned int*)malloc(sizeof(unsigned int)*MaxValidClusInclRes);
    FILE* fp = fopenAt(SecToBytes(FirstFatSec));
    // Read the fat
    fread(fat, sizeof(unsigned int), MaxValidClusInclRes, fp);
    unsigned int cluster = 0;
    for (int i = 2; i < MaxValidClusInclRes; i++) {
        if ((fat[i] & ~hi4BitMask) == 0) {
            cluster = i;
            break;
        }
    }
    fclose(fp);
    free(fat);
    return cluster;
}

/* Allocates a cluster, returns the clusterNum or 0 if allocation failed.
 */
unsigned int allocateCluster() {
    unsigned int cluster = findEmptyClus();
    if (cluster == 0)
        return cluster;
    FILE* fp = fopenAt(fatEntPos(cluster));

    unsigned int eof;
    fread(&eof, sizeof(unsigned int), 1, fp); // nab old value
    eof = (eof & hi4BitMask) | EOF; // only care about upper 4 bits
    fseek(fp, -Fat32BytesPerEntry, SEEK_CUR); // reset pos
    //TODO fwrite(&eof, sizeof(unsigned int), 1, fp);
    fseek(fp, dataClusPos(cluster), SEEK_SET);

    // Zero the newly allocated cluster
    unsigned char zero = 0x00;
    //TODO fwrite(&zero, sizeof(char), BytesPerClus, fp);
    fclose(fp);
    return cluster;
}

/* Constructs an SNDE for a directory entry.
 */
SNDE mkDirEnt(char* dirname, unsigned int cluster) {
    SNDE entry = {0}; // zero initialize the struct
    entry.DIR_Attr = ATTR_DIRECTORY;
}

/* Converts user provided dir name into a fat32 legal name.
 * Prints errors when illegal names given.
 *
 * FREE THE STRING WHEN DONE
 */
char* legalizeDirName(char* dirname) {
    if ( (strchr(dirname, '.') == NULL ? strlen(dirname):strlen(dirname)-1) > 11 ) {
        printf("ERROR: Name too long");
        return NULL;
    }
    static const char* LEGAL_SPECIAL_CHARS = "$%'-_@~`!(){}^#&";
    char* newName = malloc(11);
    int len = 0;
    int foundPeriod = 0;
    for (int i = 0; i < strlen(dirname); i++) {
        char c = dirname [i];
        if (c == '.') {
            if (len < 9 && !foundPeriod) {
                while(len < 8 )
                    newName[len++] = 0x20;
                foundPeriod = 1;
                continue;
            } else {
                printf("Error: Illegal '.' in File/Dir name\n");
                return NULL;
            }
        } else if (isdigit(c) || isupper(c) || c > 127)
            newName[len++] = c;
        else if (islower(c))
            newName[len++] = toupper(c);
        else {
            printf("Error: Illegal char '%c' in File/Dir name\n", c);
            return NULL;
        }
    }
    while (len < 11)
        newName[len++] = 0x20; 
    int empty = 1;
    for(int i=0;i<11;i++) {
        if (newName[i]!=0x20)
            empty = 0;
    }
    if (empty) {
        printf("Error: Empty File/Dir name\n");
        return NULL;
    }
    return newName;
}

void mkdir(char* dirname) {
    dirname = legalizeDirName(dirname);
    if (dirname == NULL)
        return;
    unsigned int cluster = allocateCluster();
    if (cluster == 0) {
        printf("ERROR: No free clusters found");
        return;
    }
}

void creat(char* fname) {
}
