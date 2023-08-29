#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "libusb-1.0/libusb.h"
#include "include/usb_controller.h"
#include "include/tool.h"

#define ERR_EXIT(errcode)				\
	do {								\
		fprintf(stderr, "   %s\n", libusb_strerror((enum libusb_error)errcode)); \
		return -1;  					\
	} while (0)
		
#define CALL_CHECK_CLOSE(func_call, dev_handle)\
	do { 								\
		int _ret = func_call; 			\
		if (_ret < 0) { 				\
			libusb_close(dev_handle); 	\
			ERR_EXIT(_ret); 			\
		} 								\
	} while (0)


const struct libusb_version* version;
libusb_device_handle **epd_handles;
libusb_device **epd_devs;
uint8_t endpoint_in = 0, endpoint_out = 0;	// default IN and OUT endpoints
int nb_ifaces;

#ifdef PRINT_LOG
FILE *log = NULL;
#else
FILE *log = NULL;
#endif /* PRINT_LOG */

/**
* Send mass storage command:command block wrapper(CBW)
* dev_no : epd device number. (sould be defined by each IT8951/8957's ID)
* cdb : data pointer point to CDB data.
* direction : 0x80-->device to host 0x00-->host to device
* data_length : data size which need to send through USB.
*/
int send_cbw(int dev_no, uint8_t *cdb, uint8_t direction, int data_length)
{
	static uint32_t tag = 1;		// Tag (Any value) for IT8951
	static uint8_t lun = 0;			// Lun of IT8951 is 0
	static uint8_t cdb_len = 16;
	
	int retry, ret, size;
	struct command_block_wrapper cbw;
	libusb_device_handle *handle = NULL;

	handle = epd_handles[dev_no];

	if(cdb == NULL) return -1;
	
	memset(&cbw, 0, sizeof(cbw));
	cbw.dCBWSignature[0] = 'U';
	cbw.dCBWSignature[1] = 'S';
	cbw.dCBWSignature[2] = 'B';
	cbw.dCBWSignature[3] = 'C';
	cbw.dCBWTag = tag;
	cbw.dCBWDataTransferLength = data_length;
	cbw.bmCBWFlags = direction;		
	cbw.bCBWLUN = lun;
	cbw.bCBWCBLength = cdb_len;
	// copy CDB to CBW's CDB part
	memcpy(cbw.CBWCB, cdb, cdb_len);

	retry = 0;
	do{
		// The transfer length must always be exactly 31 bytes.
		ret = libusb_bulk_transfer(handle, endpoint_out, (unsigned char*)&cbw, 31,
								   &size, USB_TIMEOUT_VALUE);
		if(ret == LIBUSB_ERROR_PIPE){
			perr(log, "%s libusb_bulk_transfer() failed : %s, retry %d times\n"
				 , __FUNCTION__, libusb_strerror((enum libusb_error)ret), retry);		
			libusb_clear_halt(handle, endpoint_out);
		}
		retry++;
	} while((ret == LIBUSB_ERROR_PIPE) && (retry < RETRY_MAX));
	if(ret != LIBUSB_SUCCESS){
		perr(log, "   send_mass_storage_command: %s\n", libusb_strerror((enum libusb_error)ret));
		return -1;
	}
	
	return 0;
}

/**
* It need to read csw, after each USB transaction is finished.
* dev_no : epd device number. (sould be defined by each IT8951/8957's ID)
* endpoint : defined by each device's endpoint in/out address.
*/
int read_csw(int dev_no, uint8_t endpoint)
{
	int retry, ret, size;
	struct command_status_wrapper csw;
	libusb_device_handle *handle = NULL;

	handle = epd_handles[dev_no];

	// The device is allowed to STALL this transfer. If it does, you have to
	// clear the stall and try again.
	retry = 0;
	do{
		ret = libusb_bulk_transfer(handle, endpoint, (unsigned char*)&csw, 13,
								   &size, USB_TIMEOUT_VALUE);
		if(ret == LIBUSB_ERROR_PIPE){
			perr(log, "%s libusb_bulk_transfer() failed : %s, retry %d times\n"
				 , __FUNCTION__, libusb_strerror((enum libusb_error)ret), retry);			
			libusb_clear_halt(handle, endpoint);
		}
		retry++;
	} while((ret == LIBUSB_ERROR_PIPE) && (retry < RETRY_MAX));
	if(ret != LIBUSB_SUCCESS){
		perr(log, "   get_mass_storage_status: %s\n", libusb_strerror((enum libusb_error)ret));
		return -1;
	}
	if(size != 13){
		perr(log, "   get_mass_storage_status: received %d bytes (expected 13)\n", size);
		return -1;
	}

	// For this test, we ignore the dCSWSignature check for validity...
	// printf("\t\t\tMass Storage Status: %02X (%s)\n", csw.bCSWStatus, csw.bCSWStatus?"FAILED":"Success");

	if(csw.bCSWStatus){
		// REQUEST SENSE is appropriate only if bCSWStatus is 1, meaning that the
		// command failed somehow.  Larger values (2 in particular) mean that
		// the command couldn't be understood.
		perr(log, "\t\t\tMass Storage Status: %02X (%s)\n"
					  , csw.bCSWStatus, csw.bCSWStatus ? "FAILED" : "Success");
		if(csw.bCSWStatus == 1)
			return -2;	// request Get Sense
		else
			return -1;
	}

	// In theory we also should check dCSWDataResidue.  But lots of devices
	// set it wrongly.
	return 0;
}

