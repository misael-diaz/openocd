// SPDX-License-Identifier: GPL-2.0-or-later

// Copyright (C) 2026 by Misael Díaz-Maldonado

/*
#include <libusb-1.0/libusb.h>
*/
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// NOTE use these defines in place of booleans
#define SWD_ISREADONLY 1
#define SWD_ISAP 1

#define SWD_MODE_ENABLED 1

enum error {
	ERROR_OK = 0,
	ERROR_FAIL
};

enum swd_command_shift {
	SWD_SHF_START = 0,
	SWD_SHF_AP,
	SWD_SHF_RDONLY,
	SWD_SHF_A32,
	SWD_SHF_PARITY,
	SWD_SHF_STOP,
	SWD_SHF_PARK
};

enum swd_command_bits {
	SWD_CMD_START = (1 << SWD_SHF_START),
	SWD_CMD_AP = (1 << SWD_SHF_AP),
	SWD_CMD_RDONLY = (1 << SWD_SHF_RDONLY),
	SWD_CMD_A32 = (1 << SWD_SHF_A32),
	SWD_CMD_PARITY = (1 << SWD_SHF_PARITY),
	SWD_CMD_STOP = (1 << SWD_SHF_STOP),
	SWD_CMD_PARK = (1 << SWD_SHF_PARK)
};

static uint32_t partity_u32(uint32_t x)
{
	x ^= x >> 16;
	x ^= x >> 8;
	x ^= x >> 4;
	x ^= x >> 2;
	x ^= x >> 1;
	return (x & 1);
}

// NOTE: instead of counting on providing a valid register number `regnum' we check it
// and that's why we have changed the signature of this function
static int swd_command(
	uint8_t * const cmd,
	uint8_t is_read,
	uint8_t is_ap,
	uint8_t regnum
) {
	if (0xc < regnum) {
		fprintf(stderr, "%s", "swd_command: invalid register number\n");
		return ERROR_FAIL;
	}

	*cmd = ((regnum & 0xc) << 1);

	if (is_ap) {
		*cmd |= SWD_CMD_AP;
	}

	if (is_read) {
		*cmd |= SWD_CMD_RDONLY;
	}

	if (partity_u32(*cmd)) {
		*cmd |= SWD_CMD_PARITY;
	}

	return ERROR_OK;
}

// TODO: consider putting all the globals in the context data structure
// NOTE: We don't need a `struct command_context' because we don't use tcl scripts, so here  we put whatever we need. For now our context has the SWD driver so that we won't need to use a global adapter driver, which is something that openocd developers also want to avoid.
struct context {
	struct swd_driver *swd;
	int swd_mode;
};

// TODO: add the init, read, and write SWD operations (implemented in drivers/cmsis-dap.c)
struct swd_driver {
	int (*init)(struct context * const ctx);
	int (*read)(uint8_t cmd, uint32_t * const value);
	int (*write)(uint8_t cmd, uint32_t value);
};

// TODO register transport
struct transport {
	struct transport *next;
	char const * const name;
	int (*init)(struct context * const ctx);
	int (*select)(struct context * const ctx);
};

// TODO: add required fields to this data structure
struct adapter_driver {
	char const * const name;
	char const * const * const transports;
};

static int cmsis_dap_swd_init(struct context * const ctx)
{
	ctx->swd_mode = SWD_MODE_ENABLED;
	return ERROR_OK;
}

// TODO: add cmsis_dap_swd_queue_cmd code
static int cmsis_dap_swd_queue_cmd(void)
{
	return ERROR_FAIL;
}

// NOTE: ap_delay_clk is not referenced in the original implementation and so we omit it from the argument list
static int cmsis_dap_swd_read(
		uint8_t cmd,
		uint32_t * const value
) {
	int rc = ERROR_OK;
	if (SWD_CMD_RDONLY != (cmd & SWD_CMD_RDONLY)) {
		fprintf(stderr, "%s", "cmsis_dap_swd_read: invalid command bits\n");
		return ERROR_FAIL;
	}

	rc = cmsis_dap_swd_queue_cmd();
	if (ERROR_OK != rc) {
		fprintf(stderr, "%s", "cmsis_dap_swd_read: failed to queue swd command\n");
		return rc;
	}

	return ERROR_OK;
}


static int cmsis_dap_swd_write(
		uint8_t cmd,
		uint32_t value
) {
	int rc = ERROR_OK;
	if (SWD_CMD_RDONLY == (cmd & SWD_CMD_RDONLY)) {
		fprintf(stderr, "%s", "cmsis_dap_swd_write: invalid command bits\n");
		return ERROR_FAIL;
	}

	rc = cmsis_dap_swd_queue_cmd();
	if (ERROR_OK != rc) {
		fprintf(stderr, "%s", "cmsis_dap_swd_write: failed to queue swd command\n");
		return rc;
	}

	return ERROR_OK;
}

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

