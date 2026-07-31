#include <libftdi1/ftdi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Ftdi.h"

#define DMX_UNIVERSE_LENGTH 513 // DMX Payload: Startcode (= 0x0) + 512 Kanäle

int sendFrame(struct ftdi_context *ftdi, unsigned char *dmx) {
	// Enttec Frame
	unsigned char frame[520];
	frame[0] = 0x7E;                              // Start of message delimiter
	frame[1] = 0x06;                              // Label to identify type of message -> Send DMX Packet
	frame[2] = DMX_UNIVERSE_LENGTH & 0xFF;        // Data length LSB
	frame[3] = (DMX_UNIVERSE_LENGTH >> 8) & 0xFF; // Data length MSB
	memcpy(&frame[4], dmx, DMX_UNIVERSE_LENGTH);  // Data bytes
	frame[4 + DMX_UNIVERSE_LENGTH] = 0xE7;        // End of message delimiter

	// Send
	int written = ftdi_write_data(ftdi, frame, 5 + DMX_UNIVERSE_LENGTH);
	//printf("Written bytes: %d\n", written);
	return written;
}

struct ftdi_context *setupFtdi() {
	int ret;
	struct ftdi_context *ftdi; 

	if ((ftdi = ftdi_new()) == 0) {
		fprintf(stderr, "ftdi_new failed\n");
		return NULL;
	}

	if ((ret = ftdi_usb_open(ftdi, 0x0403, 0x6001)) < 0) {
		fprintf(stderr, "unable to open ftdi device: %d (%s)\n", ret, ftdi_get_error_string(ftdi));
		ftdi_free(ftdi);
		return NULL;
	}

	return ftdi;
}

int closeFtdi(struct ftdi_context *ftdi) {
	int ret;
	if ((ret = ftdi_usb_close(ftdi)) < 0) {
		fprintf(stderr, "unable to close ftdi device: %d (%s)\n", ret, ftdi_get_error_string(ftdi));
		ftdi_free(ftdi);
		return -1;
	}

	ftdi_free(ftdi);
	return 0;
}
