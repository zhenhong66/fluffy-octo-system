#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "include/epd_device.h"
#include "include/T1000_mailbox_command.h"
#include "include/usb_controller.h"
#include "include/tool.h"

#define SWAP_32(x) ((((x)&0xff000000)>>24)|(((x)&0x00ff0000)>> 8)| \
                    (((x)&0x0000ff00)<< 8)|(((x)&0x000000ff)<<24))
#define WORD_SWAP(x)  ( ((x & 0xff00)>>8) | ((x & 0x00ff)<<8) ) 

epd_device::epd_device(int dev_no)
{
	usb_open_dev(dev_no);
	dev_usb_no = dev_no;
	get_system_info();
	epd_width = system_info.uiWidth;
	epd_height = system_info.uiHeight;
	mailbox_get_dev_info(&sys_dev_info);
}

epd_device::~epd_device()
{
	usb_close_dev(dev_usb_no);
}

/* ITE USB API */
int epd_device::get_system_info(){
	uint8_t cdb[16];
	uint8_t data[sizeof(_TRSP_SYSTEM_INFO_DATA)];
	_TRSP_SYSTEM_INFO_DATA *ptr_system_info = &system_info;

	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x38;
	cdb[ 3] = 0x39;
	cdb[ 4] = 0x35;
	cdb[ 5] = 0x31;
	cdb[ 6] = IT8951_USB_OP_GET_SYS;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x01;
	cdb[ 9] = 0x00;
	cdb[10] = 0x02;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_IN, sizeof(data));
	usb_read(dev_usb_no, data, sizeof(data));

	memcpy((uint8_t *)ptr_system_info, data, sizeof(data));
	//endian_little_to_big((uint32_t *)ptr_system_info, sizeof(data));
	
	printf("\n------------%s------------\n", __func__);
	printf("\twidth = %d\n", system_info.uiWidth);
	printf("\theight = %d\n", system_info.uiHeight);
	printf("\taddr_buf0 = 0x%x\n", system_info.uiImageBufBase);
	printf("\twbf_flash_address = 0x%x\n", system_info.uiWbfSFIAddr);
	printf("\tWaveform: (%d Modes, %d Temperature Segments)\n", 
			system_info.uiModeNo, system_info.uiTemperatureNo);
	
	return 0;
}


/**
* 0xA2 load image area function
* T1000 would move data automatically
*/
int epd_device::load_img_area(char* img, int startx, int starty
							  , int img_w, int img_h)
{
	uint8_t cdb[16];
	int cmd_data_length = 0, data_length = 0;
	char *data;
	char cmd_data[sizeof(_LOAD_IMG_AREA)+SPT_BUF_SIZE];
	_LOAD_IMG_AREA stLdImgInfo;
	uint32_t ulSendLineCnt;
	int i;
   
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_LD_IMG_AREA;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x00;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	ulSendLineCnt = SPT_BUF_SIZE/img_w;
	for(i = 0; i < img_h; i += ulSendLineCnt){
		if(ulSendLineCnt > (img_h - i)){
			ulSendLineCnt = img_h - i;
		}

		stLdImgInfo.iAddress = system_info.uiImageBufBase;
		stLdImgInfo.iX = startx;
		stLdImgInfo.iY = starty+i;
		stLdImgInfo.iW = img_w;
		stLdImgInfo.iH = ulSendLineCnt;
		//endian_little_to_big((uint32_t *)&stLdImgInfo, sizeof(stLdImgInfo));
	
		data = img + (i * img_w);
		data_length = ulSendLineCnt * img_w;
		memcpy(cmd_data, (uint32_t *)&stLdImgInfo, sizeof(_LOAD_IMG_AREA));
		memcpy(&cmd_data[sizeof(_LOAD_IMG_AREA)], data, data_length);
		cmd_data_length = sizeof(_LOAD_IMG_AREA) + data_length;
		send_cbw(dev_usb_no, cdb, BULK_OUT, cmd_data_length);
		usb_write(dev_usb_no, (uint8_t *)cmd_data, cmd_data_length);
   }

   free(img);
   return 0;
}

