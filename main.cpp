#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sstream>
#include <sys/time.h>
#include "include/epd_device.h"
#include "include/T1000_mailbox_command.h"
#include "include/usb_controller.h"
#include "include/pgm_file.h"
#include "include/ezxml.h"
#include "include/render_script.h"

using namespace std;

struct dpy_imgs_info_signage{
    const char *epd_name;
    char *img_path;
    char *img_name;
    int dwell_time;
    int vcom;
    int en_set_temp;
    int temperature;
    int waveform_mode;
    int en_slide_show;
    int enable_cfa;
    int enable_mirror;
    int enable_flip;
    int enable_rotate;
    int enable_flip_42;

};

struct dpy_imgs_info_signage parsing_xml_file_signage(char *xml_file);
int epd_display_signage(char *bmp_file_name, epd_device *T1000, int ACeP_wf_mode);
int epd_display_signage_Partial(char *bmp_file_name, epd_device *T1000, int ACeP_wf_mode);
int wait_dpy_ready(epd_device *T1000);
void slide_show_signage(epd_device *T1000, char *xml_file, struct dpy_imgs_info_signage imgs_info_signage);
void unit_cmd_test(epd_device *T1000);


void dpy_Eink_logo(epd_device *T1000);
void read_file(char *WBF, uint8_t **read_buf, int *size_ptr);
int Upgrade_Firmware(epd_device *T1000, char *firmware);
int Upgrade_WBF(epd_device *T1000, char *WBF);
char *remove_deputy_file_name(char *img);
void usage(char *program_name);


