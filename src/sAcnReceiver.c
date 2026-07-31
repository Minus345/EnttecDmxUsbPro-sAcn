#include "sAcnReceiver.h"
#include "libe131/e131.h"
#include <asm-generic/socket.h>
#include <err.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

int setupSAcn(int universe) {
	int sockfd;

	// create a socket for E1.31
	if ((sockfd = e131_socket()) < 0) {
		perror("e131_socket");
		return -1;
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

	int optval;
	socklen_t optlen = sizeof(optval);
	getsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_LOOP, &optval, &optlen);
	printf("IP_MULTICAST_LOOP: %i\n", optval);

	// bind the socket to the default E1.31 port
	if (e131_bind(sockfd, E131_DEFAULT_PORT) < 0) {
		perror("e131_bind");
		return -1;
	}

	// join the socket to multicast group for universe universe on the default network interface
	// ifindex = 0:default interface
	if (e131_multicast_join_iface(sockfd, universe, 0) < 0) {
		perror("e131_multicast_join_iface");
		return -1;
	}
	return sockfd;
}