/**
* 0xA5 fast write memory function
* write data to USB line by line
*/
int epd_device::fast_write_mem_slow(char* img, int startx, int starty,
											  int img_w, int img_h)
{
	uint8_t cdb[16];
	int data_length = img_w;
	char *data;
	unsigned int line_count = img_h;
	int i;
	// int panel_width = sys_dev_info.panel_width;
	int panel_width = epd_width;  // extend new panel width setting method ??
	uint32_t img_buf_addr = 0;
	uint32_t base_addr_offset = system_info.uiImageBufBase +
								(startx+(starty*panel_width));
								 
	for(i = 0; i < line_count; i++){
		// memset(cdb, 0x00, sizeof(cdb));

		img_buf_addr = base_addr_offset+ (i*panel_width);
		data = img + (i*img_w);	
	
		cdb[ 0] = 0xFE;
		cdb[ 1] = 0x00; 
	/*	
		cdb[ 2] = ((img_buf_addr >> 24) & 0xFF);
		cdb[ 3] = ((img_buf_addr >> 16) & 0xFF);
		cdb[ 4] = ((img_buf_addr >> 8) & 0xFF);
		cdb[ 5] = (img_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 7] = ((data_length >> 8) & 0xFF);
		cdb[ 8] = data_length & 0xFF;
	*/
		cdb[ 5] = ((img_buf_addr >> 24) & 0xFF);
		cdb[ 4] = ((img_buf_addr >> 16) & 0xFF);
		cdb[ 3] = ((img_buf_addr >> 8) & 0xFF);
		cdb[ 2] = (img_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 8] = ((data_length >> 8) & 0xFF);
		cdb[ 7] = data_length & 0xFF;

		cdb[ 9] = 0x00;
		cdb[10] = 0x00;
		cdb[11] = 0x00;
		cdb[12] = 0x00;
		cdb[13] = 0x00;
		cdb[14] = 0x00;
		cdb[15] = 0x00;
		
		send_cbw(dev_usb_no, cdb, BULK_OUT, data_length);
		usb_write(dev_usb_no, (uint8_t *)data, data_length);
	}

	free(img);
	return 0;
}

/**
* 0xA5 fast write memory function
* write data to USB fill of the max transfer size
*/
int epd_device::fast_write_mem(char* img, int startx, int starty,
											  int img_w, int img_h)
{
	uint8_t cdb[16];
	int data_length = 0;
	char *data = img;
	unsigned int line_count = 0;
	int i;
	// int panel_width = sys_dev_info.panel_width;
	int panel_width = epd_width;  // extend new panel width setting method ??
	int img_size = img_h * panel_width;
	uint32_t img_buf_addr = system_info.uiImageBufBase + 
							(starty * panel_width);
	printf("image buffer address: 0x%8X\n",img_buf_addr);	
	for(i = 0; i < img_size; i+= SPT_BUF_SIZE){
		if (i + SPT_BUF_SIZE >= img_size){
			data_length = img_size - i;
		}else {
			data_length = SPT_BUF_SIZE;
		}
	
		cdb[ 0] = 0xFE;
		cdb[ 1] = 0x00; 
	/*	
		cdb[ 2] = ((img_buf_addr >> 24) & 0xFF);
		cdb[ 3] = ((img_buf_addr >> 16) & 0xFF);
		cdb[ 4] = ((img_buf_addr >> 8) & 0xFF);
		cdb[ 5] = (img_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 7] = ((data_length >> 8) & 0xFF);
		cdb[ 8] = data_length & 0xFF;
	*/

		cdb[ 5] = ((img_buf_addr >> 24) & 0xFF);
		cdb[ 4] = ((img_buf_addr >> 16) & 0xFF);
		cdb[ 3] = ((img_buf_addr >> 8) & 0xFF);
		cdb[ 2] = (img_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 8] = ((data_length >> 8) & 0xFF);
		cdb[ 7] = data_length & 0xFF;

		cdb[ 9] = 0x00;
		cdb[10] = 0x00;
		cdb[11] = 0x00;
		cdb[12] = 0x00;
		cdb[13] = 0x00;
		cdb[14] = 0x00;
		cdb[15] = 0x00;
		
		send_cbw(dev_usb_no, cdb, BULK_OUT, data_length);
		usb_write(dev_usb_no, (uint8_t *)data, data_length);
		
		img_buf_addr +=  SPT_BUF_SIZE;
		data += SPT_BUF_SIZE;
	}

	free(img);
	return 0;
}
int epd_device::fast_write_mem_cfa(char* img, int startx, int starty,
											  int img_w, int img_h,int cfa_type)
{
	uint8_t cdb[16];
	int data_length = 0;
	char *data = img;
	unsigned int line_count = 0;
	int i;
	// int panel_width = sys_dev_info.panel_width;
	int panel_width = epd_width;  // extend new panel width setting method ??
	int img_size = img_h * panel_width*2;
	uint32_t img_buf_addr = system_info.uiImageBufBase + 
							(starty * panel_width);
	uint32_t cfa_buf_addr=(sys_dev_info.usCFAImgBufAddrH<<16)|(sys_dev_info.usCFAImgBufAddrL);
	printf("CFA Address=0x%8X\n",cfa_buf_addr);
	printf("epd_width=%d\n",epd_width);
	for(i = 0; i < img_size; i+= SPT_BUF_SIZE){
		if (i + SPT_BUF_SIZE >= img_size){
			data_length = img_size - i;
		}else {
			data_length = SPT_BUF_SIZE;
		}
	
		cdb[ 0] = 0xFE;
		cdb[ 1] = 0x00; 
		
	/*	
		cdb[ 2] = ((cfa_buf_addr >> 24) & 0xFF);
		cdb[ 3] = ((cfa_buf_addr >> 16) & 0xFF);
		cdb[ 4] = ((cfa_buf_addr >> 8) & 0xFF);
		cdb[ 5] = (cfa_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 7] = ((data_length >> 8) & 0xFF);
		cdb[ 8] = data_length & 0xFF;
	*/

		cdb[ 5] = ((cfa_buf_addr >> 24) & 0xFF);
		cdb[ 4] = ((cfa_buf_addr >> 16) & 0xFF);
		cdb[ 3] = ((cfa_buf_addr >> 8) & 0xFF);
		cdb[ 2] = (cfa_buf_addr& 0xFF);
		cdb[ 6] = IT8951_USB_OP_FAST_WRITE_MEM;
		cdb[ 8] = ((data_length >> 8) & 0xFF);
		cdb[ 7] = data_length & 0xFF;

		cdb[ 9] = 0x00;
		cdb[10] = 0x00;
		cdb[11] = 0x00;
		cdb[12] = 0x00;
		cdb[13] = 0x00;
		cdb[14] = 0x00;
		cdb[15] = 0x00;
		
		send_cbw(dev_usb_no, cdb, BULK_OUT, data_length);
		usb_write(dev_usb_no, (uint8_t *)data, data_length);
		
		cfa_buf_addr +=  SPT_BUF_SIZE;
		data += SPT_BUF_SIZE;
	}

	free(img);
	return 0;
}

