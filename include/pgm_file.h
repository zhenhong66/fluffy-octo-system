#ifndef PGM_FILE_H
#define PGM_FILE_H

/**
* PGM file struct
*/

typedef struct _PGM_File
{
	unsigned char magic_num[2];
	int width;
	int height;
	int max_value;
	unsigned char *raw_data;
} PGM_File;

#ifdef __cplusplus
extern "C" {
#endif

void read_pgm(FILE *pgm_img, PGM_File *_pgm_file);
void wirte_pgm(FILE *pgm_img, PGM_File *_pgm_file);

#ifdef __cplusplus
}
#endif

#endif /* PGM_FILE_H */