#ifndef EPD_DEVICE_H
#define EPD_DEVICE_H

#include "T1000_mailbox_command.h"

/* The maximum transfer size of 60K bytes for IT8957 USB */
#define SPT_BUF_SIZE (60*1024)

/* IT8951/IT8957 Firmware flash address */
#define FIRMWARE_FLASH_ADDR 0x000000

/* ITE USB API Command number */
#define IT8951_USB_OP_GET_SYS      0x80
#define IT8951_USB_OP_READ_MEM     0x81
#define IT8951_USB_OP_WRITE_MEM    0x82
#define IT8951_USB_OP_READ_REG     0x83
#define IT8951_USB_OP_WRITE_REG    0x84

#define IT8951_USB_OP_DPY_AREA     0x94

#define IT8951_USB_OP_USB_SPI_ERASE 0x96 //Eric Added
#define IT8951_USB_OP_USB_SPI_READ  0x97
#define IT8951_USB_OP_USB_SPI_WRITE 0x98

#define IT8951_USB_OP_LD_IMG_AREA  0xA2
#define IT8951_USB_OP_PMIC_CTRL    0xA3
#define IT8951_USB_OP_FSET_TEMP    0xA4
#define IT8951_USB_OP_FAST_WRITE_MEM 0xA5
// #define IT8951_USB_OP_FSET_BOARDID 0xA8
// Mailbox command
#define IT8957_SEND_MAILBOX			0xA8
#define IT8957_READ_MAILBOX			0xA9

/* Display Engine Status Registers */
#define INF_DARCR0 0x180013C0

/** 
* USB bulk in/out
* in  : 0x80-->device to host 
* out : 0x00-->host to device
*/
#define BULK_IN		0x80
#define BULK_OUT	0x00
	
typedef struct _TRSP_SYSTEM_INFO_DATA
{
	unsigned int uiStandardCmdNo;
	unsigned int uiExtendCmdNo;
	unsigned int uiSignature;
	unsigned int uiVersion;
	unsigned int uiWidth;
	unsigned int uiHeight;
	unsigned int uiUpdateBufBase;
	unsigned int uiImageBufBase;
	unsigned int uiTemperatureNo;
	unsigned int uiModeNo;
	unsigned int uiFrameCount[8];
	unsigned int uiNumImgBuf;
	unsigned int uiWbfSFIAddr;
	unsigned int uiwaveforminfo; // low byte: A2 mode index
	unsigned int uiMultiPanelIndex; // High 2 byte for Y-axis, Low 2 byte for X-axis
	unsigned int uiWbfRunType;
	unsigned int uiWbfFPLotNumber;
	unsigned int uiReserved[3];
	void* lpCmdInfoDatas[1];
}_TRSP_SYSTEM_INFO_DATA;
/*
typedef struct _HSpiIT8957DevInfo
{
        unsigned short usPanelW;
        unsigned short usPanelH;
       unsigned short usImgBufAddrL;
        unsigned short usImgBufAddrH;
        unsigned short usFWVersion[8];  //16 Bytes
       unsigned short usLUTVersion[8];  //16 Bytes
        unsigned short usWBFBufAddrL;
        unsigned short usWBFBufAddrH;
        unsigned short usImgBuf1AddrL;
       unsigned short usImgBuf1AddrH;
        unsigned short usCFAImgBufAddrL;
        unsigned short usCFAImgBufAddrH;
}_HSpiIT8957DevInfo;
*/
typedef struct _LOAD_IMG_AREA
{
	int iAddress;
	int iX;
	int iY;
	int iW;
	int iH;
}_LOAD_IMG_AREA;

typedef struct _TDRAW_UPD_ARG_DATA
{
	int iMemAddr;
	int iWavMode;
	int iPosX;
	int iPosY;
	int iWidth;
	int iHeight;
	int iEnWaitDpyReady;
}_TDRAW_UPD_ARG_DATA;

typedef struct T_F_SET_BOARDID
{
	unsigned char ucSetBoardID;
	unsigned char ucSetBoardVal;
}T_F_SET_BOARDID;

typedef struct _PMIC_CTRL_
{
	unsigned short usSetVComVal;      
	unsigned char  ucDoSetVCom;
	unsigned char  ucDoPowerSeqSW;
	unsigned char  ucPowerOnOff;
	unsigned char  ucReserved[3];
}T_PMIC_CTRL;

typedef struct _TSET_TEMP_ARG_DATA{
	char ucSetTemp; // 0 is read, 1 is write
	char ucTempVal; // real temp value
}TempArg;


class epd_device
{
private:
	_TRSP_SYSTEM_INFO_DATA system_info;		// old usb commnad system info (for it8951 & it8957)
	struct device_info sys_dev_info;		// usb commnad system info (it8957 only)
	int dev_usb_no;
	int get_system_info(void);
	int epd_width;
	int epd_height;

public:
	epd_device(int);
	~epd_device(void);

	int get_width(void);
	int get_height(void);
	void set_width(int width);
	void set_height(int height);	
	int get_multiID(void);
	int get_wbf_flash_addr(void);
	uint16_t *get_lut_version(void);
	
	/* ITE USB API */
	int load_img_area(char* img, int startx, int starty, int img_w, int img_h);
	int fast_write_mem_slow(char* img, int startx, int starty, int img_w, int img_h);
	int fast_write_mem(char* img, int startx, int starty, int img_w, int img_h);
	int fast_write_mem_cfa(char* img, int startx, int starty,  int img_w, int img_h,int cfa_type);
	int display(int startx, int starty, int width, int height, 
				int waveform_mode, int en_wait_dpy_ready);
	int set_power(bool powerOn, int VCom);
	int set_temperature(int RW, int tempValue);
	int write_register(int registerAddress, int registergValue);
	int read_register(int registerAddress);
	int write_mem(uint8_t *data, int mem_addr,int data_size);
	int read_mem(uint8_t *data, int mem_addr,int data_size);
	int erase_flash(int flash_addr, int data_size);
	int spi_wbf_write(int wbf_addr, int data_size);
	int spi_write(int file_addr, int flash_addr, int data_size);
	int usb_firmware_update(uint8_t *firmware_file, int data_size);
	int usb_wbf_update(uint8_t *wbf_file, int data_size);
	
	/* MailBox Command */
	int send_mailbox(uint8_t *data, int data_size);
	int read_mailbox(uint8_t *data, int mode,int data_size);
	int mailbox_get_dev_info(struct device_info *dev_info);
	int mailbox_dpy_area(int startx, int starty, int width, int height,
						 int waveform);
	int mailbox_pwr_ctrl(int on_off);
	int mailbox_set_EPD_pwr(int VSH1, int VSL1, int VSH2, int VSL2
							, int VSH3, int VSL3, int VCOM, int opcode);
	int mailbox_update_wbf(uint8_t *wbf_file, int data_size);
	struct ret_temp mailbox_force_set_temperature(int set_get, int temp_value);
	int mailbox_force_set_temperature_offset(int set_get, int offset_value);
	int mailbox_set_tcon_cfg(int set, int img_buf_addr, uint8_t *cfg_data,
					 int cfg_data_size);
	int mailbox_en_regal_proc(int enable, int img_buf_addr, int out_img_buf_addr);
	int mailbox_read_regal_reg(int reg);
	int mailbox_write_regal_reg(int reg, int data);
	
	/* data conversion */
	void endian_little_to_big(uint32_t *buf, uint32_t size);
	int endian_big_to_little(uint8_t *buf);
};

#endif /* EPD_DEVICE_H */