/**
* dpy area USB command. 
* set X,Y,W,H, waveform mode and en_wait_dpy_ready.
* en_wait_dpy_ready : 0 => enable pipeline, T1000 dpy engine do not block.
*                     1 => disable pipeline, T1000 block on dpy engine.
*/
int epd_device::display(int startx, int starty, int width, int height,
                        int waveform_mode, int en_wait_dpy_ready)
{
	uint8_t cdb[16];
	_TDRAW_UPD_ARG_DATA stDrawUpdArgData;
	uint32_t *data=(uint32_t*)&stDrawUpdArgData;

	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_DPY_AREA;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x00;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;
	
	stDrawUpdArgData.iMemAddr = system_info.uiImageBufBase;
	stDrawUpdArgData.iWavMode = waveform_mode;
	stDrawUpdArgData.iPosX = startx;
	stDrawUpdArgData.iPosY = starty;
	stDrawUpdArgData.iWidth = width;
	stDrawUpdArgData.iHeight = height;
	stDrawUpdArgData.iEnWaitDpyReady = en_wait_dpy_ready;
	
	//endian_little_to_big(data, sizeof(_TDRAW_UPD_ARG_DATA));

	send_cbw(dev_usb_no, cdb, BULK_OUT, sizeof(_TDRAW_UPD_ARG_DATA));
	usb_write(dev_usb_no, (uint8_t *)data, sizeof(_TDRAW_UPD_ARG_DATA));
	
	return 0;
}


/**
* To set ITE EPD power and VCom
*
* @param powerOn On/off
* @param VCom    VCom
*/
int epd_device::set_power(bool powerOn, int VCom)
{
	uint8_t cdb[16];
	uint8_t data[2] = {0};
	int powerOnOff = 0;
	int ret_VCom_value = 0;
   
	if (powerOn){
		powerOnOff = 0x01;
	}
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_PMIC_CTRL;
	
	//cdb[ 7] = ((VCom >> 8) & 0xFF);
	//cdb[ 8] = (VCom & 0xFF);
	
	cdb[ 8] = ((VCom >> 8) & 0xFF);
	cdb[ 7] = (VCom & 0xFF);

	cdb[ 9] = 0x01;
	cdb[10] = 0x01;
	cdb[11] = powerOnOff;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_IN, sizeof(data));   // IN or out !??
	usb_read(dev_usb_no, data, sizeof(data));
   
	ret_VCom_value = ((data[0] << 8) | data[1]);
	printf("\t\t\tVCom value = %d\n", ret_VCom_value);
   
	return ret_VCom_value;
}