/**
* Read data through usb by USB bulk_transfer
* dev_no : epd device number. (sould be defined by each IT8951/8957's ID)
* data : data pointer point to the data which you want to read from USB.
* data_length : data size.
*/
int usb_read(int dev_no, uint8_t* data, int data_length)
{
	uint8_t *buffer;
	int retry, ret, size;
	libusb_device_handle *handle = NULL;

	handle = epd_handles[dev_no];

	buffer = (uint8_t *) calloc(data_length, sizeof(uint8_t));
	retry = 0;
	do{
		ret = libusb_bulk_transfer(handle, endpoint_in, buffer,
								 data_length, &size, USB_TIMEOUT_VALUE);
		if(ret < 0) {
			perr(log,  "%s libusb_bulk_transfer() failed : %s, retry %d times\n"
						  , __FUNCTION__, libusb_strerror((enum libusb_error)ret), retry);
			if(ret == LIBUSB_ERROR_PIPE){
				libusb_clear_halt(handle, endpoint_in);
			}
		}
		retry++;
	} while((ret == LIBUSB_ERROR_PIPE) && (retry < RETRY_MAX));

	memcpy(data, buffer, data_length);
	read_csw(dev_no, endpoint_in);
	free(buffer);
	
	return 0;
}


/**
* Write data through usb by USB bulk_transfer
* dev_no : epd device number. (sould be defined by each IT8951/8957's ID)
* data : data pointer point to the data which you want to write to USB.
* data_length : data size.
*/
int usb_write(int dev_no, uint8_t* data, int data_length)
{
	int retry, ret, size;
	libusb_device_handle *handle = NULL;

	handle = epd_handles[dev_no];

	retry = 0;
	do{
		ret = libusb_bulk_transfer(handle, endpoint_out, data, data_length,
								 &size, USB_TIMEOUT_VALUE);
		if(ret < 0) {
			perr(log,  "%s libusb_bulk_transfer() failed : %s, retry %d times\n"
						  , __FUNCTION__, libusb_strerror((enum libusb_error)ret), retry);
			if(ret == LIBUSB_ERROR_PIPE){
				libusb_clear_halt(handle, endpoint_out);
			}
		}
		retry++;
	} while((ret == LIBUSB_ERROR_PIPE) && (retry < RETRY_MAX));

	read_csw(dev_no, endpoint_in);

	return 0;
}

/**
* find endpoint in/out address
*/	
int usb_open_dev(int dev_no)
{
	libusb_device *dev;
	libusb_device_handle *handle = NULL;
	struct libusb_config_descriptor *conf_desc;
	const struct libusb_endpoint_descriptor *endpoint;
	int i, j, k, ret;
	int iface;
	struct libusb_device_descriptor dev_desc;
	const char* speed_name[5] = { "Unknown", 
								  "1.5 Mbit/s (USB LowSpeed)", 
								  "12 Mbit/s (USB FullSpeed)",
								  "480 Mbit/s (USB HighSpeed)", 
								  "5000 Mbit/s (USB SuperSpeed)"};

	ret = libusb_open(epd_devs[dev_no], &epd_handles[dev_no]);
	if(ret < 0) {
		perr(log,  "libusb_open() failed : %s"
					  , libusb_strerror((enum libusb_error)ret));
		return ret;
	}
	dev = epd_devs[dev_no];
	handle = epd_handles[dev_no];
	
	ret = libusb_get_device_speed(dev);
	printf("             speed: %s\n", speed_name[ret]);
	
	CALL_CHECK_CLOSE(libusb_get_device_descriptor(dev, &dev_desc), handle);
	
	printf("\t\t\tReading first configuration descriptor:\n");
	CALL_CHECK_CLOSE(libusb_get_config_descriptor(dev, 0, &conf_desc), handle);
	nb_ifaces = conf_desc->bNumInterfaces;
	printf("\t\t\t\tnb interfaces: %d\n", nb_ifaces);

	
	for (i = 0; i < nb_ifaces; i++) {
		for (j = 0; j < conf_desc->interface[i].num_altsetting; j++) {
			for (k = 0; k < conf_desc->interface[i].altsetting[j].bNumEndpoints; k++) {
				endpoint = &conf_desc->interface[i].altsetting[j].endpoint[k];
				// Use the first interrupt or bulk IN/OUT endpoints as default for testing
				if((endpoint->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) & 
					(LIBUSB_TRANSFER_TYPE_BULK | LIBUSB_TRANSFER_TYPE_INTERRUPT)) {
					if(endpoint->bEndpointAddress & LIBUSB_ENDPOINT_IN) {
						if(!endpoint_in){
							endpoint_in = endpoint->bEndpointAddress;
							printf("endpoint in = 0x%xh\n", endpoint_in);
						}
					} else {
						if(!endpoint_out){
							endpoint_out = endpoint->bEndpointAddress;
							printf("endpoint out = 0x%xh\n", endpoint_out);
						}
					}
				}
			}
		}
	}
	libusb_free_config_descriptor(conf_desc);

	libusb_set_auto_detach_kernel_driver(handle, 1);
	for(iface = 0; iface < nb_ifaces; iface++){
		ret = libusb_claim_interface(handle, iface);
		if(ret != LIBUSB_SUCCESS) {
			perr(log, "Interface Failed!!\n");
		}
	}

	return 0;
}

