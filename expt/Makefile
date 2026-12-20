#!/usr/bin/make
#
# openocd-fork			November 21, 2026
#
# source: Makefile
# author: @misael-diaz
#
# Synopsis:
# Defines the Makefile for building the program with GNU make.
#
# Copyright (c) 2026 Misael Díaz-Maldonado
#
# This file is released under the GNU General Public License version 2 only
# as published by the Free Software Foundation.
#

include make-inc

all: $(MAIN_BIN)

$(MAIN_BIN): $(OBJS)
	$(CC) $(CCOPT) -L/usr/lib/x86_64-linux-gnu $(OBJS) -o $(MAIN_BIN) -lusb-1.0

$(MAIN_O): $(MAIN_C)
	$(CC) $(CCOPT) -c $(MAIN_C) -o $(MAIN_O)

clean:
	rm -f $(OBJS) $(MAIN_BIN)