struct device_info dev_info;
int en_cfa, en_flip,en_flip_42,en_rotate,en_mirror;
void epd_dpy_signage(char *img,epd_device *T1000);
int main(int argc, char *argv[])
{
	struct dpy_imgs_info_signage imgs_info_signage;
	epd_device *T1000;
	int num_epd_devs = 0;
	int vcom = 0;
	int set_temp = 0;
	int set_wf_mode = 2;
	int func_sel = 0;
	int en_dpy_init_flag = 1;
	char keyboard_in[256] = {0};
	char *slide_xml = NULL;
	//struct device_info dev_info;
	int ret;
	struct ret_temp temp;
	printf("usb_init\n");
	num_epd_devs = usb_init();
	printf("epd_devs = %d\n", num_epd_devs);
	T1000 = new epd_device(num_epd_devs - 1);	
        T1000->mailbox_get_dev_info(&dev_info);
	while ((ret = getopt(argc, argv, "s:cmFfrli:t:w:d:e:v:h")) >= 0) {
		switch (ret) {
			case 's':
				slide_xml = optarg;
				if (slide_xml != NULL){
					printf("Auto Run slide show(%s) when system boot.\n", slide_xml);
					//imgs_info = parsing_xml_file(slide_xml);
					//slide_show(T1000, slide_xml, imgs_info);
					imgs_info_signage= parsing_xml_file_signage(slide_xml);
					slide_show_signage(T1000, slide_xml, imgs_info_signage);
				} else {
					printf("slide show xml is null\n");
				}
				break;
			case'c':
				en_cfa=1;
				printf("enable cfa\n");	
			break;	
			case'm':
				en_mirror=1;
				printf("enable mirror function\n");	
			break;	
			case'F':
				en_flip=1;
				printf("enable whole image flip\n");	
			break;
			case'f':
				en_flip_42=1;
				printf("enable 42 left panel flip\n");	
			break;
			case'r':
				en_rotate=1;
				printf("enable counter clockwise 90 degrees rotate\n");	
			break;
			#if 0
			case 'l':
				printf("-l Display E-Ink logo without display white before display logo.\n");
				dpy_Eink_logo(T1000);
				exit(EXIT_SUCCESS);
				break;
			#endif	
			case 't':
				set_temp = atoi(optarg);
				printf("-t Set Temperature %d to flash\n", set_temp);
				temp = T1000->mailbox_force_set_temperature(1, set_temp);
				break;
			case 'w':
				set_wf_mode = atoi(optarg);
				printf("-w Set Waveform mode = %d \n", set_wf_mode);
				break;
			case 'd':
				printf("-d Display %s\n", optarg);
				//epd_dpy_signage(optarg, T1000);
				epd_display_signage(optarg, T1000, set_wf_mode);
				exit(EXIT_SUCCESS);
				break;
				
			case 'e':
				printf("-e Display %s\n", optarg);
				//epd_dpy_signage(optarg, T1000);
				epd_display_signage_Partial(optarg, T1000, set_wf_mode);
				exit(EXIT_SUCCESS);
				break;	
				
			#if 0	
			case 'i':
				en_dpy_init_flag = atoi(optarg);
				printf("-i en_dpy_init_flag %d\n", en_dpy_init_flag);
				break;
			#endif	
			case 'v':
				vcom = atoi(optarg);
				printf("-v VCOM %d to flash\n", vcom);
				T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, vcom, 2);
				break;
				
			case 'h':
				usage(argv[0]);
				exit(EXIT_SUCCESS);
				break;

			default:
				usage(argv[0]);
				break;
		}
	}
	
	//while (1){
	do{

		printf("\nSignage Function Menu:\n");
		printf("\t--> 0. 31.2 Signage Display (Input 24 bit .bmp image)\n");
		printf("\t--> 1. 42 Signage Display (Input 24 bit .bmp image)\n");
		/*
		printf("\t--> 2. 31.2 Signage Display by User set temperature(Input 24 bit .bmp image)\n");
		printf("\t--> 3. 42 Signage Display by User set temperature(Input 24 bit .bmp image)\n");
		*/
		printf("\t--> 2. Unit command test \n");
		printf("\t--> 3. Slide Show \n");
		printf("\t--> 4. Exit Program \n");
		scanf("%d", &func_sel);
		
		switch(func_sel){
			case 0:
			
				printf("Input image : ");
				scanf("%s", keyboard_in);
					// T1000 set VCOM
				printf("Insert VCOM (mV, ex : -3V => input 3000)");
				scanf("%d", &vcom);
				T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, vcom, 2);
				//printf("Enable(1) or Disalbe(0) display init mode before display\n");
				//scanf("%d", &en_dpy_init_flag);
				printf("Enable(1) or Disable(0) CFA Fucntion?\n");
				scanf("%d", &en_cfa);
				printf("Enable(1) or Disable(0) Couter clockwise 90 degrees?\n");
				scanf("%d", &en_rotate);
				printf("Enable(1) or Disable(0) x direction flip?\n");
				scanf("%d", &en_mirror);
				printf("Enable(1) or Disable(0) y direction flip?\n");
				scanf("%d", &en_flip);
				printf("Display Image %s\n", keyboard_in);
				temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);
	                        printf("\nRead real temperature = %d\n", temp.real_temp);
				epd_dpy_signage(keyboard_in, T1000);
				//ACeP_display(T1000, keyboard_in, en_dpy_init_flag);
				break;
			case 1:
			
				printf("Input image : ");
				scanf("%s", keyboard_in);
					// T1000 set VCOM
				printf("Insert VCOM (mV, ex : -3V => input 3000)");
				scanf("%d", &vcom);
				T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, vcom, 2);
				//printf("Enable(1) or Disalbe(0) display init mode before display\n");
				//scanf("%d", &en_dpy_init_flag);
				printf("Enable(1) or Disalbe(0) 42 left panel flip?\n");
				scanf("%d", &en_flip_42);
				printf("Display Image %s\n", keyboard_in);
				temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);
	                        printf("\nRead real temperature = %d\n", temp.real_temp);
				epd_dpy_signage(keyboard_in, T1000);
				//ACeP_display(T1000, keyboard_in, en_dpy_init_flag);
				break;	
			/*
			case 2:
			
				printf("Input image : ");
				scanf("%s", keyboard_in);
				
				// T1000 set VCOM
				printf("Insert VCOM (mV, ex : -3V => input 3000)");
				scanf("%d", &vcom);
				T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, vcom, 2);
				//printf("Enable(1) or Disalbe(0) display init mode before display\n");
				//scanf("%d", &en_dpy_init_flag);
				//ACeP_display_by_user_set_temp(T1000, keyboard_in, en_dpy_init_flag);
				printf("Enable(1) or Disable(0) CFA Fucntion?\n");
				scanf("%d", &en_cfa);
				printf("Enable(1) or Disable(0) Couter clockwise 90 degrees?\n");
				scanf("%d", &en_rotate);
				printf("Enable(1) or Disable(0) x direction flip?\n");
				scanf("%d", &en_mirror);
				printf("Enable(1) or Disable(0) y direction flip?\n");
				scanf("%d", &en_flip);
				printf("Display Image %s\n", keyboard_in);
				temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);
	                        printf("\nRead set temperature = %d\n", temp.set_temp);
				epd_dpy_signage(keyboard_in, T1000);
				break;
			case 3:
			
				printf("Input image : ");
				scanf("%s", keyboard_in);
				
				// T1000 set VCOM
				printf("Insert VCOM (mV, ex : -3V => input 3000)");
				scanf("%d", &vcom);
				T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, vcom, 2);
				//printf("Enable(1) or Disalbe(0) display init mode before display\n");
				//scanf("%d", &en_dpy_init_flag);
				//ACeP_display_by_user_set_temp(T1000, keyboard_in, en_dpy_init_flag);
				printf("Enable(1) or Disalbe(0) 42 left panel flip?\n");
				scanf("%d", &en_flip_42);
				printf("Display Image %s\n", keyboard_in);
				temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);
	                        printf("\nRead set temperature = %d\n", temp.set_temp);
				epd_dpy_signage(keyboard_in, T1000);
				break;
			*/	
			case 2:
			
				unit_cmd_test(T1000);
				break;
				
			case 3:
			
				printf("Input slide show xml file : ");
				scanf("%s", keyboard_in);
				
				if(keyboard_in != NULL){
					imgs_info_signage= parsing_xml_file_signage(keyboard_in);
					slide_show_signage(T1000, keyboard_in, imgs_info_signage);	
				}else {
					printf("Input file is null\n");
					return 0;
				}
				break;
			case 4:	
				printf("Exit Program\n");
				return -1;	
			default:
			
				printf("Select wrong test function\n");
				break;
		}
	
		}while(func_sel!=6);

   usb_close();
   printf("Done\n");
   
   return 0;
}