/**
* To read/write ITE EPD temperature
*
* @param RW Read/Write (0/1)
* @param tempValue    Temperature
*/
int epd_device::set_temperature(int RW, int tempValue)
{
	uint8_t cdb[16];
	char data[2] = {0};	// temp set command, temp value
   
	int ctrlRW = 0x00;
	int bulkInOut = 0x00;
	int data_length = 0x00;
	signed char ret_temperature = 0;

	if (RW == 1) {   // Write temperature
		ctrlRW = 0x01;
		bulkInOut = BULK_OUT;
		data_length = 0x00;
	}else if(RW == 2) {
		ctrlRW = 0x02;
		bulkInOut = BULK_OUT;
		data_length = 0x00;
	}else {     // Read temperature, data_length = 2 byte(set, read value)
		ctrlRW = 0x00;
		bulkInOut = BULK_IN;
		data_length = 0x02;
	}
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_FSET_TEMP;
	cdb[ 7] = ctrlRW;
	cdb[ 8] = (tempValue & 0xFF);
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, bulkInOut, data_length);
   
	if(RW){		// Write Temperature. For transaction finished, read csw cmd.
		read_csw(dev_usb_no, endpoint_in);
	}else {		// Read Temperature 
		usb_read(dev_usb_no, (uint8_t*)data, sizeof(data));
		ret_temperature = (signed char)data[0];
		// printf("\t\t\tReadTemperature = %d, %d\n", (signed char)data[0], data[1]);
	}
   
	return ret_temperature;
}

int epd_device::write_register(int register_address, int registerg_value)
{
	uint8_t cdb[16];
	uint8_t write_data[4];
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	
	//cdb[ 2] = ((register_address >> 24) & 0xFF);
	//cdb[ 3] = ((register_address >> 16) & 0xFF);
	//cdb[ 4] = ((register_address >> 8) & 0xFF);
	//cdb[ 5] = ((register_address) & 0xFF);

	cdb[ 5] = ((register_address >> 24) & 0xFF);
	cdb[ 4] = ((register_address >> 16) & 0xFF);
	cdb[ 3] = ((register_address >> 8) & 0xFF);
	cdb[ 2] = ((register_address) & 0xFF);

	cdb[ 6] = IT8951_USB_OP_WRITE_REG;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x04;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	//write_data[0] = (uint8_t)((registerg_value >> 24) & 0xFF);
	//write_data[1] = (uint8_t)((registerg_value >> 16) & 0xFF);
	//write_data[2] = (uint8_t)((registerg_value >> 8) & 0xFF);
	//write_data[3] = (uint8_t)((registerg_value >> 0) & 0xFF);

	write_data[3] = (uint8_t)((registerg_value >> 24) & 0xFF);
	write_data[2] = (uint8_t)((registerg_value >> 16) & 0xFF);
	write_data[1] = (uint8_t)((registerg_value >> 8) & 0xFF);
	write_data[0] = (uint8_t)((registerg_value >> 0) & 0xFF);	
  
	send_cbw(dev_usb_no, cdb, BULK_OUT, sizeof(write_data));
	usb_write(dev_usb_no, write_data, sizeof(write_data));
   
	return 0;
}

int epd_device::read_register(int register_address)
{
	uint8_t cdb[16];
	uint8_t read_data[4];
	uint32_t reg_value = 0;
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;

/*	
	cdb[ 2] = ((register_address >> 24) & 0xFF);
	cdb[ 3] = ((register_address >> 16) & 0xFF);
	cdb[ 4] = ((register_address >> 8) & 0xFF);
	cdb[ 5] = ((register_address) & 0xFF);
*/

	cdb[ 5] = ((register_address >> 24) & 0xFF);
	cdb[ 4] = ((register_address >> 16) & 0xFF);
	cdb[ 3] = ((register_address >> 8) & 0xFF);
	cdb[ 2] = ((register_address) & 0xFF);

	cdb[ 6] = IT8951_USB_OP_READ_REG;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x04;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_IN, sizeof(read_data));
	usb_read(dev_usb_no, read_data, sizeof(read_data));
   
	//reg_value = endian_big_to_little(read_data);//??
	reg_value =  (((int) read_data[3] << 24) | ((int) read_data[2] << 16) | ((int) read_data[1] << 8) | ((int) read_data[0]) << 0);

	
	return reg_value;
}