/**
* Get usb device from bus.
* Get IT8951/8957 usb devices.
* return number of epd devices.
*/
int usb_init()
{
#ifdef PRINT_LOG
	char get_time[80];
	log = fopen("log.txt", "wa+");
	
	if (log != NULL){
		printf("file open Success!\n");
		current_date_time(get_time);
		fprintf(log, "Start :");
		fprintf(log, get_time);
		fprintf(log, "\n");
	}else {
		printf("file open failed\n");
	}
#endif /* PRINT_LOG */

	int usb_dev_count, epd_dev_count, ret, usb_len;
	libusb_device **usb_devs;
	struct libusb_device_descriptor dev_desc;

	version = libusb_get_version();
	printf("Using libusb v%d.%d.%d.%d\n\n", version->major, version->minor, version->micro, version->nano);
	
	ret = libusb_init(NULL);
	if(ret < 0) {
		perr(log,  "libusb_init() failed : %s\n"
					  , libusb_strerror((enum libusb_error)ret));
		return ret;
	}

	ret = libusb_get_device_list(NULL, &usb_devs);
	if(ret < 0) {
		perr(log,  "libusb_get_device_list() failed : %s\n"
					  , libusb_strerror((enum libusb_error)ret));
		return ret;
	}
	usb_len = ret;
			
	// allocate memory for epd usb devices
	epd_devs = (struct libusb_device **)calloc(usb_len, sizeof(struct libusb_device *));
	if (!epd_devs) {
		perr(log,  "%s\n", libusb_strerror(LIBUSB_ERROR_NO_MEM));
		return LIBUSB_ERROR_NO_MEM;
	}

	usb_dev_count = 0;
	epd_dev_count = 0;
	// find all usb devices on the bus. choose iTE devices by vendor ID
	while(usb_devs[usb_dev_count] != NULL){
		ret = libusb_get_device_descriptor(usb_devs[usb_dev_count], &dev_desc);
		if(ret < 0) {
			perr(log,  "libusb_get_device_descriptor() failed : %s\n"
						  , libusb_strerror((enum libusb_error)ret));
			return ret;
		}
		if(dev_desc.idVendor == VENDOR_ID){
			epd_devs[epd_dev_count++] = usb_devs[usb_dev_count];
			printf("\t\t\t\t0x%04x:0x%04x (bus %d, device %d)\n",
				dev_desc.idVendor, dev_desc.idProduct,
                libusb_get_bus_number(usb_devs[usb_dev_count]), 
									  libusb_get_device_address(usb_devs[usb_dev_count]));
		}
		usb_dev_count++;
	}	
	
	// allocate memory for epd_handles
	epd_handles = (struct libusb_device_handle **)calloc(epd_dev_count,
								sizeof(struct libusb_device_handle *));
	if (!epd_handles) {
		perr(log,  "%s\n", libusb_strerror(LIBUSB_ERROR_NO_MEM));
		return LIBUSB_ERROR_NO_MEM;
	}
	
	printf("\t\t\t\tEndpoint_in = %d, Endpoint_out = %d\n", endpoint_in, endpoint_out);
	printf("\t\t\t\t%d EPD found!\n", epd_dev_count);

	return epd_dev_count;
}

void usb_close_dev(int dev_no)
{
	libusb_device_handle *handle = NULL;
	int iface;

	handle = epd_handles[dev_no];

	for(iface = 0; iface < nb_ifaces; iface++) {
		printf("\t\t\tUSB:Releasing interface %d...\n", iface);
		libusb_release_interface(handle, iface);
	}

	libusb_close(handle);
	free(epd_handles);
	free(epd_devs);
	fclose(log);
}

void usb_close()
{
	libusb_exit(NULL);
   	// fclose(log);
}
