/*
 * Copyright (c) 2026 Alexandre Bailon
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef NILUS_VALVE_H
#define NILUS_VALVE_H

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/sys/slist.h>

struct nilus_valve;

typedef void (*nilus_valve_cb_t)(struct nilus_valve *valve, bool is_open, uint8_t aperture,
				 void *user_data);

struct nilus_valve_cb {
	sys_snode_t node;
	nilus_valve_cb_t cb;
	void *user_data;
};

struct nilus_valve_ops {
	int (*open)(struct nilus_valve *valve);
	int (*close)(struct nilus_valve *valve);
	int (*set_aperture)(struct nilus_valve *valve, uint8_t aperture);
	int (*get_state)(struct nilus_valve *valve, bool *is_open);
	int (*get_aperture)(struct nilus_valve *valve, uint8_t *aperture);
};

struct nilus_valve {
	const struct nilus_valve_ops *ops;
	sys_slist_t callbacks;
};

int nilus_valve_open(struct nilus_valve *valve);
int nilus_valve_close(struct nilus_valve *valve);
int nilus_valve_set_aperture(struct nilus_valve *valve, uint8_t aperture);
int nilus_valve_get_state(struct nilus_valve *valve, bool *is_open);
int nilus_valve_get_aperture(struct nilus_valve *valve, uint8_t *aperture);
int nilus_valve_register_cb(struct nilus_valve *valve, struct nilus_valve_cb *entry);
int nilus_valve_unregister_cb(struct nilus_valve *valve, struct nilus_valve_cb *entry);

#endif /* NILUS_VALVE_H */