int epd_device::write_mem(uint8_t *data, int mem_addr,int data_size)
{
	uint8_t cdb[16];
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
/*	
	cdb[ 2] = ((mem_addr >> 24) & 0xFF);
	cdb[ 3] = ((mem_addr >> 16) & 0xFF);
	cdb[ 4] = ((mem_addr >> 8) & 0xFF);
	cdb[ 5] = ((mem_addr) & 0xFF);
	cdb[ 6] = IT8951_USB_OP_WRITE_MEM;
	cdb[ 7] = ((data_size >> 8) & 0xFF);
	cdb[ 8] = ((data_size) & 0xFF);
*/

	cdb[ 5] = ((mem_addr >> 24) & 0xFF);
	cdb[ 4] = ((mem_addr >> 16) & 0xFF);
	cdb[ 3] = ((mem_addr >> 8) & 0xFF);
	cdb[ 2] = ((mem_addr) & 0xFF);
	cdb[ 6] = IT8951_USB_OP_WRITE_MEM;
	cdb[ 8] = ((data_size >> 8) & 0xFF);
	cdb[ 7] = ((data_size) & 0xFF);

	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_OUT, data_size);
	usb_write(dev_usb_no, data, data_size);
   
	return 0;
}

int epd_device::read_mem(uint8_t *data, int mem_addr,int data_size)
{
	uint8_t cdb[16];
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	
/*	
	cdb[ 2] = ((mem_addr >> 24) & 0xFF);
	cdb[ 3] = ((mem_addr >> 16) & 0xFF);
	cdb[ 4] = ((mem_addr >> 8) & 0xFF);
	cdb[ 5] = ((mem_addr) & 0xFF);
	cdb[ 6] = IT8951_USB_OP_READ_MEM;
	cdb[ 7] = ((data_size >> 8) & 0xFF);
	cdb[ 8] = ((data_size) & 0xFF);
*/

	cdb[ 5] = ((mem_addr >> 24) & 0xFF);
	cdb[ 4] = ((mem_addr >> 16) & 0xFF);
	cdb[ 3] = ((mem_addr >> 8) & 0xFF);
	cdb[ 2] = ((mem_addr) & 0xFF);
	cdb[ 6] = IT8951_USB_OP_READ_MEM;
	cdb[ 8] = ((data_size >> 8) & 0xFF);
	cdb[ 7] = ((data_size) & 0xFF);

	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_IN, data_size);
	usb_read(dev_usb_no, data, data_size);
	
	return 0;
}


int epd_device::erase_flash(int flash_addr, int data_size)
{
	uint8_t cdb[16];
	int w_data[2] = {0};
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_USB_SPI_ERASE;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x00;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	//w_data[0] = SWAP_32(flash_addr);
	//w_data[1] = SWAP_32(data_size);

	w_data[0] = (flash_addr);
	w_data[1] = (data_size);
	
	send_cbw(dev_usb_no, cdb, BULK_OUT, sizeof(w_data));
	usb_write(dev_usb_no, (uint8_t *)w_data, sizeof(w_data));
   
	return 0;
}

/** 
* To invoke SPI write to flash. 
* Before invoke this command, user should use USB memory write cmd to write data to a specific address.
* file addr : address which use to write data file to dram
* data size : size of data which user whant to transfer
*/
int epd_device::spi_write(int file_addr, int flash_addr, int data_size)
{
	uint8_t cdb[16];
	int w_data[3] = {0};
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8951_USB_OP_USB_SPI_WRITE;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x00;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	//w_data[0] = SWAP_32(flash_addr);		// firmware base : 0x0; WBF base : 0x200000
	//w_data[1] = SWAP_32(file_addr);			// image buffer/wbf dram addr 
	//w_data[2] = SWAP_32(data_size);			// data transfer size

	w_data[0] = (flash_addr);		// firmware base : 0x0; WBF base : 0x200000
	w_data[1] = (file_addr);			// image buffer/wbf dram addr 
	w_data[2] = (data_size);			// data transfer size	
	
	send_cbw(dev_usb_no, cdb, BULK_OUT, sizeof(w_data));
	usb_write(dev_usb_no, (uint8_t *)w_data, sizeof(w_data));
   
	return 0;
}

/** 
* use usb to upgrade firmware file
* write firmware to image buffer and then invoke SPI wrtie it to flash
*/
int epd_device::usb_firmware_update(uint8_t *firmware_file, int data_size)
{
	int firmware_addr = system_info.uiImageBufBase;
	int flash_addr = FIRMWARE_FLASH_ADDR;
	int max_block_size = SPT_BUF_SIZE;
	int i = 0, iteration = 0, sub_data = max_block_size;
	
	
	printf("%s, data size = %d\n", __func__, data_size);

	if (firmware_file == NULL){
		printf("Firmware is NULL\n");
		return -1;
	}
	
	if ((data_size % max_block_size) != 0){
		iteration = (data_size / max_block_size) + 1;
	} else {
		iteration = data_size / max_block_size;
	}
	
	for(i = 0; i < iteration; i++){
		if((i == (iteration-1)) && ((data_size % max_block_size) != 0)){
			sub_data = data_size % max_block_size;
		}
		/* mem_write cmd */
		write_mem(firmware_file, firmware_addr, sub_data);
		/* trigger spi to write firmware to flash */
		spi_write(firmware_addr, flash_addr, sub_data);
		firmware_file += sub_data;
		flash_addr += sub_data;
		firmware_addr += sub_data;
	}

	return 0;
}

