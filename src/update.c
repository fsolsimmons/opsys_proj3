#include "../include/update.h"
#include "../include/create.h"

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

}
