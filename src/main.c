#include <libftdi1/ftdi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DMX_UNIVERSE_LENGTH 513 // DMX Payload: Startcode (= 0x0) + 512 Kanäle

static void sendFrame(struct ftdi_context *ftdi, unsigned char *dmx) {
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
	printf("Written bytes: %d\n", written);
}

int main() {
	int ret;
	struct ftdi_context *ftdi;

	if ((ftdi = ftdi_new()) == 0) {
		fprintf(stderr, "ftdi_new failed\n");
		return EXIT_FAILURE;
	}

	if ((ret = ftdi_usb_open(ftdi, 0x0403, 0x6001)) < 0) {
		fprintf(stderr, "unable to open ftdi device: %d (%s)\n", ret, ftdi_get_error_string(ftdi));
		ftdi_free(ftdi);
		return EXIT_FAILURE;
	}

	// Read out FTDIChip-ID of R type chips
	if (ftdi->type == TYPE_R) {
		unsigned int chipid;
		printf("ftdi_read_chipid: %d\n", ftdi_read_chipid(ftdi, &chipid));
		printf("FTDI chipid: %X\n", chipid);
	}

	unsigned char *dmx = calloc(DMX_UNIVERSE_LENGTH, sizeof(*dmx));
	dmx[1] = 255;
	dmx[2] = 255;

	sendFrame(ftdi, dmx);

	if ((ret = ftdi_usb_close(ftdi)) < 0) {
		fprintf(stderr, "unable to close ftdi device: %d (%s)\n", ret, ftdi_get_error_string(ftdi));
		ftdi_free(ftdi);
		return EXIT_FAILURE;
	}

	ftdi_free(ftdi);

	return EXIT_SUCCESS;
}
