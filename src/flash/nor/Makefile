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

all: $(OBJS)

$(NRF5_O): $(NRF5_C)
	$(CC) $(CCOPT) -c $(NRF5_C) -o $(NRF5_O)

$(TCL_O): $(TCL_C)
	$(CC) $(CCOPT) -c $(TCL_C) -o $(TCL_O)

$(VIRTUAL_O): $(VIRTUAL_C)
	$(CC) $(CCOPT) -c $(VIRTUAL_C) -o $(VIRTUAL_O)

$(CORE_O): $(CORE_C)
	$(CC) $(CCOPT) -c $(CORE_C) -o $(CORE_O)

clean:
	rm -f $(OBJS)
