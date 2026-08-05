#include "Ftdi.h"
#include "libe131/e131.h"
#include "sAcnReceiver.h"
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <linux/if_link.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <net/if.h>
#include <errno.h>
#include <limits.h>

#define _GNU_SOURCE /* To get defns of NI_MAXSERV and NI_MAXHOST */

void printNetworkInterfaces() {
	printf("Network interfaces: --------------------------\nName     (Index) Family\n");
	struct ifaddrs *ifaddr;
	int family, s;
	char host[NI_MAXHOST];

	if (getifaddrs(&ifaddr) == -1) {
		perror("getifaddrs");
		exit(EXIT_FAILURE);
	}

	/* Walk through linked list, maintaining head pointer so we can free list later.  */

	for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
		if (ifa->ifa_addr == NULL)
			continue;

		family = ifa->ifa_addr->sa_family;

		/* Display interface name and family (including symbolic form of the latter for the common families).  */

		//skip AF_PACKET
		if (family == AF_PACKET)
			continue;

		int index = if_nametoindex(ifa->ifa_name);
		if (index == 0) {
			perror("if_nametoindex");
			exit(EXIT_FAILURE);
		}

		printf("%-8s (%d) %s \n", ifa->ifa_name, index,
		       (family == AF_INET)  ? "AF_INET"
		       : (family == AF_INET6) ? "AF_INET6"
		                              : "???");

		/* For an AF_INET* interface address, display the address.  */

		if (family == AF_INET || family == AF_INET6) {
			s = getnameinfo(ifa->ifa_addr,
			                (family == AF_INET) ? sizeof(struct sockaddr_in)
			                                    : sizeof(struct sockaddr_in6),
			                host, NI_MAXHOST, NULL, 0, NI_NUMERICHOST);
			if (s != 0) {
				printf("getnameinfo() failed: %s\n", gai_strerror(s));
				exit(EXIT_FAILURE);
			}

			printf("\t\taddress: <%s>\n", host);
		}
	}

	freeifaddrs(ifaddr);
	printf("----------------------------------------------\n");
}

int main(int argc, char *argv[]) {
	printNetworkInterfaces();
	char* usage = "Usage: Universe [Network Interface Index]\n";
	int universe = 0;
	int networkInterfaceIndex = 0;

	if(argc < 2 || argc > 3) {
		fprintf(stderr, "%s", usage);
		exit(EXIT_FAILURE);
	}
	if(argc >= 2) {
		long universe_long = strtol(argv[1], NULL, 10);
		if(universe_long == 0 && errno == ERANGE) {
			fprintf(stderr, "Invalid universe number\n");
			exit(EXIT_FAILURE);
		}
		if(universe_long > INT_MAX){
			fprintf(stderr, "Universe number too large\n");
			exit(EXIT_FAILURE);
		}	
		universe = (int)universe_long;
		if(universe < 1 || universe > 63999) {
			fprintf(stderr, "Universe must be between 1 and 63999\n");
			exit(EXIT_FAILURE);
		}
	}
	if(argc >= 3) {
		long networkInterfaceIndex_long = strtol(argv[2], NULL, 10);
		if(networkInterfaceIndex_long == 0 && errno == ERANGE) {
			fprintf(stderr, "Invalid network interface index\n");
			exit(EXIT_FAILURE);
		}
		if (networkInterfaceIndex_long > INT_MAX) {
			fprintf(stderr, "Network interface index too large\n");
			exit(EXIT_FAILURE);
		}
		networkInterfaceIndex = (int)networkInterfaceIndex_long;
		if(networkInterfaceIndex < 0) {
			fprintf(stderr, "Network Interface Index must be greater than or equal to 0\n");
			exit(EXIT_FAILURE);
		}
	}

	printf("Universe: %d\n", universe);
	printf("Network Interface Index: %d\n", networkInterfaceIndex);

	int sockfd = setupSAcn(universe);
	if (sockfd == -1) {
		exit(EXIT_FAILURE);
	}

	e131_packet_t packet;
	e131_error_t error;
	uint8_t last_seq = 0x00;

	struct ftdi_context *ftdi = setupFtdi();
	if (ftdi == NULL) {
		exit(EXIT_FAILURE);
	}

	// loop to receive E1.31 packets
	fprintf(stderr, "waiting for E1.31 packets ...\n");
	while (1) {

		if (e131_recv(sockfd, &packet) < 0) {
			perror("e131_recv");
			exit(EXIT_FAILURE);
		}
		if ((error = e131_pkt_validate(&packet)) != E131_ERR_NONE) {
			fprintf(stderr, "e131_pkt_validate: %s\n", e131_strerror(error));
			continue;
		}
		//e131_pkt_dump(stderr, &packet);
		if (e131_pkt_discard(&packet, last_seq)) {
			fprintf(stderr, "warning: packet out of order received\n");
			last_seq = packet.frame.seq_number;
			continue;
		}
		last_seq = packet.frame.seq_number;
		sendFrame(ftdi, packet.dmp.prop_val);
	}

	return EXIT_SUCCESS;
}