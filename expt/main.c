// SPDX-License-Identifier: GPL-2.0-or-later

// Copyright (C) 2026 by Misael Díaz-Maldonado

/*
#include <libusb-1.0/libusb.h>
*/
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define CSW_AHB_HPROT1 (1UL << 25)
#define CSW_AHB_MASTER_DEBUG (1UL << 29)
#define CSW_DBGSWENABLE (1UL << 31)
#define CSW_AHB_DEFAULT (		\
	(CSW_AHB_HPROT1) | 		\
	(CSW_AHB_MASTER_DEBUG) | 	\
	(CSW_DBGSWENABLE) 		\
)

#define DP_APSEL_INVALID 0xf00
#define MEM_AP_REG_CFG_INVALID 0xfffffff8

// NOTE use these defines in place of booleans
#define SWD_ISREADONLY 1
#define SWD_ISAP 1

#define SWD_MODE_ENABLED 1

#define CHIP "nrf52"
#define TAPNAME "cpu"
#define TAP_DOTTED_NAME (CHIP "." TAPNAME)
#define DAP_DOTTED_NAME (CHIP ".dap")
#define WORKAREA_SIZE 0x4000
#define CPU_TAP_ID 0x2ba01477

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

static uint8_t parity_check(uint8_t x)
{
	x ^= (x >> 4);
	x ^= (x >> 2);
	x ^= (x >> 1);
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

	if (parity_check(*cmd)) {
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

struct jtag_tap {
	char const * const chip;
	char const * const tapname;
	char const * const dotted_name;
	uint32_t const * const expected_ids;
	int const expected_ids_cnt;
	bool enabled;
};

struct list_head {
        struct list_head *next, *prev;
};

struct adiv5_ap {
	struct adiv5_dap *dap;
	uint64_t apsel; // an_num->apsel
	uint32_t csw_default;
	uint32_t memaccess_tck;
	uint32_t tar_autoincr_block;
	uint32_t cfg_reg;
	uint32_t refcount;
	bool config_ap_never_release;
};

// TODO: probably requires other fields that have excluded from the original opencod `struct adiv5_dap` definition and so you must investigate further and add them as needed
struct adiv5_dap {
	struct dap_ops const *ops;
	struct jtag_tap *tap;
	uint32_t *last_read;
	struct list_head cmd_journal;
	struct list_head cmd_pool;
	struct adiv5_ap ap;
	size_t cmd_pool_size;
	uint64_t select;
	uint32_t adi_version;
	uint32_t multidrop_targetsel;
	uint8_t ack;
	bool do_reconnect;
	bool const multidrop_dp_id_valid;
	bool const multidrop_instance_id_valid;
};

struct arm_dap_object {
        struct list_head lh;
        char const * const name;
        const struct swd_driver const * const swd;
        struct adiv5_dap dap;
};

static struct list_head daps = {
	.prev = &daps,
	.next = &daps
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

int jtag_tap_init(
	struct jtag_tap * const tap
) {
	char const * const msg = "Creating New Tap, Chip: %s, Tap: %s, Dotted: %s\n";
	fprintf(stdout, msg, tap->chip, tap->tapname, tap->dotted_name);
	// TODO add the code needed for SWD transport
	tap->enabled = true;
	return ERROR_OK;
}

int main(void)
{
	int rc = ERROR_OK;
	char const * const chip = CHIP;
	char const * const tapname = TAPNAME;
	char const * const dotted_name = TAP_DOTTED_NAME;
	uint32_t const expected_ids[] = {
		CPU_TAP_ID
	};
	int const sz_workarea = WORKAREA_SIZE;
	int const cpu_tap_id = CPU_TAP_ID;
	struct swd_driver swd = {};
	swd.init = cmsis_dap_swd_init;
	swd.read = cmsis_dap_swd_read;
	swd.write = cmsis_dap_swd_write;
	struct context ctx = {};
	ctx.swd = &swd;
	struct jtag_tap tap = {
		.chip = chip,
		.tapname = tapname,
		.dotted_name = dotted_name,
		.expected_ids = expected_ids,
		.expected_ids_cnt = 1,
		.enabled = false
	};

	// only the -chain-position is provided in the command-line so we know that we don't have multidrop DAP
	struct arm_dap_object arm = {
		.name = DAP_DOTTED_NAME,
		.swd = &swd,
		.dap = {
			.multidrop_dp_id_valid = false,
			.multidrop_instance_id_valid = false
		}
	};
	rc = transport_register(&swd_transport);
	if (ERROR_OK != rc) {
		exit(EXIT_FAILURE);
	}
	// openocd-command: adapter driver cmsis-dap
	rc = handle_adapter_driver_command(&ctx, "cmsis-dap");
	if (ERROR_OK != rc) {
		exit(EXIT_FAILURE);
	}

	// swd newdap chipname tag
	rc = jtag_tap_init(&tap);
	if (ERROR_OK != rc) {
		exit(EXIT_FAILURE);
	}

	// dap create dapname -chain-position chipname
	// dap_instance_init() NOTE: for now we don't use an array of APs
	arm.dap.ap.dap = &arm.dap;
	arm.dap.ap.apsel = DP_APSEL_INVALID;
	arm.dap.ap.memaccess_tck = 0xff;
	arm.dap.ap.tar_autoincr_block = (1 << 10);
	arm.dap.ap.csw_default = CSW_AHB_DEFAULT;
	arm.dap.ap.cfg_reg = MEM_AP_REG_CFG_INVALID;
	arm.dap.ap.refcount = 0;
	arm.dap.ap.config_ap_never_release = false;
	arm.dap.cmd_journal.prev = &arm.dap.cmd_journal;
	arm.dap.cmd_journal.next = &arm.dap.cmd_journal;
	arm.dap.cmd_pool.prev = &arm.dap.cmd_pool;
	arm.dap.cmd_pool.next = &arm.dap.cmd_pool;

	// dap_configure() would get a reference to our tap
	arm.dap.tap = &tap;
	// dap_check_config() would check the number of non-multidrop DAPs but we only have one DAP so we don't need to replicate the code here
	// IMPORTANT:
	// DAP instances have commands associated to them and so we must bear that in mind in case we see any of those being called in a tcl script or C code. The name of the command is the DAP dotted-name CHIPNAME.DAP

	// TODO: link the DAP to the daps linked-list even if we know that we will only have one element in that list
	daps.next = &arm.lh;
	daps.prev = &arm.lh;
	arm.lh.prev = &daps;
	arm.lh.next = &daps;

	// runtime endian test inspired by quake2
	union {
		uint16_t data;
		struct {
			uint8_t lo;
			uint8_t hi;
		};
	} const le_test = {
		.data = 7
	};

	if ((7 == le_test.lo) && (0 == le_test.hi)) {
		fprintf(stdout, "%s", "LE\n"); // Little Endian
	}
	else {
		fprintf(stdout, "%s", "BE\n"); // Big Endian
	}
	return 0;
}

// NOTES
// swd newdap command call stack:
//
// 	jim_jtag_newtap -> jim_newtap_cmd -> jtag_tap_init
//
// the functions preceeding jtag_tap_init mostly populate the
// `struct jtag_tap` fields dynamically, meaning that they perform
// memory allocations and duplicate strings. We don't need to do that
// because we are compiling the source and we already know what those
// values are. By doing this we have dropped the need for tcl interpreter
// and for doing those memory allocations. Better yet we are referencing
// readonly data so that we cannot change it by mistake later down the
// road.

// DAP
// TODO read code, call stack: jim_dap_create -> dap_create
// NOTE
// the dap_create function relies heavily on jimtcl code to
// parse the command-line arguments
//
// noticed that dap_configure() will execute the CFG_CHAIN_POSITION codeblock because we are passing the -chain-position cli argument and so that's what you need to read in more detail. In the end all that code all that it does is get a reference of the `struct jtag_tap` that we have just created into the `dap` field  of type `struct adiv5_dap` of the `struct arm_dap_object` structure.