/** 
* use usb to upgrade WBF file
* write WBF to image buffer and invoke SPI to write WBF to flash
*/
int epd_device::usb_wbf_update(uint8_t *wbf_file, int data_size)
{
	int wbf_addr = system_info.uiImageBufBase;
	int flash_addr = system_info.uiWbfSFIAddr;
	int max_block_size = SPT_BUF_SIZE;
	int i = 0, iteration = 0, sub_data = max_block_size;
	
	
	printf("%s, data size = %d\n", __func__, data_size);

	if (wbf_file == NULL){
		printf("WBF file is NULL\n");
		return -1;
	}
	
	if ((data_size % max_block_size) != 0){
		iteration = (data_size / max_block_size) + 1;
	} else {
		iteration = data_size / max_block_size;
	}
	
	for(i = 0; i < iteration; i++){
		if((i == (iteration-1)) && ((data_size % max_block_size) != 0)){
			sub_data = data_size % max_block_size;
		}
		/* mem_write cmd */
		write_mem(wbf_file, wbf_addr, sub_data);
		/* trigger spi to write WBF to flash */
		spi_write(wbf_addr, flash_addr, sub_data);
		wbf_file += sub_data;
		flash_addr += sub_data;
		wbf_addr += sub_data;
	}

	return 0;
}

int epd_device::send_mailbox(uint8_t *data, int data_size)
{
	uint8_t cdb[16];
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8957_SEND_MAILBOX;
	cdb[ 7] = 0x00;
	cdb[ 8] = 0x00;
	cdb[ 9] = 0x00;
	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_OUT, data_size);
	usb_write(dev_usb_no, data, data_size);
   
	return 0;
}

int epd_device::read_mailbox(uint8_t *data, int mode,int data_size)
{
	uint8_t cdb[16];
	
	memset(cdb, 0x00, sizeof(cdb));
	cdb[ 0] = 0xFE;
	cdb[ 1] = 0x00;
	cdb[ 2] = 0x00;
	cdb[ 3] = 0x00;
	cdb[ 4] = 0x00;
	cdb[ 5] = 0x00;
	cdb[ 6] = IT8957_READ_MAILBOX;
	cdb[ 7] = mode;
	
	//cdb[ 8] = (data_size >> 8) & 0xFF;
	//cdb[ 9] = data_size & 0xFF;

	cdb[ 9] = (data_size >> 8) & 0xFF;
	cdb[ 8] = data_size & 0xFF;

	cdb[10] = 0x00;
	cdb[11] = 0x00;
	cdb[12] = 0x00;
	cdb[13] = 0x00;
	cdb[14] = 0x00;
	cdb[15] = 0x00;

	send_cbw(dev_usb_no, cdb, BULK_IN, data_size);
	usb_read(dev_usb_no, data, data_size);
	
	return 0;
}

/* Mailbox command */
int epd_device::mailbox_get_dev_info(struct device_info *dev_info)
{
	struct def_cmd_args cmd_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(cmd_args));
	uint8_t read_buf[sizeof(struct device_info)];
	int i = 0;
	
	printf("\n------------%s------------\n", __func__);
	
	memset(&cmd_args, 0x00, sizeof(cmd_args));
	memset(dev_info, 0x00, sizeof(struct device_info));
	
	cmd_args.cmd_code = USDEF_CMD_GET_DEV_INFO;
	
	memcpy(write_buf, (uint8_t *)&cmd_args, sizeof(cmd_args));
	send_mailbox(write_buf, sizeof(cmd_args));
	read_mailbox(read_buf, READ_DATA, sizeof(struct device_info));

	memcpy(dev_info, read_buf, sizeof(struct device_info));
	

	//for(i = 0; i < sizeof(dev_info->fw_version)/2; i++){
	//	dev_info->fw_version[i] = WORD_SWAP(dev_info->fw_version[i]);
	//}
	//for(i = 0; i < sizeof(dev_info->LUT_version)/2; i++){
	//	dev_info->LUT_version[i] = WORD_SWAP(dev_info->LUT_version[i]);
	//}
	
	printf("\twidth = %d\n", dev_info->panel_width);
	printf("\theight = %d\n", dev_info->panel_height);
	printf("\taddr_buf0 = 0x%x\n", (dev_info->img_buf0_addr_h << 16) | 
								  dev_info->img_buf0_addr_l);
	printf("\tfw_version = %s\n", dev_info->fw_version);
	printf("\tLUT_version = %s\n", dev_info->LUT_version);
	printf("\twbf_buf = 0x%x\n", (dev_info->WBF_buf_addr_h <<16) | 
								 dev_info->WBF_buf_addr_l);
	printf("\taddr_buf1 = 0x%x\n\n", (dev_info->img_buf1_addr_h << 16) |
							  dev_info->img_buf1_addr_l);
	
	free(write_buf);
	return 0;
}

