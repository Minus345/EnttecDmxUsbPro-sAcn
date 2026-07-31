#include "Ftdi.h"
#include "libe131/e131.h"
#include "sAcnReceiver.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
	int universe = 1;

	int sockfd = setupSAcn(universe);
	if (sockfd == -1){
		exit(EXIT_FAILURE);
	}

	e131_packet_t packet;
	e131_error_t error;
	uint8_t last_seq = 0x00;

	struct ftdi_context *ftdi = setupFtdi();
	if(ftdi == NULL){
		exit(EXIT_FAILURE);
	}

	// loop to receive E1.31 packets
	fprintf(stderr, "waiting for E1.31 packets ...\n");
	while (1) {

		if (e131_recv(sockfd, &packet) < 0){
			perror("e131_recv");
			exit(EXIT_FAILURE);
		}
		if ((error = e131_pkt_validate(&packet)) != E131_ERR_NONE) {
			fprintf(stderr, "e131_pkt_validate: %s\n", e131_strerror(error));
			continue;
		}
		e131_pkt_dump(stderr, &packet);
		if (e131_pkt_discard(&packet, last_seq)) {
			fprintf(stderr, "warning: packet out of order received\n");
			last_seq = packet.frame.seq_number;
			continue;
		}
		last_seq = packet.frame.seq_number;
		sendFrame(ftdi,packet.dmp.prop_val);
	}

	return EXIT_SUCCESS;
}
