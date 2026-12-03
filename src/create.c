#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include "../include/bpb.h"
#include "../include/snde.h"

// upper 4 bits of FAT entry are reserved and need to be masked out
#define hi4BitMask 0xF0000000
#define FAT_EOF 0xFFFFFFF
#define SP 0x20 // Space
static const char DOT[DIR_MAX_NAME_SZ] = {".          "};
static const char DOTDOT[DIR_MAX_NAME_SZ] = {"..         "};

extern char* fname;
extern unsigned int currentCluster;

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
unsigned int ftellCluster(FILE* fp) {
    return (ftell(fp)-SecToBytes(FirstDataSec))/BytesPerClus + 2;
}

/* Moves the file pos to the next cluster.
 *
 * Assumes the entire cluster has been read, and the file position is on cluster + 1.
 * Does not use SEEK_CUR because internally, fseek only uses SEEK_SET or SEEK_END.
 */
FILE* fpToNextClus(FILE* fp) {
    fseek(fp, dataClusPos(nextCluster(ftellCluster(fp)-1)), SEEK_SET);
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

/* Returns the cluster number of the first free cluster,
 * returns 0 if an empty cluster was not found.
 */
unsigned int findFreeClus() {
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

/* Allocates a cluster, returns the clusterNum (or 0 if allocation failed).
 *
 * The FAT entry is set to FAT_EOF
 */
unsigned int allocateCluster() {
    unsigned int cluster = findFreeClus();
    if (cluster == 0)
        return cluster;
    FILE* fp = fopenAt(fatEntPos(cluster));

    /* Set allocated FAT entry to FAT_EOF.
     * Must keep upper 4 bits as is ~ fat32spec 4.0 */
    unsigned int eof;
    fread(&eof, sizeof(unsigned int), 1, fp); // nab old value
    eof = (eof & hi4BitMask) | FAT_EOF;       // only care about upper 4 bits from old value
    fseek(fp, -Fat32BytesPerEntry, SEEK_CUR); // reset pos
    fwrite(&eof, sizeof(unsigned int), 1, fp);
    /* Zero the newly allocated cluster ~ fat32spec 6.5 */
    fseek(fp, dataClusPos(cluster), SEEK_SET);
    unsigned char* zero = calloc(BytesPerClus, 1);
    fwrite(zero, BytesPerClus, 1, fp);
    free(zero);
    fclose(fp);
    return cluster;
}

/* Sets the given cluster's FAT entry to 0.
 * Does not do anything about potential orphans.
 */
void freeCluster(unsigned int cluster) {
    FILE* fp = fopenAt(fatEntPos(cluster));
    unsigned int oldClus;
    fread(&oldClus, sizeof(unsigned int), 1, fp);
    oldClus = oldClus & hi4BitMask;          // zero old cluster
    fseek(fp, fatEntPos(cluster), SEEK_SET); // reset pos
    fwrite(&oldClus, sizeof(unsigned int), 1, fp);
    fclose(fp);
}

/* Grows a file/directory at a given cluster
 * - returns 0 when allocation fails
 */
unsigned int fgrow(unsigned int cluster) {
    unsigned int newCluster = allocateCluster();
    if (newCluster == 0) {
        printf("ERROR: No free clusters found\n");
        return newCluster;
    }
    unsigned int lastFatEnt = cluster;
    for (; nextCluster(lastFatEnt) < MaxValidClusInclRes; lastFatEnt = nextCluster(lastFatEnt)) {}
    FILE* fp = fopenAt(fatEntPos(lastFatEnt));
    fwrite(&newCluster, sizeof(unsigned int), 1, fp);
    fclose(fp);
    return newCluster;
}

/* Constructs an SNDE.
 * cluster:
 * - the cluster allocated to the entry
 * mode:
 * - 'd' for directory
 * - 'f' for file
 */
SNDE mkDirEnt(const char* dirname, unsigned int cluster, char mode) {
    SNDE entry = {0}; // zero initialize the struct

    entry.DIR_Attr = (mode == 'd'?ATTR_DIRECTORY:ATTR_ARCHIVE);
    for (int i=0;i<sizeof(entry.DIR_Name);i++)
        entry.DIR_Name[i] = dirname[i];
    // Root Clus Hi/Lo remain 0 ~ fat32spec 6.5
    if (cluster != bpb.BPB_RootClus) {
        entry.DIR_FstClusHI = cluster >> 16;
        entry.DIR_FstClusLO = cluster & 0xFFFF;
    }
    return entry;
}

/* Returns 0 if the given name does not exist in the directory
 * Excludes longName entries from the search
 */
int nameExistsInDir(char name[DIR_MAX_NAME_SZ], unsigned int dirCluster) {
    FILE* fp = fopenAt(dataClusPos(dirCluster));
    SNDE entry;
    forClusInFile(fp) {
        for (int i = 0; i < SNDE_PER_CLUS; i++) {
            int equal = 1;
            fread(&entry, sizeof(SNDE), 1, fp);
            if(!(entry.DIR_Attr & ATTR_LONG_NAME)) {
                for (int j = 0; j < DIR_MAX_NAME_SZ; j++) {
                    if (name[j] != entry.DIR_Name[j]) {
                        equal = 0;
                        break;
                    }
                }
                if(equal) {
                    fclose(fp);
                    return 1;
                }
            }
        }
    }
    fclose(fp);
    return 0;
}

/* Converts user provided dir name into a fat32 legal name.
 * Prints errors when illegal names given, and returns NULL.
 *
 * Also checks current cluster for name collisions
 *
 * FREE THE STRING WHEN DONE
 */
char* legalizeDirName(char* dirname) {
    /* Check name size
     * ternary checks against name size without a dot */
    if ( (strchr(dirname, '.') == NULL ? strlen(dirname):strlen(dirname)-1) > DIR_MAX_NAME_SZ) {
        printf("ERROR: Name too long\n");
        return NULL;
    }
    switch (strlen(dirname)) {
        case 0:
            printf("Error: Empty File/Dir name\n");
            return NULL;
        case 1:
            if (dirname[0] == '.') {
                printf("Error: '.' is not a valid File/Dir name\n");
                return NULL;
            }
    }

    static const char* LEGAL_SPECIAL_CHARS = "$%'-_@~`!(){}^#&"; //~fat32spec 6.1
    char* newName = malloc(DIR_MAX_NAME_SZ);
    int len = 0;
    int foundDot = 0;
    for (int i = 0; i < strlen(dirname); i++) {
        char c = dirname [i];
        if (c == '.') {
            /* Only one dot allowed */
            if (len <= DIR_MAIN_NAME_SZ && !foundDot) {
                /* Set remaining non-extension chars to spaces */
                while(len < DIR_MAIN_NAME_SZ)
                    newName[len++] = SP;
                foundDot = 1;
                continue;
            } else {
                printf("Error: Illegal '.' in File/Dir name\n");
                free(newName);
                return NULL;
            }
        } else if 
            (isdigit(c) ||
             isalpha(c) ||
             c > 127 ||
             strchr(LEGAL_SPECIAL_CHARS, c) != NULL ) {
                if (islower(c)) // Only upperletters allowed ~ fat32spec 6.1
                    newName[len++] = toupper(c);
                else
                    newName[len++] = c;
        }
        else {
            printf("Error: Illegal char '%c' in File/Dir name\n", c);
            free(newName);
            return NULL;
        }
    }
    /* Pad the rest of the name */
    while (len < DIR_MAX_NAME_SZ)
        newName[len++] = SP; 

    /* Check for name collisions */
    if (nameExistsInDir(newName, currentCluster)) {
        printf("Error: File/Dir %s already exists\n", dirname);
        free(newName);
        return NULL;
    }

    return newName;
}

/* Backend of mkdir() and creat()
 * Returns the allocated cluster (or 0 if there was an error)
 */
unsigned int _mkFileOrDir(char* dirname, char mode) {
    /* Check name */
    dirname = legalizeDirName(dirname);
    if (dirname == NULL)
        return 0;
    /* Find free cluster */
    unsigned int cluster = allocateCluster();
    if (cluster == 0) {
        printf("ERROR: No free clusters found\n");
        free(dirname);
        return 0;
    }
    /* Get empty entry from parent directory or grow it */
    FILE* fp = getEmptyDirEnt(currentCluster);
    if (fp == NULL) {
        unsigned int growClus = fgrow(currentCluster);
        fp = getEmptyDirEnt(currentCluster);
        if (fp == NULL) {
            printf("ERROR: Not enough free clusters found\n");
            freeCluster(growClus);
            free(dirname);
            return 0;
        }
    }
    /* Update parent entry */
    SNDE entry = mkDirEnt(dirname, cluster, mode);
    fwrite(&entry, sizeof(SNDE), 1, fp);
    fclose(fp);
    free(dirname);
    return cluster;
}

void mkdir(char* dirname) {
    unsigned int cluster = _mkFileOrDir(dirname, 'd');
    if (!cluster) { return; }
    /* Add "." & ".." dirs to new dir*/
    FILE* fp = fopenAt(dataClusPos(cluster));

    SNDE dot = mkDirEnt(DOT, cluster, 'd');
    fwrite(&dot, sizeof(SNDE), 1, fp);

    SNDE dotdot = mkDirEnt(DOTDOT, currentCluster, 'd');
    fwrite(&dotdot, sizeof(SNDE), 1, fp);

    fclose(fp);
}

void creat(char* fname) {
    unsigned int cluster = _mkFileOrDir(fname, 'f');
    if (!cluster) { return; }
}
