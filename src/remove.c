#include <string.h>
#include "remove.h"

extern BPB bpb;
extern unsigned int currentCluster;
extern char* fname;

void uppercase(char* str) {
  for (int i = 0; i < strlen(str); ++i) {
    str[i] = toupper(str[i]);
  }
}

SNDE find_entry(FILE* fp, char* filename, bool dir) {
	uppercase(filename);

	SNDE* entries = get_directory_entries(fp, currentCluster, count);
	
	char[13] name;

	for(int i = 0; i < count; ++i) {
		if(entries[i].DIR_Attr & ATTR_VOLUME_ID || entries[i].DIR_Attr & ATTR_LONG_NAME || !is_valid_entry(entries[i])) continue;
		if(!dir && entries[i].DIR_Attr & ATTR_DIRECTORY) continue;
		if(fix_short_name(entries[i].DIR_Name,name) && strcmp(filename, name) == 0) {
			SNDE res = entries[i];
			free(entries);
			return res;
		}
	}

	free(entries);
	return NULL;
}

// I think this works for singular files but chained files might break
void remove(char* filename) {
	FILE* fp = fopen(fname, RW);

	SNDE entry = find_entry(fp, filename, false);
	
	if(entry == NULL) printf("File not found: %s",filename);
	else {
		entry.DIR_Name[0] = 0xE5;
	}

	fclose(fp);
}

void removedir(char* dirname) {
	FILE* fp = fopen(fname, RW);
	unsigned int count;

	uppercase(dirname);

	unsigned int dir = find_directory(fp, currentCluster, dirname);

	SNDE* entries = get_directory_entries(fp, dir, count);

	for(int i = 0; i < count; ++i) {
		
	}

	
}

