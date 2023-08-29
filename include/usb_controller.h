#ifndef USB_CONTROLLER_H
#define USB_CONTROLLER_H

#include <stdint.h>

#define VENDOR_ID 			0x048d
#define RETRY_MAX      		5
#define INQUIRY_LENGTH 		0x28
#define USB_TIMEOUT_VALUE  	15000

// Command Block Wrapper (CBW)
typedef struct command_block_wrapper{
   uint8_t  dCBWSignature[4];
   uint32_t dCBWTag;
   uint32_t dCBWDataTransferLength;
   uint8_t  bmCBWFlags;
   uint8_t  bCBWLUN;
   uint8_t  bCBWCBLength;
   uint8_t  CBWCB[16];
}Command_Block_Wrapper;

// Command Status Wrapper (CSW)
typedef struct command_status_wrapper{
   uint8_t  dCSWSignature[4];
   uint32_t dCSWTag;
   uint32_t dCSWDataResidue;
   uint8_t  bCSWStatus;
}Command_Status_Wrapper;

extern uint8_t endpoint_in, endpoint_out;	// default IN and OUT endpoints

#ifdef __cplusplus
extern "C" {
#endif

int usb_init(void);
int usb_open_dev(int);
void usb_close_dev(int);
void usb_close(void);
int usb_read(int, uint8_t*, int);
int usb_write(int, uint8_t* data, int data_length);
int send_cbw(int dev_no, uint8_t *cdb, uint8_t direction, int data_length);
int read_csw(int dev_no, uint8_t endpoint);

#ifdef __cplusplus
}
#endif

#endif /* USB_CONTROLLER_H */