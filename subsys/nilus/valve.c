/*
 * Copyright (c) 2026 Alexandre Bailon
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <stddef.h>
#include <zephyr/sys/util.h>
#include "nilus/valve.h"

static void fire_callbacks(struct nilus_valve *valve)
{
	sys_snode_t *node, *next_node;
	bool is_open = false;
	uint8_t aperture = 0;

	if (valve->ops->get_state) {
		valve->ops->get_state(valve, &is_open);
	}
	if (valve->ops->get_aperture) {
		valve->ops->get_aperture(valve, &aperture);
	}

	SYS_SLIST_FOR_EACH_NODE_SAFE(&valve->callbacks, node, next_node) {
		struct nilus_valve_cb *entry = CONTAINER_OF(node, struct nilus_valve_cb, node);
		entry->cb(valve, is_open, aperture, entry->user_data);
	}
}

int nilus_valve_open(struct nilus_valve *valve)
{
	int ret;

	if (!valve || !valve->ops || !valve->ops->open) {
		return -EINVAL;
	}

	ret = valve->ops->open(valve);
	if (ret == 0) {
		fire_callbacks(valve);
	}

	return ret;
}

int nilus_valve_close(struct nilus_valve *valve)
{
	int ret;

	if (!valve || !valve->ops || !valve->ops->close) {
		return -EINVAL;
	}

	ret = valve->ops->close(valve);
	if (ret == 0) {
		fire_callbacks(valve);
	}

	return ret;
}

int nilus_valve_set_aperture(struct nilus_valve *valve, uint8_t aperture)
{
	int ret;

	if (!valve || !valve->ops || !valve->ops->set_aperture) {
		return -EINVAL;
	}
	if (aperture > 100) {
		return -EINVAL;
	}

	ret = valve->ops->set_aperture(valve, aperture);
	if (ret == 0) {
		fire_callbacks(valve);
	}

	return ret;
}

int nilus_valve_get_state(struct nilus_valve *valve, bool *is_open)
{
	if (!valve || !valve->ops || !valve->ops->get_state || !is_open) {
		return -EINVAL;
	}

	return valve->ops->get_state(valve, is_open);
}

int nilus_valve_get_aperture(struct nilus_valve *valve, uint8_t *aperture)
{
	if (!valve || !valve->ops || !valve->ops->get_aperture || !aperture) {
		return -EINVAL;
	}

	return valve->ops->get_aperture(valve, aperture);
}

int nilus_valve_register_cb(struct nilus_valve *valve, struct nilus_valve_cb *entry)
{
	if (!valve || !entry || !entry->cb) {
		return -EINVAL;
	}

	sys_slist_append(&valve->callbacks, &entry->node);

	return 0;
}

int nilus_valve_unregister_cb(struct nilus_valve *valve, struct nilus_valve_cb *entry)
{
	if (!valve || !entry) {
		return -EINVAL;
	}

	if (!sys_slist_find_and_remove(&valve->callbacks, &entry->node)) {
		return -ENOENT;
	}

	return 0;
}
