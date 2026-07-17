.PHONY: all sAcnReceiver clean

CC = gcc
CFLAGS = -Wall -Werror

all: main

sAcnReceiver: sAcnReceiver.o libe131.o
	$(CC) $(CFLAGS) $^ -o $@

sAcnReceiver.o: sAcnReceiver.c


libe131.o: libe131/e131.c libe131/e131.h
	$(CC) $(CFLAGS) -c $< -o $@

main: main.o
	$(CC) $(CFLAGS) $^ -lftdi1 -lusb-1.0 -o $@ 

main.o: main.c

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm main main.o sAcnReceiver sAcnReceiver.o libe131.o