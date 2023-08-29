#ifndef TOOL_H
#define TOOL_H

// #ifdef __cplusplus
// extern "C" {
// #endif

void current_date_time(char *timestamp);
int perr(FILE *log, char const *format, ...);
void display_buffer_hex(unsigned char *buffer, unsigned size);
void EndianLittleBig(unsigned int*, unsigned int);
int endian_big_to_little(unsigned char* buf);

// #ifdef __cplusplus
// }
// #endif
	
#endif /* TOOL_H */