int epd_device::mailbox_dpy_area(int startx, int starty, int width, 
								 int height, int waveform)
{
	struct display_area dpy_area;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(dpy_area));
	
	printf("%s (%d, %d, %d, %d), mode = %d\n"
			, __func__, startx, starty, width, height, waveform);
	
	dpy_area.cmd_code = USDEF_CMD_DPY_AREA;
	dpy_area.reserved[0] = 0x00;
	dpy_area.x = startx;
	dpy_area.y = starty;
	dpy_area.width = width;
	dpy_area.height = height;
	dpy_area.waveform = waveform;
	dpy_area.img_buf_address_l = (system_info.uiImageBufBase & 0xFFFF);
	dpy_area.img_buf_address_h = ((system_info.uiImageBufBase >> 16) & 0xFFFF);
	
	memcpy(write_buf, (uint8_t *)&dpy_area, sizeof(dpy_area));
	send_mailbox(write_buf, sizeof(dpy_area));
	
	free(write_buf);
	return 0;	
}

int epd_device::mailbox_pwr_ctrl(int on_off)
{
	struct def_cmd_args cmd_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(cmd_args));
	
	printf("%s %d\n", __func__, on_off);
	
	memset(&cmd_args, 0x00, sizeof(cmd_args));
	
	cmd_args.cmd_code = USDEF_CMD_PWR_SW_SEQ;
	cmd_args.write_data[0] = on_off;
	
	memcpy(write_buf, (uint8_t *)&cmd_args, sizeof(cmd_args));
	send_mailbox(write_buf, sizeof(cmd_args));

	free(write_buf);
	return 0;	
}

/**
* VSHx : 3 power voltage
* VCOM : vcom value
* opcode : 0x01 => write to ram; 0x02 => wirte vcom to flash
* voltage unit : mv; ex : -2.4v => 2400 mv
* wirte vcom to flash : write value to ram (0x01) -> issue store vcom to flash (0x02) 
*/
int epd_device::mailbox_set_EPD_pwr(int VSH1, int VSL1, int VSH2, int VSL2
									, int VSH3, int VSL3, int VCOM, int opcode)
{
	struct power_args pwr_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(pwr_args));
	
	printf("%s %d\n", __func__, VCOM);
	
	pwr_args.cmd_code = USDEF_CMD_SET_EPD_PWR_VOL;
	pwr_args.reserved[0] = 0x00;
	pwr_args.rw = 0x01;
	pwr_args.vsh_1 = VSH1;
	pwr_args.vsl_1 = VSL1;
	pwr_args.vsh_2 = VSH2;
	pwr_args.vsl_2 = VSL2;
	pwr_args.vsh_3 = VSH3;
	pwr_args.vsl_3 = VSL3;
	pwr_args.vcom = VCOM;
	
	memcpy(write_buf, (uint8_t *)&pwr_args, sizeof(pwr_args));
	send_mailbox(write_buf, sizeof(pwr_args));
	
	if (opcode == 0x02){
		pwr_args.rw = opcode;
		memcpy(write_buf, (uint8_t *)&pwr_args, sizeof(pwr_args));
		send_mailbox(write_buf, sizeof(pwr_args));		
	}
	
	free(write_buf);
	return 0;	
}

/** 
* Write WBF to T1000 memory (volatile)
*/
int epd_device::mailbox_update_wbf(uint8_t *wbf_file, int data_size)
{
	struct def_cmd_args cmd_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(cmd_args));
	int wbf_addr = ((sys_dev_info.WBF_buf_addr_h <<16) | 
					sys_dev_info.WBF_buf_addr_l);
		
	printf("%s ,WBF Address = %xh\n", __func__, wbf_addr);
	
	/* mem_write cmd */
	write_mem(wbf_file, wbf_addr, data_size);
	/* waiting for write ready ? */
	
	/* trigger mailbox upgrade wbf cmd */
	memset(&cmd_args, 0x00, sizeof(cmd_args));
	cmd_args.cmd_code = USDEF_CMD_UPD_WBF_FILE;
	
	memcpy(write_buf, (uint8_t *)&cmd_args, sizeof(cmd_args));
	send_mailbox(write_buf, sizeof(cmd_args));

	free(write_buf);
	return 0;	
}

