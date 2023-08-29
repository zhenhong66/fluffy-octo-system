#ifndef __RENDER_SCRIPT_H__ 
#define __RENDER_SCRIPT_H__

#define MAX_PATH 256

#ifdef __cplusplus
extern "C" {
#endif

char *render_ACeP(char *img, char *lot_code, char *render_path, char *output_path);
char *str_concat(char const *format, ...);

#ifdef __cplusplus
	}
#endif

#endif /* __RENDER_SCRIPT_H__ */