#pragma once
//
// Created by msimmons on 12/4/26.
//
#include "../include/bpb.h"
#include "../include/snde.h"
#include "fat32.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define r 0
#define w 1
#define rw 2

extern char *path;
extern char *fname;

typedef struct {
    bool valid;
    SNDE entry;
    //position 0 of the file, kept for lseek
    unsigned int start_pos;
    FILE* o_fp;
    unsigned int index;  //index in open file table
    char *name; //filename
    int mode;   //r, w, rw/wr
    unsigned int offset; //current offset
    char *path; //absolute path
} OPEN_FILE;

extern OPEN_FILE open_file_table[10];

void open(char *filename, char* mode);

void close(char *filename);

void lsof();

void size(char* filename);

void lseek(char* filename, unsigned long offset);

void read(char* filename, unsigned long size);