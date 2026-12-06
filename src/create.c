#include "../include/create.h"
#include "../include/bpb.h"
#include "../include/fat32.h"
#include "../include/snde.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Gets the byte position of the data cluster corresponding to the fatEntNum.
*/
unsigned int dataClusPos(unsigned int fatEntNum) {
    return SecToBytes(FirstDataSec) + ((fatEntNum - 2) * BytesPerClus);
}

int dirEntIsEmpty(SNDE entry) {
    if ((entry.DIR_Name[0] == 0xE5) || (entry.DIR_Name[0] == 0x00))
        return 1;
    return 0;
}

// Grab the cluster from the file positon
unsigned int ftellCluster(FILE *fp) {
    return (ftell(fp) - SecToBytes(FirstDataSec)) / BytesPerClus + 2;
}

/* Moves the file pos to the next cluster.
 *
 * Assumes the entire cluster has been read, and the file position is on cluster
 * + 1. Does not use SEEK_CUR because internally, fseek only uses SEEK_SET or
 * SEEK_END.
 */
FILE *fpToNextClus(FILE *fp) {
    fseek(fp, dataClusPos(nextCluster(ftellCluster(fp) - 1)), SEEK_SET);
    return fp;
}

/* Returns a FILE* to the first empty directory entry in a given cluster.
 * Returns NULL if there are no empty entries.
 */
