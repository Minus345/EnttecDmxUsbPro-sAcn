.PHONY: all sAcnReceiver clean

CC = gcc
CFLAGS = -Wall -Werror -I.
SRC_DIR := src
BUILD_DIR := build
LIBE131_DIR := libe131

all: main

sAcnReceiver: $(BUILD_DIR)/sAcnReceiver.o $(BUILD_DIR)/libe131.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/sAcnReceiver.o: $(SRC_DIR)/sAcnReceiver.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/libe131.o: $(LIBE131_DIR)/e131.c $(LIBE131_DIR)/e131.h
	$(CC) $(CFLAGS) -c $< -o $@

main: $(BUILD_DIR)/main.o
	$(CC) $(CFLAGS) $^ -lftdi1 -lusb-1.0 -o $@

$(BUILD_DIR)/main.o: $(SRC_DIR)/main.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f main sAcnReceiver $(BUILD_DIR)/*.o