#include "libe131/e131.h"
#include <arpa/inet.h>
#include <errno.h>
#include <ifaddrs.h>
#include <libftdi1/ftdi.h>
#include <limits.h>
#include <linux/if_link.h>
#include <net/if.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define _GNU_SOURCE                         /* To get defns of NI_MAXSERV and NI_MAXHOST */
#define DMX_UNIVERSE_LENGTH 513             // DMX Payload: Startcode (= 0x0) + 512 Kanäle
#define E131_NETWORK_DATA_LOSS_TIMEOUT 2500 // ms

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

		// skip AF_PACKET
		if (family == AF_PACKET)
			continue;

		int index = if_nametoindex(ifa->ifa_name);
		if (index == 0) {
			perror("if_nametoindex");
			exit(EXIT_FAILURE);
		}

		printf("%-8s (%d) %s \n", ifa->ifa_name, index,
		       (family == AF_INET)    ? "AF_INET"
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

void parseArgumentsOrDie(int argc, char *argv[], int *universe, int *networkInterfaceIndex) {
	char *usage = "Usage: Universe [Network Interface Index]\n";

	if (argc < 2 || argc > 3) {
		fprintf(stderr, "%s", usage);
		exit(EXIT_FAILURE);
	}
	if (argc >= 2) {
		long universe_long = strtol(argv[1], NULL, 10);
		if (universe_long == 0 && errno == ERANGE) {
			fprintf(stderr, "Invalid universe number\n");
			exit(EXIT_FAILURE);
		}
		if (universe_long > INT_MAX) {
			fprintf(stderr, "Universe number too large\n");
			exit(EXIT_FAILURE);
		}
		*universe = (int)universe_long;
		if (*universe < 1 || *universe > 63999) {
			fprintf(stderr, "Universe must be between 1 and 63999\n");
			exit(EXIT_FAILURE);
		}
	}
	if (argc >= 3) {
		long networkInterfaceIndex_long = strtol(argv[2], NULL, 10);
		if (networkInterfaceIndex_long == 0 && errno == ERANGE) {
			fprintf(stderr, "Invalid network interface index\n");
			exit(EXIT_FAILURE);
		}
		if (networkInterfaceIndex_long > INT_MAX) {
			fprintf(stderr, "Network interface index too large\n");
			exit(EXIT_FAILURE);
		}
		*networkInterfaceIndex = (int)networkInterfaceIndex_long;
		if (*networkInterfaceIndex < 0) {
			fprintf(stderr, "Network Interface Index must be greater than or equal to 0\n");
			exit(EXIT_FAILURE);
		}
	}
}

int setupSocketOrDie(int universe, int networkInterfaceIndex) {
	int sockfd;
	// create a socket for E1.31
	if ((sockfd = e131_socket()) < 0) {
		perror("e131_socket");
		exit(EXIT_FAILURE);
	}

	// Reuse local address
	int flag = 1;
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(flag)) == -1) {
		perror("sockopt");
	}

	// it will deliver messages only from the groups that have been explicitly joined
	int val = 0;
	if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_ALL, &val, sizeof(val)) == -1) {
		perror("sockopt");
	}

	// set receive timeout
	struct timeval tv;
	tv.tv_sec = E131_NETWORK_DATA_LOSS_TIMEOUT / 1000;
	tv.tv_usec = 0;
	if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char *)&tv, sizeof tv) == -1) {
		perror("sockopt");
	}

	// bind the socket to the default E1.31 port
	if (e131_bind(sockfd, E131_DEFAULT_PORT) < 0) {
		perror("e131_bind");
		exit(EXIT_FAILURE);
	}

	// join the socket to multicast group for universe universe on the default network interface
	// ifindex = 0: default interface
	if (e131_multicast_join_iface(sockfd, universe, 1) < 0) {
		perror("e131_multicast_join_iface");
		exit(EXIT_FAILURE);
	}
	return sockfd;
}

struct ftdi_context *setupFtdiOrDie() {
	struct ftdi_context *ftdi;
	int ret;
	if ((ftdi = ftdi_new()) == 0) {
		fprintf(stderr, "ftdi_new failed\n");
		exit(EXIT_FAILURE);
	}

	if ((ret = ftdi_usb_open(ftdi, 0x0403, 0x6001)) < 0) {
		fprintf(stderr, "unable to open ftdi device: %d (%s)\n", ret, ftdi_get_error_string(ftdi));
		ftdi_free(ftdi);
		exit(EXIT_FAILURE);
	}
	return ftdi;
}

int FtdiSendFrame(struct ftdi_context *ftdi, unsigned char *dmx) {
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
	// printf("Written bytes: %d\n", written);
	return written;
}

char *getCurrentTimeString() {
	char *timeNotAvailable = "Time not available";
	time_t rawtime;
	struct tm *timeinfo;
	time(&rawtime);
	if (rawtime == ((time_t)-1)) {
		return timeNotAvailable;
	}
	timeinfo = localtime(&rawtime);
	if (timeinfo == NULL) {
		return timeNotAvailable;
	}
	char *result = asctime(timeinfo);
	if (result == NULL) {
		return timeNotAvailable;
	}
	result[strlen(result) - 1] = '\0'; // remove newline character
	return result;
}

int main(int argc, char *argv[]) {
	printNetworkInterfaces();

	int universe = 0;
	int networkInterfaceIndex = 0;
	parseArgumentsOrDie(argc, argv, &universe, &networkInterfaceIndex);

	printf("Universe: %d\n", universe);
	printf("Network Interface Index: %d\n", networkInterfaceIndex);

	int sockfd = setupSocketOrDie(universe, networkInterfaceIndex);

	struct ftdi_context *ftdi = setupFtdiOrDie();

	// loop to receive E1.31 packets
	e131_packet_t packet;
	e131_error_t error;
	uint8_t last_seq = 0x00;

	fprintf(stderr, "waiting for E1.31 packets ...\n");
	while (1) {

		if (e131_recv(sockfd, &packet) < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				fprintf(stderr, "warning [%s]: no E1.31 packet received for %d ms\n", getCurrentTimeString(), E131_NETWORK_DATA_LOSS_TIMEOUT);
				continue;
			}
			perror("e131_recv");
			exit(EXIT_FAILURE);
		}
		if ((error = e131_pkt_validate(&packet)) != E131_ERR_NONE) {
			fprintf(stderr, "e131_pkt_validate: %s\n", e131_strerror(error));
			continue;
		}
		// e131_pkt_dump(stderr, &packet);
		if (e131_pkt_discard(&packet, last_seq)) {
			fprintf(stderr, "warning [%s]: packet out of order received\n", getCurrentTimeString());
			last_seq = packet.frame.seq_number;
			continue;
		}
		last_seq = packet.frame.seq_number;
		FtdiSendFrame(ftdi, packet.dmp.prop_val);
	}

	return EXIT_SUCCESS;
}