// TODO add the read/write checks for SWD
static int swd_select(struct context * const ctx) {

	int rc = ERROR_OK;
	if (!ctx) {
		char const * const msg = "swd_select: missing context\n";
		fprintf(stderr, "%s", msg);
		return ERROR_FAIL;
	}
	else if (!ctx->swd) {
		char const * const msg = "swd_select: missing SWD driver\n";
		fprintf(stderr, "%s", msg);
		return ERROR_FAIL;
	}
	else if (!ctx->swd->init) {
		char const * const msg = "swd_select: missing SWD operation init\n";
		fprintf(stderr, "%s", msg);
		return ERROR_FAIL;
	}
	else if (!ctx->swd->read) {
		char const * const msg = "swd_select: missing SWD operation read\n";
		fprintf(stderr, "%s", msg);
		return ERROR_FAIL;
	}
	else if (!ctx->swd->write) {
		char const * const msg = "swd_select: missing SWD operation write\n";
		fprintf(stderr, "%s", msg);
		return ERROR_FAIL;
	}

	struct swd_driver *swd = ctx->swd;
	rc = swd->init(ctx);
	if (ERROR_OK != rc) {
		char const * const msg = "swd_select: failed to initialize SWD driver\n";
		fprintf(stderr, "%s", msg);
		return rc;
	}

	return rc;
}

// SWD is initialized with the DAP and so we have nothing to do here
static int swd_init(struct context * const ctx) {
	return ERROR_OK;
}

static struct transport swd_transport = {
	.name = "swd",
	.select = swd_select,
	.init = swd_init
};
static struct transport *transports = NULL;
static struct adapter_driver *adapter_driver = NULL;
static char const * const *allowed_transports = NULL;

static int transport_register(
	struct transport * const transport
) {
	if (!transport->init) {
		char const * const msg = "transport %s requires an init procedure";
		fprintf(stderr, msg, transport->name);
		return ERROR_FAIL;
	}

	if (!transport->select) {
		char const * const msg = "transport %s requires an select procedure";
		fprintf(stderr, msg, transport->name);
		return ERROR_FAIL;
	}

	for (struct transport const *t = transports; t; t->next) {
		if (!strcmp(t->name, transport->name)) {
			char const * const msg = "transport %s had been registered";
			fprintf(stderr, msg, transport->name);
			return ERROR_FAIL;
		}
	}

	transport->next = transports;
	transports = transport;
	fprintf(stdout, "transport %s has been registered\n", transport->name);
	return ERROR_OK;
}

// TODO: add the code that registers transports and then add the code to select it
static int transport_select(
	struct context * const ctx,
	char const * const name_transport
) {
	int rc = ERROR_OK;
	if (!transports) {
		fprintf(stderr, "%s", "no transports have been registered\n");
		return ERROR_FAIL;
	}

	for (struct transport const *t = transports; t; t->next) {
		if (!strcmp(t->name, name_transport)) {
			rc = t->select(ctx);
			if (ERROR_OK != rc) {
				char const * const msg = (
					"transport_select: "
					"failed to select %s transport\n"
				);
				fprintf(stderr, msg, name_transport);
				return rc;
			}
			return ERROR_OK;
		}
	}

	fprintf(stderr, "transport %s has not been registered\n", name_transport);
	return ERROR_FAIL;
}

// TODO: select SWD transport
static int allow_transports(
	struct context * const ctx,
	char const * const * const transports
) {
	int rc = ERROR_OK;
	char const * const swd_transport = "swd";
	if (allowed_transports /* || session */) {
		fprintf(stderr, "%s", "attempt to modify immutable allowed transports\n");
		return ERROR_FAIL;
	}

	allowed_transports = transports;
	rc = transport_select(ctx, swd_transport);
	if (ERROR_OK != rc) {
		char const * const msg = "allow_transports: failed to select %s transport\n";
		fprintf(stderr, msg, swd_transport);
		return rc;
	}

	return rc;
}

int handle_adapter_driver_command(
	struct context * const ctx,
	char const * const name_adapter_driver
) {
	int const length = sizeof(adapter_drivers) / sizeof(adapter_drivers[0]) - 1;
	for (int i = 0; i != length; ++i) {
		if (!strcmp(adapter_drivers[i]->name, name_adapter_driver)) {
			fprintf(stdout, "using adapter-driver %s\n", name_adapter_driver);
			adapter_driver = adapter_drivers[i];
			return allow_transports(ctx, adapter_driver->transports);
		}
	}

	fprintf(stderr, "adapter-driver %s not found\n", name_adapter_driver);
	return ERROR_FAIL;
}

int main(void)
{
	int rc = ERROR_OK;
	struct swd_driver swd = {};
	swd.init = cmsis_dap_swd_init;
	swd.read = cmsis_dap_swd_read;
	swd.write = cmsis_dap_swd_write;
	struct context ctx = {};
	ctx.swd = &swd;
	rc = transport_register(&swd_transport);
	if (ERROR_OK != rc) {
		exit(EXIT_FAILURE);
	}
	// openocd-command: adapter driver cmsis-dap
	rc = handle_adapter_driver_command(&ctx, "cmsis-dap");
	return 0;
}
