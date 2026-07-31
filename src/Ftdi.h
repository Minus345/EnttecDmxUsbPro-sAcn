#include <libftdi1/ftdi.h>

/**
 * @brief Sends the dmx data to the ftdi device
 *
 * @param ftdi
 * @param dmx
 * @return >0 on success (number of bytes written), <0 on failure, -666 USB device unavailable
 */
int sendFrame(struct ftdi_context *ftdi, unsigned char *dmx);

/**
 * @brief Sets up all the FTDI. Allocates and initialize ftdi_context. Use close Ftdi to free.
 *
 * @return struct ftdi_context*
 */
struct ftdi_context *setupFtdi();

/**
 * @brief closes Ftdi device and frees ftdi_context
 *
 * @param ftdi
 * @return 0 on success, -1 unable to close ftdi device
 */
int closeFtdi(struct ftdi_context *ftdi);