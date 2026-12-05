#include "../include/update.h"
#include "../include/create.h"
#include "../include/read.h"
#include <string.h>

bool find_file_or_directory(FILE* fp, char* name, SNDE* result, unsigned int *offset) {
    if(find_entry(fp, name, false, result, offset)) {
        return true;
    }
    if(find_entry(fp,name,true,result,offset)) {
        return true;
    }
    return false;
}

// move directory/file to new directory/file
void mv(char* source, char* dest) {
    FILE* fp = fopen(fname, RW);

    if(fp == NULL) {
        printf("Error opening iso file");
        return;
    }

    SNDE result; // source short name file directory
    SNDE result_dest; // destination short name file directory
    unsigned int offset; // offset in file for source
    unsigned int offset_dest; // offset in file for dest

    if(find_file_or_directory(fp, source, &result, &offset)) {
        if(find_file_or_directory(fp, dest, &result_dest, &offset_dest)) {
            
        } else {
            printf("Destination File/Directory Non-Existant");
        }
    } else {
        printf("Source File/Directory Non-Existant");
    }

    fclose(fp);
}

void write(char* source, char* data) {
    FILE *fp = fopen(fname, RW);
    SNDE entry;
    unsigned int entry_offset;
    bool found = find_entry(fp, source, true, &entry, &entry_offset);
    if (!found) {
        printf("File %s not found\n", source);
        fclose(fp);
        return;
    }
    if (entry.DIR_Attr == ATTR_DIRECTORY) {
        printf("File %s is a directory\n", source);
        fclose(fp);
        return;
    }
    int target = -1;
    for (int i = 0; i < 10; ++i) {
        if (strcmp(source, open_file_table[i].name) == 0 &&
            strcmp(path, open_file_table[i].path) == 0) {
            target = i;
            }
    }
    if (target == -1) {
        printf("File %s not opened in current directory.\n", source);
        fclose(fp);
        return;
    }
    if (open_file_table[target].mode != w || open_file_table[target].mode != rw) {
        printf("File %s is not opened in write mode.", source);
        fclose(fp);
        return;
    }
    fclose(fp);

    char DATA[strlen(data)-2] = strncpy();

    unsigned int remainder = BytesPerClus - (open_file_table[target].offset % BytesPerClus);




}