struct dpy_imgs_info_signage parsing_xml_file_signage(char *xml_file)
{
    ezxml_t f1 = ezxml_parse_file(xml_file);
    ezxml_t epd_tag, path_tag;

	struct dpy_imgs_info_signage imgs_info_signage;
	epd_tag = ezxml_child(f1, "epd");
	imgs_info_signage.epd_name = ezxml_attr(epd_tag, "name");
	path_tag = ezxml_child(epd_tag, "image_path");
	imgs_info_signage.img_path = path_tag->txt;
	
        imgs_info_signage.dwell_time = atoi(ezxml_child(epd_tag, "dwell_time")->txt);
	imgs_info_signage.vcom = atoi(ezxml_child(epd_tag, "vcom")->txt);
	imgs_info_signage.en_set_temp = atoi(ezxml_child(epd_tag, "en_set_temperature")->txt);
	imgs_info_signage.temperature = atoi(ezxml_child(epd_tag, "temperature")->txt);
	imgs_info_signage.waveform_mode = atoi(ezxml_child(epd_tag, "waveform_mode")->txt);
	imgs_info_signage.en_slide_show = atoi(ezxml_child(epd_tag, "en_slide_show")->txt);
	imgs_info_signage.enable_cfa= atoi(ezxml_child(epd_tag, "enable_cfa")->txt);
	imgs_info_signage.enable_mirror= atoi(ezxml_child(epd_tag, "enable_mirror")->txt);
	imgs_info_signage.enable_flip= atoi(ezxml_child(epd_tag, "enable_flip")->txt);
	imgs_info_signage.enable_rotate= atoi(ezxml_child(epd_tag, "enable_rotate")->txt);
	imgs_info_signage.enable_flip_42= atoi(ezxml_child(epd_tag, "enable_flip_42")->txt);

	if(imgs_info_signage.enable_cfa)
		en_cfa=1;
	else
		en_cfa=0;
	if(imgs_info_signage.enable_mirror)
		en_mirror=1;
	else
		en_mirror=0;
	if(imgs_info_signage.enable_flip)
		en_flip=1;
	else
		en_flip=0;
	if(imgs_info_signage.enable_rotate)
		en_rotate=1;
	else
		en_rotate=0;
	if(imgs_info_signage.enable_flip_42)
		en_flip_42=1;
	else
		en_flip_42=0;

    printf("epd name = %s\n", imgs_info_signage.epd_name);
    printf("image path = %s\n", imgs_info_signage.img_path);
    printf("dwell time = %d\n", imgs_info_signage.dwell_time);
    printf("VCOM       = %d\n", imgs_info_signage.vcom);
    printf("en set temp    = %d\n", imgs_info_signage.en_set_temp);
    printf("temperature    = %d\n", imgs_info_signage.temperature);
    printf("waveform_mode  = %d\n", imgs_info_signage.waveform_mode);
    printf("en slide show  = %d\n", imgs_info_signage.en_slide_show);
    printf("enable_cfa= %d\n", imgs_info_signage.enable_cfa);
    printf("enable_flip= %d\n", imgs_info_signage.enable_flip);
    printf("enable_rotate= %d\n", imgs_info_signage.enable_rotate);
    printf("enable_flip_42= %d\n", imgs_info_signage.enable_flip_42);
    ezxml_free(f1);
    return imgs_info_signage;
}