/** 
* Get/Set current temperature from/to T1000
* set_get : set = 1, get = 0 
* temp_value = temperature Celius 
* if use set : it would return the temperature which is set by yourself.
* if use get : it would return the real temperature which is read by T1000 
* or the value has been set in T1000.
*/
struct ret_temp epd_device::mailbox_force_set_temperature(int set_get, 
														  int temp_value)
{
	struct def_cmd_args cmd_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(cmd_args));
	uint16_t read_buf[2] = {0};
	struct ret_temp ret_temperature;
	
	printf("%s, %s\n", __func__, set_get ? "Set Temperature" : "Get Temperature");
	
	memset(&cmd_args, 0x00, sizeof(cmd_args));
	
	cmd_args.cmd_code = USDEF_CMD_F_SET_TEMP;
	cmd_args.write_data[0] = set_get;
	cmd_args.write_data[1] = temp_value;
	
	memcpy(write_buf, (uint8_t *)&cmd_args, sizeof(cmd_args));
	send_mailbox(write_buf, sizeof(cmd_args));
	free(write_buf);
	
	if (!set_get) {
		printf("Get temperature from T1000\n");
		do {
			printf("HRDY Status = %x (0 Busy, 1 Ready)\n", 
					(read_register(HRDY) >> 8)& 0x01);
		} while(!(read_register(HRDY) >> 8) & 0x01);
		read_mailbox((uint8_t *)read_buf, READ_DATA, sizeof(read_buf));
		// printf("Real Temp = %d, Set Temp = %d\n", read_buf[0], read_buf[1]);
		
/* 		if (read_buf[1] == 65535){	// 65535 means the buffer has not assigned any value by user.
			return read_buf[0];		// return real temp
		} else {
			return read_buf[1];		// return set temp
		} */
	}
	ret_temperature.real_temp = read_buf[0];
	ret_temperature.set_temp = read_buf[1];
	
	return ret_temperature;	// return value which is set by yourself
}

/** 
* Get/Set current temperature offset from/to T1000
* set_get : set = 1, get = 0 
* offset_value = temperature offset Celius (ex : -5 or 5)
*/
int epd_device::mailbox_force_set_temperature_offset(int set_get, int offset_value)
{
	struct def_cmd_args cmd_args;
	uint8_t *write_buf = (uint8_t *)malloc(sizeof(cmd_args));
	uint16_t read_buf[1] = {0};
	
	printf("%s, %s\n", __func__, set_get ? "Set offset" : "Get offset");
	
	memset(&cmd_args, 0x00, sizeof(cmd_args));
	
	cmd_args.cmd_code = USDEF_CMD_F_SET_TEMP_OFFSET;
	cmd_args.write_data[0] = set_get;
	cmd_args.write_data[1] = offset_value;
	
	memcpy(write_buf, (uint8_t *)&cmd_args, sizeof(cmd_args));
	send_mailbox(write_buf, sizeof(cmd_args));
	if (!set_get) {
		printf("Get temperature offset from T1000\n");
		read_mailbox((uint8_t *)read_buf, READ_DATA, sizeof(read_buf));
		printf("Temperature Offset Value = %d\n", (short)read_buf[0]);
	}
	
	free(write_buf);
	return (short)read_buf[0];		// return Temperature Offset Value
}

int epd_device::mailbox_set_tcon_cfg(int set, int img_buf_addr, 
							 uint8_t *cfg_data, int cfg_data_size)
{
	
}

int epd_device::mailbox_en_regal_proc(int enable, int img_buf_addr, 
							  int out_img_buf_addr)
{
	
}

int epd_device::mailbox_write_regal_reg(int reg, int data)
{
	
}

int epd_device::get_width()
{
	return epd_width;
}

int epd_device::get_height()
{
	return epd_height;
}

void epd_device::set_width(int width)
{
	epd_width = width;
}

void epd_device::set_height(int height)
{
	epd_height = height;
}

/**
* deprecate on T1000.
*/
int epd_device::get_multiID()
{
	// return system_info.uiMultiPanelIndex;
	return 0;
}

int epd_device::get_wbf_flash_addr()
{
	return system_info.uiWbfSFIAddr;
}

uint16_t *epd_device::get_lut_version()
{
	mailbox_get_dev_info(&sys_dev_info);
	return sys_dev_info.LUT_version;
}

/* endian conversion */
void epd_device::endian_little_to_big(uint32_t *buf, uint32_t size)
{
    for(int i = 0; i < size/sizeof(unsigned int); i++){
        buf[i] = SWAP_32(buf[i]);
    }
}
	
int epd_device::endian_big_to_little(uint8_t *buf)
{
	return (((int) buf[0] << 24) | ((int) buf[1] << 16) | 
			((int) buf[2] << 8) | ((int) buf[3]) << 0);
}
