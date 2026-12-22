// SPDX-License-Identifier: GPL-2.0-or-later

// Copyright (C) 2026 by Misael Díaz-Maldonado

/*
#include <libusb-1.0/libusb.h>
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum error {
	ERROR_OK = 0,
	ERROR_FAIL
};

// TODO: add required fields to this data structure
struct adapter_driver {
	char const * const name;
	char const * const * const transports;
};

static char const * const cmsis_dap_transports[] = {
	"swd",
	"jtag",
	NULL
};

static struct adapter_driver cmsis_dap_adapter_driver = {
	.name = "cmsis-dap",
	.transports = cmsis_dap_transports
};

static struct adapter_driver *adapter_drivers[] = {
	&cmsis_dap_adapter_driver,
	NULL
};

static struct adapter_driver *adapter_driver = NULL;
static char const * const *allowed_transports = NULL;

// TODO: select SWD transport
static int allow_transports(
		char const * const * const transports
) {
	if (allowed_transports /* || session */) {
		fprintf(stderr, "%s", "attempt to modify immutable allowed transports\n");
		return ERROR_FAIL;
	}

	allowed_transports = transports;
	return ERROR_OK;
}

int handle_adapter_driver_command(
	char const * const name_adapter_driver
) {
	int const length = sizeof(adapter_drivers) / sizeof(adapter_drivers[0]) - 1;
	for (int i = 0; i != length; ++i) {
		if (!strcmp(adapter_drivers[i]->name, name_adapter_driver)) {
			fprintf(stdout, "using adapter-driver %s\n", name_adapter_driver);
			adapter_driver = adapter_drivers[i];
			return allow_transports(adapter_driver->transports);
		}
	}

	fprintf(stderr, "adapter-driver %s not found\n", name_adapter_driver);
	return ERROR_FAIL;
}

int main(void)
{
	int rc = 0;
	// openocd-command: adapter driver cmsis-dap
	rc = handle_adapter_driver_command("cmsis-dap");
	return 0;
}