FILE *getEmptyDirEnt(unsigned int cluster) {
    FILE *fp = fopenAt(dataClusPos(cluster));

    // Iterate through clusters...
    forClusInFile(fp) {
        // Iterate through entries in the cluster...
        SNDE entry;
        for (int i = 0; i < (BytesPerClus / sizeof(SNDE)); i++) {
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
    unsigned int *fat =
        (unsigned int *)malloc(sizeof(unsigned int) * MaxValidClusInclRes);
    FILE *fp = fopenAt(SecToBytes(FirstFatSec));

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
    FILE *fp = fopenAt(fatEntPos(cluster));

    /* Set allocated FAT entry to FAT_EOF.
     * Must keep upper 4 bits as is ~ fat32spec 4.0 */
    unsigned int eof;
    fread(&eof, sizeof(unsigned int), 1, fp); // nab old value
    eof = (eof & hi4BitMask) |
        FAT_EOF; // only care about upper 4 bits from old value
    fseek(fp, -Fat32BytesPerEntry, SEEK_CUR); // reset pos
    fwrite(&eof, sizeof(unsigned int), 1, fp);
    /* Zero the newly allocated cluster ~ fat32spec 6.5 */
    fseek(fp, dataClusPos(cluster), SEEK_SET);
    unsigned char *zero = calloc(BytesPerClus, 1);
    fwrite(zero, BytesPerClus, 1, fp);
    free(zero);
    fclose(fp);
    return cluster;
}

/* Sets the given cluster's FAT entry to 0.
 * Does not do anything about potential orphans.
 */
void freeCluster(unsigned int cluster) {
    FILE *fp = fopenAt(fatEntPos(cluster));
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
    for (; nextCluster(lastFatEnt) < MaxValidClusInclRes;
            lastFatEnt = nextCluster(lastFatEnt)) {
    }
    FILE *fp = fopenAt(fatEntPos(lastFatEnt));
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
SNDE mkDirEnt(const char *dirname, unsigned int cluster, char mode) {
    SNDE entry = {0}; // zero initialize the struct

    entry.DIR_Attr = (mode == 'd' ? ATTR_DIRECTORY : ATTR_ARCHIVE);
    for (int i = 0; i < sizeof(entry.DIR_Name); i++)
        entry.DIR_Name[i] = dirname[i];
    // Root Clus Hi/Lo remain 0 ~ fat32spec 6.5
    if (cluster != bpb.BPB_RootClus) {
        entry.DIR_FstClusHI = cluster >> 16;
        entry.DIR_FstClusLO = cluster & 0xFFFF;
    }
    return entry;
}

/* Returns the cluster of the SNDE */
unsigned int sndeClus(SNDE entry) {
    return (((unsigned int)entry.DIR_FstClusHI) << 16) | (unsigned int) entry.DIR_FstClusLO;
}

/* Returns a file pointer to the SNDE entry matching the given name,
 * or NULL if the name was not found.
 * Excludes longName entries from the search
 */
FILE* getSNDEInDir(char name[DIR_MAX_NAME_SZ], unsigned int dirCluster) {
    FILE *fp = fopenAt(dataClusPos(dirCluster));
    SNDE entry;
    forClusInFile(fp) {
        for (int i = 0; i < SNDE_PER_CLUS; i++) {
            int equal = 1;
            fread(&entry, sizeof(SNDE), 1, fp);
            if (!(entry.DIR_Attr & ATTR_LONG_NAME)) {
                for (int j = 0; j < DIR_MAX_NAME_SZ; j++) {
                    if (name[j] != entry.DIR_Name[j]) {
                        equal = 0;
                        break;
                    }
                }
                if (equal) {
                    fseek(fp, -sizeof(SNDE), SEEK_CUR);
                    return fp;
                }
            }
        }
    }
    fclose(fp);
    return 0;
}

/* Returns a the cluster of an entry matching the given name,
 * or 0 if the name was not found.
 * Excludes longName entries from the search
 */
unsigned int getClusInDir(char name[DIR_MAX_NAME_SZ], unsigned int dirCluster) {
    FILE* fp = getSNDEInDir(name, dirCluster);
    if (fp == NULL)
        return 0;
    SNDE entry;
    fread(&entry, sizeof(SNDE), 1, fp);
    fclose(fp);
    return sndeClus(entry);
}

/* Converts user provided dir name into a fat32 legal name.
 * When illegal name given, returns NULL.
 * mode:
 * - 'e': print errors
 * - 'n': does not print errors
 *
 * FREE THE STRING WHEN DONE
 */
char *legalizeDirName(char *dirname, char mode) {
    /* Check name size
     * ternary checks against name size without a dot */
    if ((strchr(dirname, '.') == NULL ? strlen(dirname) : strlen(dirname) - 1) >
            DIR_MAX_NAME_SZ) {
        if (mode == 'e')
            printf("ERROR: Name too long\n");
        return NULL;
    }
    switch (strlen(dirname)) {
        case 0:
            if (mode == 'e')
                printf("Error: Empty File/Dir name\n");
            return NULL;
        case 1:
            if (dirname[0] == '.') {
                if (mode == 'e')
                    printf("Error: '.' is not a valid File/Dir name\n");
                return NULL;
            }
    }

    static const char *LEGAL_SPECIAL_CHARS = "$%'-_@~`!(){}^#&"; //~fat32spec 6.1
    char *newName = malloc(DIR_MAX_NAME_SZ);
    int len = 0;
    int foundDot = 0;
    for (int i = 0; i < strlen(dirname); i++) {
        char c = dirname[i];
        if (c == '.') {
            /* Only one dot allowed */
            if (len <= DIR_MAIN_NAME_SZ && !foundDot) {
                /* Set remaining non-extension chars to spaces */
                while (len < DIR_MAIN_NAME_SZ)
                    newName[len++] = SP;
                foundDot = 1;
                continue;
            } else {
                if (mode == 'e')
                    printf("Error: Illegal '.' in File/Dir name\n");
                free(newName);
                return NULL;
            }
        } else if (isdigit(c) || isalpha(c) || c > 127 ||
                strchr(LEGAL_SPECIAL_CHARS, c) != NULL) {
            if (islower(c)) // Only upperletters allowed ~ fat32spec 6.1
                newName[len++] = toupper(c);
            else
                newName[len++] = c;
        } else {
            if (mode == 'e')
                printf("Error: Illegal char '%c' in File/Dir name\n", c);
            free(newName);
            return NULL;
        }
    }
    /* Pad the rest of the name */
    while (len < DIR_MAX_NAME_SZ)
        newName[len++] = SP;


    return newName;
}

/* Backend of mkdir() and creat()
 * Returns the allocated cluster (or 0 if there was an error)
 */
unsigned int _mkFileOrDir(char *dirname, char mode) {
    /* Check name */
    dirname = legalizeDirName(dirname, 'e');
    if (dirname == NULL)
        return 0;
    /* Check for name collisions */
    FILE* fp = getSNDEInDir(dirname, currentCluster);
    if (fp != NULL) {
        printf("Error: File/Dir %s already exists\n", dirname);
        fclose(fp);
        free(dirname);
        return 0;
    }
    /* Find free cluster */
    unsigned int cluster = allocateCluster();
    if (cluster == 0) {
        printf("ERROR: No free clusters found\n");
        free(dirname);
        return 0;
    }
    /* Get empty entry from parent directory or grow it */
    fp = getEmptyDirEnt(currentCluster);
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

void mkdir(char *dirname) {
    unsigned int cluster = _mkFileOrDir(dirname, 'd');
    if (!cluster) {
        return;
    }
    /* Add "." & ".." dirs to new dir*/
    FILE *fp = fopenAt(dataClusPos(cluster));

    SNDE dot = mkDirEnt(DOT, cluster, 'd');
    fwrite(&dot, sizeof(SNDE), 1, fp);

    SNDE dotdot = mkDirEnt(DOTDOT, currentCluster, 'd');
    fwrite(&dotdot, sizeof(SNDE), 1, fp);

    fclose(fp);
}

void creat(char *fname) {
    unsigned int cluster = _mkFileOrDir(fname, 'f');
    if (!cluster) {
        return;
    }
}

void finfo(char *fname) {
    unsigned int cluster = getClusInDir(legalizeDirName(fname, 'e'), currentCluster);
    if (cluster == 0) {
        printf("ERROR: File/dir not found\n");
        return;
    }
    printf("\ncluster: %d\n", cluster);
    printf("datapos: %d\n", dataClusPos(cluster));
    printf("fatpos: %d\n", fatEntPos(cluster));
    printf("allctd: %d\n", clusLen(cluster));
}

unsigned int clusLen(unsigned int cluster) {
    FILE* fp = fopenAt(dataClusPos(cluster));
    unsigned int size = 0;
    forClusInFile(fp) {
        fseek(fp, BytesPerClus, SEEK_CUR); // places the cursor where fpToNextClus expects
        size++;
    }
    fclose(fp);
    return size;
}
