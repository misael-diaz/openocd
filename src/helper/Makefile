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

$(LOG_O): $(LOG_C)
	$(CC) $(CCOPT) -c $(LOG_C) -o $(LOG_O)

$(UTIL_O): $(UTIL_C)
	$(CC) $(CCOPT) -c $(UTIL_C) -o $(UTIL_O)

$(JEP106_O): $(JEP106_C)
	$(CC) $(CCOPT) -c $(JEP106_C) -o $(JEP106_O)

$(JIM_NVP_O): $(JIM_NVP_C)
	$(CC) $(CCOPT) -c $(JIM_NVP_C) -o $(JIM_NVP_O)

$(FILEIO_O): $(FILEIO_C)
	$(CC) $(CCOPT) -c $(FILEIO_C) -o $(FILEIO_O)

$(OPTIONS_O): $(OPTIONS_C)
	$(CC) $(CCOPT) -c $(OPTIONS_C) -o $(OPTIONS_O)

$(BINARYBUFFER_O): $(BINARYBUFFER_C)
	$(CC) $(CCOPT) -c $(BINARYBUFFER_C) -o $(BINARYBUFFER_O)

$(REPLACEMENTS_O): $(REPLACEMENTS_C)
	$(CC) $(CCOPT) -c $(REPLACEMENTS_C) -o $(REPLACEMENTS_O)

$(CONFIGURATION_O): $(CONFIGURATION_C)
	$(CC) $(CCOPT) -c $(CONFIGURATION_C) -o $(CONFIGURATION_O)

$(TIME_SUPPORT_COMMON_O): $(TIME_SUPPORT_COMMON_C)
	$(CC) $(CCOPT) -c $(TIME_SUPPORT_COMMON_C) -o $(TIME_SUPPORT_COMMON_O)

$(TIME_SUPPORT_O): $(TIME_SUPPORT_C)
	$(CC) $(CCOPT) -c $(TIME_SUPPORT_C) -o $(TIME_SUPPORT_O)

clean:
	rm -f $(OBJS)
