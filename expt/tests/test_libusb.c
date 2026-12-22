// SPDX-License-Identifier: GPL-2.0-or-later

// Copyright (C) 2026 by Misael Díaz-Maldonado

#include <libusb-1.0/libusb.h>
#include <stdio.h>
#include <stdlib.h>

#define LIBUSB_UNREF_DEVICES 1

int main()
{
	int rc = 0;
	int num_devices = 0;
	struct libusb_context *ctx = NULL;
	struct libusb_device **devices = NULL;
	rc = libusb_init(&ctx);
	if (rc) {
		fprintf(stderr, "%s\n", libusb_strerror(rc));
		exit(EXIT_FAILURE);
	}
	rc = libusb_get_device_list(ctx, &devices);
	if (rc < 0) {
		fprintf(stderr, "%s\n", libusb_strerror(rc));
		libusb_exit(ctx);
		exit(EXIT_FAILURE);
	}
	num_devices = rc;
	fprintf(stdout, "num-devices: %d\n", num_devices);
	for (int i = 0; i != num_devices; ++i) {
		struct libusb_device *device = devices[i];
		struct libusb_device_descriptor descriptor_device = {};
		struct libusb_device_handle *handle_device = NULL;
		char serial_device[1024] = {};
		rc = libusb_get_device_descriptor(device, &descriptor_device);
		if (rc) {
			fprintf(stderr, "device-descriptor-error: %s\n", libusb_strerror(rc));
			continue;
		}
		rc = libusb_open(device, &handle_device);
		if (rc) {
			fprintf(stderr, "device-open-error: %s\n", libusb_strerror(rc));
			continue;
		}
		if (descriptor_device.iSerialNumber > 0) {
			rc = libusb_get_string_descriptor_ascii(handle_device, descriptor_device.iSerialNumber, serial_device, sizeof(serial_device));
			if (rc) {
				fprintf(stderr, "device-serial-number-error %s\n", libusb_strerror(rc));
				continue;
			}
			fprintf(stdout, "serial: %s\n", serial_device);
		}
		libusb_close(handle_device);
	}

	libusb_free_device_list(devices, LIBUSB_UNREF_DEVICES);
	libusb_exit(ctx);
	return 0;
}

// API References:
// - the header might be sufficient: /usr/include/libusb-1.0/libusb.h
// - online API reference https://libusb.sourceforge.io/api-1.0/libusb_api.html
//
// NOTES:
// I was just experimenting with libusb to get a closer look at the workflow in
// src/jtag/drivers/cmsis_dap_usb_bulk.c. Not that I really needed to do this but
// more like I wanted to write some code.
//
// Found out that I would not get any serial numbers in my system first because of
// permissions and when I had them because of some unspecified error (when running
// as root). I was hoping to find something about that in the API reference but
// chances are that I would have to read the source code to find out. I am sure
// that it's possible to get that info in GNU/Linux through some other way maybe
// check the kernel documentation. It would be nice to find out though but I am
// not sure I have the time to do that.
