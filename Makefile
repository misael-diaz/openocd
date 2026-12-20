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

export CC
export CCOPT

#all: source experimental
all: experimental

source:
	@$(MAKE) -C src 
experimental:
	@$(MAKE) -C expt
clean:
	@$(MAKE) -C src clean
	@$(MAKE) -C expt clean
