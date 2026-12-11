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

all: flashing helping transporting jtaging

flashing:
	@$(MAKE) -C flash 
helping:
	@$(MAKE) -C helper 
transporting:
	@$(MAKE) -C transport
jtaging:
	@$(MAKE) -C jtag
clean:
	@$(MAKE) -C flash clean
	@$(MAKE) -C helper clean
	@$(MAKE) -C transport clean
	@$(MAKE) -C jtag clean