int epd_display_signage(char *bmp_file_name, epd_device *T1000, int ACeP_wf_mode)
{
	PGM_File *pgm_file;
	 FILE *fp = NULL;  
	 unsigned int ofst;
	   unsigned char *p_bmp8  = NULL; 
	   unsigned char r, g, b;
 	pgm_file = (PGM_File *)malloc(sizeof(PGM_File));
	FILE *read_pgmimg;
	read_pgmimg = fopen(bmp_file_name, "rb");
	int wf_s_mode = 0, wf_e_mode = 0;	// waveform start/end mode
	int width=dev_info.panel_width;
	int height=dev_info.panel_height;
	int i, j = 0; 
	unsigned short *CFA_565;
	unsigned char *Y8;
	unsigned char  Y8_value;
	/*
	if(read_pgmimg == NULL){
 		printf("pgm file is null\n");
 		return -1;
	}
	*/
	printf("Start reading image...: %s\n",bmp_file_name);
	//read_pgm(read_pgmimg, pgm_file);	
	  fp = fopen(bmp_file_name, "rb");
	    if (fp == NULL) {
			printf("fopen fp error:%s\n",bmp_file_name);
		     return 0;
		}
		 fseek(fp, 0x0A, SEEK_SET);
                 fread(&ofst, sizeof(unsigned int), 1, fp);
                // move offset to to get RGB raw data
                 fseek(fp, ofst, SEEK_SET);
	// printf("\nPower on...\n");
	// T1000->mailbox_pwr_ctrl(PWR_ON);
	 p_bmp8 = (unsigned char*)malloc((size_t)width * height * 3);
	  if (p_bmp8 == NULL) {printf("malloc() p_bmp8 error\n"); return 0;}
	    fread(p_bmp8, sizeof(unsigned char), (size_t)(long)width * height * 3, fp);
	    fclose(fp);	
	  if(en_cfa==1){
	  CFA_565= (unsigned short*)malloc((size_t)width * height * 2);
	  if (CFA_565 == NULL) {printf("malloc() CFA_565 error\n"); return 0;}
		   if (en_rotate){
		   	for(j=0; j !=width ; j++) {
                              for(i = 0; i != height; i++) {
                                r = *(p_bmp8 + 3 * (height * j + i) + 2);
                                g = *(p_bmp8 + 3 * (height * j + i) + 1);
                                b = *(p_bmp8 + 3 * (height * j + i) + 0);
                                 b =  (b >> 3) & 0x001f;
                                 g =  (g >> 2) & 0x003f;
                                 r =  (r >> 3) & 0x001f;
			
				if (en_flip)				 
				CFA_565[(width-1-j)+i*(width)]=(r<<11)|(g<<5)|b;
				else if (en_mirror)
				CFA_565[(j)+(height -1-i)*(width)]=(r<<11)|(g<<5)|b;	
				else
				CFA_565[(width-1-j)+(height -1-i)*(width)]=(r<<11)|(g<<5)|b;	
				}
                         }
		   }
		   else{
		  for(j=0; j != height; j++) {
                       for(i = 0; i != width; i++) {
                                r = *(p_bmp8 + 3 * (width * j + i) + 2);
                                g = *(p_bmp8 + 3 * (width * j + i) + 1);
                                b = *(p_bmp8 + 3 * (width * j + i) + 0);
                                 b =  (b >> 3) & 0x001f;
                                 g =  (g >> 2) & 0x003f;
                                 r =  (r >> 3) & 0x001f;
			
				if (en_flip)				 
				CFA_565[i+j*(width)]=(r<<11)|(g<<5)|b;
				else if (en_mirror)
				CFA_565[(width-1-i)+(height -1-j)*(width)]=(r<<11)|(g<<5)|b;		
				else
				CFA_565[i+(height -1-j)*(width)]=(r<<11)|(g<<5)|b;	
				}
                        }
		  }
		   printf("Write raw data to T-CON...\n");
	          T1000->fast_write_mem_cfa((char *)CFA_565, 0, 0,width,height,0);
      }
	 else{
	 		 printf("BW image...\n");
	 	  Y8= (unsigned char*)malloc((size_t)width * height );
		    if (Y8 == NULL) {printf("malloc() Y8 error\n"); return 0;}
	if(en_rotate){
		for(j=0; j !=width ; j++) {
                              for(i = 0; i != height; i++) {
                                r = *(p_bmp8 + 3 * (height * j + i) + 2);
                                g = *(p_bmp8 + 3 * (height * j + i) + 1);
                                b = *(p_bmp8 + 3 * (height * j + i) + 0);
				if (en_flip)				 
				Y8[(width-1-j)+i*(width)]=0.3*r + 0.587*g + 0.114*b;
				else if (en_mirror)
				Y8[(j)+(height -1-i)*(width)]=0.3*r + 0.587*g + 0.114*b;		
				else
				Y8[(width-1-j)+(height -1-i)*(width)]=0.3*r + 0.587*g + 0.114*b;	
				}
                         }
		}
	else{
	 	for(j=0; j != height; j++) {
                       for(i = 0; i != width; i++) {
                                r = *(p_bmp8 + 3 * (width * j + i) + 2);
                                g = *(p_bmp8 + 3 * (width * j + i) + 1);
                                b = *(p_bmp8 + 3 * (width * j + i) + 0);
   				if (en_flip)	{			 
				Y8[i+j*(width)]=0.3*r + 0.587*g + 0.114*b;
   					}
				else if (en_flip_42){
					 r = *(p_bmp8 + 3 * (width *(height -1-j) + i) + 2);
                                        g = *(p_bmp8 + 3 * (width *(height -1-j) + i) + 1);
                                        b = *(p_bmp8 + 3 * (width *(height -1-j)+ i) + 0);
					if (j>1079)
						Y8[i+(3240-1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;
					else
						 Y8[i+j*(width)]=0.3*r + 0.587*g + 0.114*b;
						// Y8[i+(height -1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;
					}
				else if (en_mirror)
				Y8[(width-1-i)+(height -1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;	
				else{
					Y8_value=(0.3*r + 0.587*g + 0.114*b);
				//Y8[i+(height -1-j)*(width)]=(0.3*r + 0.587*g + 0.114*b)&0xF0;	//->flip for 42",ok for 31.2
				     Y8[i+(height -1-j)*(width)]=Y8_value;
					}
	
				}
                        }
		}
	 	  T1000->fast_write_mem((char *)Y8, 0, 0,width,height);
	  	}
	 
	
	printf("Write raw data to T-CON done\n");
	 free(p_bmp8);

	//  free(CFA_565);
	
	printf("Update...\n");
	//for (int wf_mode = wf_s_mode; wf_mode <= wf_e_mode; wf_mode++){
		T1000->mailbox_dpy_area(0, 0, T1000->get_width(), T1000->get_height(), ACeP_wf_mode);
		// wait_dpy_ready(T1000);
	//}
	
	// printf("\nPower off...\n");
	// T1000->mailbox_pwr_ctrl(PWR_OFF);
	
	free(pgm_file);
	fclose(read_pgmimg);
	return 0;
}

int epd_display_signage_Partial(char *bmp_file_name, epd_device *T1000, int ACeP_wf_mode)
{
	PGM_File *pgm_file;
	 FILE *fp = NULL;  
	 unsigned int ofst;
	   unsigned char *p_bmp8  = NULL; 
	   unsigned char r, g, b;
 	pgm_file = (PGM_File *)malloc(sizeof(PGM_File));
	FILE *read_pgmimg;
	read_pgmimg = fopen(bmp_file_name, "rb");
	int wf_s_mode = 0, wf_e_mode = 0;	// waveform start/end mode
	int width=dev_info.panel_width;
	int height=dev_info.panel_height;
	int i, j = 0; 
	unsigned short *CFA_565;
	unsigned char *Y8;
	unsigned char  Y8_value;
	/*
	if(read_pgmimg == NULL){
 		printf("pgm file is null\n");
 		return -1;
	}
	*/
	printf("Start reading image...: %s\n",bmp_file_name);
	//read_pgm(read_pgmimg, pgm_file);	
	  fp = fopen(bmp_file_name, "rb");
	    if (fp == NULL) {
			printf("fopen fp error:%s\n",bmp_file_name);
		     return 0;
		}
		 fseek(fp, 0x0A, SEEK_SET);
                 fread(&ofst, sizeof(unsigned int), 1, fp);
                // move offset to to get RGB raw data
                 fseek(fp, ofst, SEEK_SET);
	// printf("\nPower on...\n");
	// T1000->mailbox_pwr_ctrl(PWR_ON);
	 p_bmp8 = (unsigned char*)malloc((size_t)width * height * 3);
	  if (p_bmp8 == NULL) {printf("malloc() p_bmp8 error\n"); return 0;}
	    fread(p_bmp8, sizeof(unsigned char), (size_t)(long)width * height * 3, fp);
	    fclose(fp);	
	  if(en_cfa==1){
	  CFA_565= (unsigned short*)malloc((size_t)width * height * 2);
	  if (CFA_565 == NULL) {printf("malloc() CFA_565 error\n"); return 0;}
		   if (en_rotate){
		   	for(j=0; j !=width ; j++) {
                              for(i = 0; i != height; i++) {
                                r = *(p_bmp8 + 3 * (height * j + i) + 2);
                                g = *(p_bmp8 + 3 * (height * j + i) + 1);
                                b = *(p_bmp8 + 3 * (height * j + i) + 0);
                                 b =  (b >> 3) & 0x001f;
                                 g =  (g >> 2) & 0x003f;
                                 r =  (r >> 3) & 0x001f;
			
				if (en_flip)				 
				CFA_565[(width-1-j)+i*(width)]=(r<<11)|(g<<5)|b;
				else if (en_mirror)
				CFA_565[(j)+(height -1-i)*(width)]=(r<<11)|(g<<5)|b;	
				else
				CFA_565[(width-1-j)+(height -1-i)*(width)]=(r<<11)|(g<<5)|b;	
				}
                         }
		   }
		   else{
		  for(j=0; j != height; j++) {
                       for(i = 0; i != width; i++) {
                                r = *(p_bmp8 + 3 * (width * j + i) + 2);
                                g = *(p_bmp8 + 3 * (width * j + i) + 1);
                                b = *(p_bmp8 + 3 * (width * j + i) + 0);
                                 b =  (b >> 3) & 0x001f;
                                 g =  (g >> 2) & 0x003f;
                                 r =  (r >> 3) & 0x001f;
			
				if (en_flip)				 
				CFA_565[i+j*(width)]=(r<<11)|(g<<5)|b;
				else if (en_mirror)
				CFA_565[(width-1-i)+(height -1-j)*(width)]=(r<<11)|(g<<5)|b;		
				else
				CFA_565[i+(height -1-j)*(width)]=(r<<11)|(g<<5)|b;	
				}
                        }
		  }
		   printf("Write raw data to T-CON...\n");
	          T1000->fast_write_mem_cfa((char *)CFA_565, 0, 0,width,height,0);
      }
	 else{
	 		 printf("BW image...\n");
	 	  Y8= (unsigned char*)malloc((size_t)width * height );
		    if (Y8 == NULL) {printf("malloc() Y8 error\n"); return 0;}
	if(en_rotate){
		for(j=0; j !=width ; j++) {
                              for(i = 0; i != height; i++) {
                                r = *(p_bmp8 + 3 * (height * j + i) + 2);
                                g = *(p_bmp8 + 3 * (height * j + i) + 1);
                                b = *(p_bmp8 + 3 * (height * j + i) + 0);
				if (en_flip)				 
				Y8[(width-1-j)+i*(width)]=0.3*r + 0.587*g + 0.114*b;
				else if (en_mirror)
				Y8[(j)+(height -1-i)*(width)]=0.3*r + 0.587*g + 0.114*b;		
				else
				Y8[(width-1-j)+(height -1-i)*(width)]=0.3*r + 0.587*g + 0.114*b;	
				}
                         }
		}
	else{
	 	for(j=0; j != height; j++) {
                       for(i = 0; i != width; i++) {
                                r = *(p_bmp8 + 3 * (width * j + i) + 2);
                                g = *(p_bmp8 + 3 * (width * j + i) + 1);
                                b = *(p_bmp8 + 3 * (width * j + i) + 0);
   				if (en_flip)	{			 
				Y8[i+j*(width)]=0.3*r + 0.587*g + 0.114*b;
   					}
				else if (en_flip_42){
					 r = *(p_bmp8 + 3 * (width *(height -1-j) + i) + 2);
                                        g = *(p_bmp8 + 3 * (width *(height -1-j) + i) + 1);
                                        b = *(p_bmp8 + 3 * (width *(height -1-j)+ i) + 0);
					if (j>1079)
						Y8[i+(3240-1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;
					else
						 Y8[i+j*(width)]=0.3*r + 0.587*g + 0.114*b;
						// Y8[i+(height -1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;
					}
				else if (en_mirror)
				Y8[(width-1-i)+(height -1-j)*(width)]=0.3*r + 0.587*g + 0.114*b;	
				else{
					Y8_value=(0.3*r + 0.587*g + 0.114*b);
				//Y8[i+(height -1-j)*(width)]=(0.3*r + 0.587*g + 0.114*b)&0xF0;	//->flip for 42",ok for 31.2
				     Y8[i+(height -1-j)*(width)]=Y8_value;
					}
	
				}
                        }
		}
	 	  T1000->fast_write_mem((char *)Y8, 0, 0,width,height);
	  	}
	 
	
	printf("Write raw data to T-CON done\n");
	 free(p_bmp8);

	//  free(CFA_565);
	
	printf("Update...\n");
	//for (int wf_mode = wf_s_mode; wf_mode <= wf_e_mode; wf_mode++){
		T1000->mailbox_dpy_area(0, 0, 2860, 988, ACeP_wf_mode);
		// wait_dpy_ready(T1000);
	//}
	
	// printf("\nPower off...\n");
	// T1000->mailbox_pwr_ctrl(PWR_OFF);
	
	free(pgm_file);
	fclose(read_pgmimg);
	return 0;
}







/**
* Wait unitil All status are zero(No zero => means TCon Engine is Busy) 
* Bit[6] = Display Engine Status 
* (1 - one or more of engine is busy, 0 - no any engine is busy )
*/
int wait_dpy_ready(epd_device *T1000)
{
	int register_value = 0;
	do{
		register_value = (T1000->read_register(INF_DARCR0) & 0xFFFF);
		printf("Display Engine is busy!\n");
	} while (register_value & (1<<6)); 
		
	return 0;
}

/**
* slide show flow :
* read file name ->
* read temp & search temp region ->
* check temp region ->
* read pgm file ->
* epd display.
*/


void slide_show_signage(epd_device *T1000, char *xml_file, struct dpy_imgs_info_signage imgs_info_signage)
{
    ezxml_t f1 = ezxml_parse_file(xml_file);
    ezxml_t epd_tag, img_name_tag, img_tag;
	char *load_img = NULL, *nfname = NULL;
	char lot_code[40] = {0};
	struct ret_temp temp;
	int temp_region;
        char bmp_name[256];	
	epd_tag = ezxml_child(f1, "epd");
	
	//strncpy(lot_code, config.lot_code_ver, strlen(config.lot_code_ver));

	/* set VCOM to flash */
	T1000->mailbox_set_EPD_pwr(0, 0, 0, 0, 0, 0, imgs_info_signage.vcom, 2);
	while(1){
		/* Display Image  */
		for(img_name_tag = ezxml_child(epd_tag, "image_name"); img_name_tag; img_name_tag = img_name_tag->next){
			printf("\nFull update:\n");
			for(img_tag = ezxml_child(img_name_tag, "img"); img_tag; img_tag = img_tag->next){
				imgs_info_signage.img_name = img_tag->txt;
				temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);

				if(imgs_info_signage.en_set_temp){
					T1000->mailbox_force_set_temperature(SET_CUR_TEMP,imgs_info_signage.temperature);
					printf("Set Temp = %d\n", imgs_info_signage.temperature);
				}
				else{
					T1000->mailbox_force_set_temperature(SET_CUR_TEMP,temp.real_temp);				
					printf("Real Temp = %d\n", temp.real_temp);
				}

				//nfname = remove_deputy_file_name(imgs_info.img_name);
				asprintf(&load_img, imgs_info_signage.img_name, imgs_info_signage.img_path
												 , nfname
												 , lot_code
												 , temp_region);	
				 strcpy(bmp_name, imgs_info_signage.img_path);
				  strcat(bmp_name,  imgs_info_signage.img_name);
				printf("Display : %s \n", bmp_name);
				
				//epd_dpy_signage(bmp_name, T1000);
				epd_display_signage(bmp_name, T1000, imgs_info_signage.waveform_mode);
				printf("Slide Period %d sec\n\n", imgs_info_signage.dwell_time);
				
				usleep(imgs_info_signage.dwell_time * 1000000);
				
				free(load_img);
				free(nfname);
			}

			// en_slide_show 1: enable, 0:disable
			if(imgs_info_signage.en_slide_show == 0){
			printf("Slide Show finished\n");
			return;
			}
		}
	}
    ezxml_free(f1);
}


void unit_cmd_test(epd_device *T1000)
{
	int pwr_ctrl;
	int vcom = 0;
	int VSH1 = 0, VSL1 = 0, VSH2 = 0, VSL2 = 0, VSH3 = 0, VSL3 = 0, opcode = 0;
	int sel_func = -1;
	int set_temp = 0;
	struct ret_temp temp;
	int set_get_temp = -1;
	int start_x = 0, start_y = 0, width = 0, height = 0;
	int waveform_mode = 0;
	struct device_info dev_info;
	int img_buf_addr = 0;
	char file_name[256] = {0};
	int file_size = 0;
	uint8_t *wbf_data = NULL;
	
	while(1){
		printf("\nChoose Function:\n");
		printf("\t--> 0.  get_device_info\n");
		printf("\t--> 1.  display E-Ink Logo\n");
		printf("\t--> 2.  Clear EPD (Init mode, wf mode 0)\n");
		printf("\t--> 3.  mailbox_pwr_ctrl\n");
		printf("\t--> 4.  mailbox_set_EPD_pwr\n");
		printf("\t--> 5.  force_set/get_temperature\n");
		printf("\t--> 6.  Firmware Update\n");
		printf("\t--> 7.  WBF Erase \n");
		printf("\t--> 8.  WBF Update\n");
		printf("\t--> 9.  Set or Get Temperature Offset Value\n");
		printf("\t--> 10. Exit unit_cmd_test\n");
		
		
		scanf("%d", &sel_func);
		switch(sel_func) {
			case 0:
				T1000->mailbox_get_dev_info(&dev_info);
				img_buf_addr = (dev_info.img_buf0_addr_h << 16) | 
								dev_info.img_buf0_addr_l;
				break;
			case 1:
				printf("Display E-Ink Logo\n");
				dpy_Eink_logo(T1000);
				break;
			case 2:
				printf("Clear EPD (Init mode, wf mode 0)\n");
				for (int wf_mode = 0; wf_mode <= 1; wf_mode++){
					T1000->display(0, 0, T1000->get_width(), T1000->get_height(), wf_mode, 1);
				}
				break;
			case 3:
				printf("Insert power on/off (1/0):\n");
				scanf("%d",&pwr_ctrl);
				T1000->mailbox_pwr_ctrl(pwr_ctrl);
				break;
			case 4:
				printf("Insert VCOM = \n");
				scanf("%d", &vcom);
				printf("Insert opcode(1 => write to ram; 2 => wirte vcom to flash)\n");
				scanf("%d", &opcode);
				T1000->mailbox_set_EPD_pwr(VSH1, VSL1, VSH2, VSL2, VSH3, VSL3, vcom, opcode);
				break;
			case 5:
				printf("Type Get(0) or Set(1);Set Temperature:\n");
				scanf("%d",&set_get_temp);
				if (set_get_temp) {
					printf("Inupt temperature:\n");
					scanf("%d", &set_temp);
				} else {
					set_temp = 0;
				}
				temp = T1000->mailbox_force_set_temperature(set_get_temp, set_temp);
				if (!set_get_temp)
					printf("Real Temp = %d, Set Temp = %d\n", temp.real_temp, temp.set_temp);
				break;
			case 6:
				printf("Firmware Update (Old USB Command), input firmware file (input a specific path):\n");
				scanf("%s", file_name);
				Upgrade_Firmware(T1000, file_name);
				break;
			case 7:
				printf("Erase Test, input WBF file (input a specific path): \n");
				scanf("%s", file_name);
				read_file(file_name, &wbf_data, &file_size);
				T1000->erase_flash(T1000->get_wbf_flash_addr(), file_size);
				printf("Erase Done\n");
				free(wbf_data);
				break;
			case 8:
				printf("WBF Update (Old USB Command), input WBF file (input a specific path):\n");
				scanf("%s", file_name);
				Upgrade_WBF(T1000, file_name);
				break;
			case 9:
				printf("Type Get(0) or Set(1) Temperature Offset Value\n");
				scanf("%d",&set_get_temp);
				if (set_get_temp) {
					printf("Inupt temperature offset value (ex: +5/-5 ):\n");
					scanf("%d", &set_temp);
				} else {
					set_temp = 0;
				}
				printf("Get Temperature Offset = %d\n", T1000->mailbox_force_set_temperature_offset(set_get_temp, set_temp));
				break;
			case 10:
				printf("Exit unit_cmd_test function\n");
				return;

			default:
				printf("Wrong function\n");
				break;
		}
	}
}



/**
* img : pgm image
* en_init : 
* 1 => enable init mode before display 
* 0 => disalbe init mode before display 
*/

void epd_dpy_signage(char *img,epd_device *T1000)
{
	
		epd_display_signage(img, T1000, 2);
	
}

void dpy_Eink_logo(epd_device *T1000)
{
	struct ret_temp temp;
	char *logo = NULL;
	
	temp = T1000->mailbox_force_set_temperature(GET_CUR_TEMP, 0);
	printf("\nRead real temperature = %d\n", temp.real_temp);	
}

void read_file(char *file_name, uint8_t **read_buf, int *size_ptr)
{	
	FILE *fp;
	int file_size = 0;
	uint8_t *data_buf;
	
	printf("Load File %s\n", file_name);
	fp = fopen(file_name, "rb");
	if (!fp) {
		fclose(fp);
		printf("%s fopen failed\n", file_name);
		exit(EXIT_FAILURE);
	} else {
		/* calculate file size */
		fseek(fp, 0L, SEEK_END);
		file_size = ftell(fp);	
		rewind(fp);
		data_buf = (uint8_t *)malloc(sizeof(uint8_t)*file_size);
		/* read data from file(fp) to read_buf */
		fread(data_buf, sizeof(uint8_t), file_size, fp);	
				
		*read_buf = data_buf;
		*size_ptr = file_size;
	}
	printf("Read File done\n");
	fclose(fp);
}

int Upgrade_Firmware(epd_device *T1000, char *firmware)
{
	uint8_t *firmware_buf = NULL;
	int file_size = 0;
	
	/* read firmware file */
	read_file(firmware, &firmware_buf, &file_size);

	if (firmware_buf != NULL) {
		/* Erase flash and write firmware to flash */
		T1000->erase_flash(FIRMWARE_FLASH_ADDR, file_size);
		printf("File Size = %d byte(%d KB)\n", file_size, file_size/1024);
		T1000->usb_firmware_update(firmware_buf, file_size);
		printf("Firmware upgrade done. Please, reset T1000. And execute dpy_ACeP again.\n");
		
		free(firmware_buf);
	} else {
		printf("Wrong... firmware file is NULL\n");
	}
	
	return 0;
}

int Upgrade_WBF(epd_device *T1000, char *WBF)
{
	uint8_t *wbf_buf = NULL;
	int file_size = 0;
	
	/* read WBF file */
	read_file(WBF, &wbf_buf, &file_size);

	if (wbf_buf != NULL) {
		/* Erase flash and write WBF to flash */
		T1000->erase_flash(T1000->get_wbf_flash_addr(), file_size);
		printf("Erase Size = %d byte(%d KB), Erase Done\n", file_size, file_size/1024);
		T1000->usb_wbf_update(wbf_buf, file_size);
		printf("WBF upgrade done. Please, reset T1000. And execute dpy_ACeP again.\n");
		
		free(wbf_buf);
	} else {
		printf("Wrong... WBF file is NULL\n");
	}
	
	return 0;
}


char *remove_deputy_file_name(char *img)
{
	char *new_fname = NULL;
	char *deputy_fname = NULL;
	int copylen = 0;
	deputy_fname = strrchr(img, '.');
	
	copylen = strlen(img)-strlen(deputy_fname);
	new_fname = (char *)calloc((copylen+1), sizeof(char));
	
	strncpy(new_fname, img, copylen);
	
	return new_fname;
}

void usage(char *program_name)
{
	fprintf(stdout, "\nUsage: %s [OPTION]\n\n", program_name);
	fprintf(stdout, "List information about how to use %s\n"
					"if execute %s without any args, program would show\n"
					"	--> 0. 31.2 Signage Display (Input 24 bit .bmp image)\n"
					"	--> 1. 42 Signage Display (Input 24 bit .bmp image)\n"
					/*
					"	--> 2. 31.2 Signage Display by User set temperature(Input 24 bit .bmp image)\n"
					"	--> 3. 42 Signage Display by User set temperature(Input 24 bit .bmp image)\n"
					*/
					"	--> 2. Unit command test\n"
					"	--> 3. Slide show \n\n"
					, program_name, program_name);
					
    fprintf(stdout, " -s [xml file_name.xml]\n"
					"     Display signage with slide show\n\n");
    fprintf(stdout, " -c\n"
					"     enable CFA function\n\n");	
    fprintf(stdout, " -m \n"
					"     enable mirror function.\n\n");
    fprintf(stdout, " -F \n"
					"     enable whole image flip.\n\n");	
    fprintf(stdout, " -f \n"
					"     enable 42 image left panel flip.\n\n");	
    fprintf(stdout, " -r \n"
					"     enable 31.2 counter clockwise 90 degree rotation.\n\n");	
    fprintf(stdout, " -t [temperature value]\n"
					"     Set Temperature to flash.\n\n");
    fprintf(stdout, " -w [Waveform mode]\n"
					"     Set Waveform mode.\n\n");
    fprintf(stdout, " -v [vcom value]\n"
					"     input VCOM value(unit mV, ex : -3V => input 3000)\n\n");
   
    fprintf(stdout, " -d [image_name.bmp]\n"
					"     Display bmp image\n\n");
    fprintf(stdout, " Notice : \n"
					" If user want to change VCOM and display with init mode before display,\n"
					" set usage as %s -v <vcom value> -i <enable/disable> -d <img.pgm>\n\n"
					, program_name);

}
