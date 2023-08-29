#ifndef __T1000_I2C_COMMAND_H__ 
#define __T1000_I2C_COMMAND_H__

/* T1000 register */
#define HRDY 0x0200 + 0x0024

/* User Define Command code  */
// #define USDEF_CMD_GET_DEV_INFO		0xE0
// #define USDEF_CMD_DPY_AREA			0x34
// #define USDEF_CMD_SET_EPD_PWR_VOL	0x42 
// #define USDEF_CMD_GET_MIPI_MODE		0x60
// #define USDEF_CMD_SET_MIPI_MODE		0x61
// #define USDEF_CMD_FW_UPGRADE_CMD	0x62

//Read command : 0xE0~0xFF only
#define USDEF_CMD_GET_DEV_INFO		0xE0
#define USDEF_CMD_RD_REG			0xE1
#define USDEF_CMD_TRIGGER			0xE2 

//Write command : 0x30~0x4F only
#define USDEF_CMD_F_SET_TEMP_OFFSET	0x32
#define USDEF_CMD_F_SET_TEMP		0x33
#define USDEF_CMD_DPY_AREA			0x34
#define USDEF_CMD_GET_DPY_STATUS	0x35
#define USDEF_CMD_DPY_BUF_AREA		0x37
#define USDEF_CMD_PWR_SW_SEQ		0x38

#define USDEF_CMD_PWR_SET_VCOM		0x39
#define USDEF_CMD_SET_DEV_INFO		0x3A

#define USDEF_CMD_WR_REG			0x31

#define USDEF_CMD_UPD_WBF_FILE		0x3B
#define USDEF_CMD_SET_TCON_CFG		0x3C

#define USDEF_CMD_LD_WBF_FLASH		0x3D
#define USDEF_CMD_EN_REAGL			0x3E

#define USDEF_CMD_RGL_RD_REG		0x40
#define USDEF_CMD_RGL_WR_REG		0x41 

#define USDEF_CMD_SET_EPD_PWR_VOL	0x42 

//MIPI Control 
#define USDEF_CMD_GET_MIPI_MODE		0x60
#define USDEF_CMD_SET_MIPI_MODE		0x61


/* word address(offset) */
// maybe useless in USB
// #define MAILBOX_HEADER  0x00
// #define CMD_ARGS		0X10
// #define READ_DATA_BUF	0X34
// #define BURST_CODE		0XFF

/* fimware upgrade function */
#define WR_MEM_ADDR_SIZE	0x01
#define GET_CHECKSUM		0x02
#define FW_UPGRADE 			0x03
#define GET_STATUS 			0x04

/* Power on/off */
#define PWR_OFF		0
#define PWR_ON		1

/* set or get temperature */
#define GET_CUR_TEMP	0
#define SET_CUR_TEMP	1

/* user define command setting */
#define READ_DATA		0
#define READ_STATUS		1
#define MAX_ARG_CNT		16

struct def_cmd_args
{
	uint16_t cmd_code;
	uint16_t cmd_index;	//TByte ucReserved[2];
	uint16_t write_data[MAX_ARG_CNT];
};

struct device_info{
	uint16_t panel_width;
	uint16_t panel_height;
	uint16_t img_buf0_addr_l;
	uint16_t img_buf0_addr_h;
	uint16_t fw_version[8];   //16 Bytes
	//uint16_t LUT_version[24];  //16 Bytes
	uint16_t LUT_version[8];  //16 Bytes
	uint16_t WBF_buf_addr_l;
	uint16_t WBF_buf_addr_h;
	uint16_t img_buf1_addr_l;
	uint16_t img_buf1_addr_h;
	uint16_t usCFAImgBufAddrL;
	uint16_t  usCFAImgBufAddrH;
};

struct mipi_args{
	uint16_t cmd_code;
	uint16_t reserved[1];
	uint16_t mipi_mode;
};


struct display_area{
	uint16_t cmd_code;
	uint16_t reserved[1];
	uint16_t x;
	uint16_t y;
	uint16_t width;
	uint16_t height;
	uint16_t waveform;
	uint16_t img_buf_address_l;
	uint16_t img_buf_address_h;
};

struct power_args{
	uint16_t cmd_code;
	uint16_t reserved[1];
	uint16_t rw;	// 1 set command, 0 get command
	uint16_t vsh_1;
	uint16_t vsl_1;
	uint16_t vsh_2;
	uint16_t vsl_2;
	uint16_t vsh_3;
	uint16_t vsl_3;
	uint16_t vcom;
};


struct fw_upgrade_info{
	uint16_t cmd_code;
	uint16_t reserved[1];
	uint16_t set_func;
	uint16_t mem_address_l;
	uint16_t mem_address_h;
	uint16_t firmware_size_l;
	uint16_t firmware_size_h;
	uint16_t spi_flash_address_l;
	uint16_t spi_flash_address_h;
};

struct fw_upgrade_raw{
	uint8_t word_address;
	uint8_t *data;
};

struct ret_temp{
	uint16_t real_temp;
	uint16_t set_temp;
};

#endif /* __T1000_I2C_COMMAND_H__ */