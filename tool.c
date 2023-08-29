#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include "include/tool.h"

#define SWAP_32(x) ((((x)&0xff000000)>>24)|(((x)&0x00ff0000)>> 8)| \
                    (((x)&0x0000ff00)<< 8)|(((x)&0x000000ff)<<24))

					
void current_date_time(char *timestamp) 
{
    time_t     now = time(0);
    struct tm  tstruct;
    char       buf[80];
    tstruct = *localtime(&now);

    strftime(buf, sizeof(buf), "%Y-%m-%d.%X\t", &tstruct);
    sprintf(timestamp, buf);
}

int perr(FILE *log, char const *format, ...)
{
    va_list args;
    int r;
	char get_time[80];
	
	current_date_time(get_time);
    va_start (args, format);

#ifdef PRINT_LOG
	if(log != NULL){
		fprintf(log, get_time);
		vfprintf(log, format, args);
	}else 
#endif /* PRINT_LOG */
	{
		printf("%s, %s. log file is null\n", __FILE__, __FUNCTION__);
	}
	// print string to stderr
    r = vfprintf(stderr, format, args);
    va_end(args);

    return r;
}


void display_buffer_hex(unsigned char *buffer, unsigned size)
{
    unsigned i, j, k;

    for (i=0; i<size; i+=16) {
        printf("\n  %08x  ", i);
        for(j=0,k=0; k<16; j++,k++) {
            if (i+j < size) {
                printf("%02x", buffer[i+j]);
            } else {
                printf("  ");
            }
            printf(" ");
        }
        printf(" ");
        for(j=0,k=0; k<16; j++,k++) {
            if (i+j < size) {
                if ((buffer[i+j] < 32) || (buffer[i+j] > 126)) {
                    printf(".");
                } else {
                    printf("%c", buffer[i+j]);
                }
            }
        }
    }
    printf("\n" );
}

void EndianLittleBig(unsigned int* buf, unsigned int size)
{
    int i;

    for(i=0; i<size/sizeof(unsigned int); i++){
        buf[i]=SWAP_32(buf[i]);
    }
}

int endian_big_to_little(unsigned char* buf)
{
	return (((int) buf[0] << 24) | ((int) buf[1] << 16) | 
			((int) buf[2] << 8) | ((int) buf[3]) << 0);
}

