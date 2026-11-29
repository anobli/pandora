/*
 * Copyright (c) 2026 Alexandre Bailon
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <stdbool.h>

#include <zephyr/ztest.h>

#include <nilus/valve.h>

struct fake_valve {
	struct nilus_valve nilus; /* must be first */
	bool is_open;
	uint8_t aperture;
	int force_ret; /* non-zero: every op fails with this instead */
};

static int fake_open(struct nilus_valve *v)
{
	struct fake_valve *fv = (struct fake_valve *)v;

	if (fv->force_ret) {
		return fv->force_ret;
	}
	fv->is_open = true;
	fv->aperture = 100;
	return 0;
}

static int fake_close(struct nilus_valve *v)
{
	struct fake_valve *fv = (struct fake_valve *)v;

	if (fv->force_ret) {
		return fv->force_ret;
	}
	fv->is_open = false;
	fv->aperture = 0;
	return 0;
}

static int fake_set_aperture(struct nilus_valve *v, uint8_t aperture)
{
	struct fake_valve *fv = (struct fake_valve *)v;

	if (fv->force_ret) {
		return fv->force_ret;
	}
	fv->aperture = aperture;
	fv->is_open = aperture > 0;
	return 0;
}

static int fake_get_state(struct nilus_valve *v, bool *is_open)
{
	*is_open = ((struct fake_valve *)v)->is_open;
	return 0;
}

static int fake_get_aperture(struct nilus_valve *v, uint8_t *aperture)
{
	*aperture = ((struct fake_valve *)v)->aperture;
	return 0;
}

static const struct nilus_valve_ops fake_valve_ops = {
	.open = fake_open,
	.close = fake_close,
	.set_aperture = fake_set_aperture,
	.get_state = fake_get_state,
	.get_aperture = fake_get_aperture,
};

static void fake_valve_init(struct fake_valve *fv)
{
	fv->nilus.ops = &fake_valve_ops;
	sys_slist_init(&fv->nilus.callbacks);
	fv->is_open = false;
	fv->aperture = 0;
	fv->force_ret = 0;
}

ZTEST(nilus_valve, test_open_close)
{
	struct fake_valve fv;
	bool is_open;

	fake_valve_init(&fv);

	zassert_equal(nilus_valve_open(&fv.nilus), 0);
	zassert_equal(nilus_valve_get_state(&fv.nilus, &is_open), 0);
	zassert_true(is_open);

	zassert_equal(nilus_valve_close(&fv.nilus), 0);
	zassert_equal(nilus_valve_get_state(&fv.nilus, &is_open), 0);
	zassert_false(is_open);
}

ZTEST(nilus_valve, test_set_aperture)
{
	struct fake_valve fv;
	uint8_t aperture;

	fake_valve_init(&fv);

	zassert_equal(nilus_valve_set_aperture(&fv.nilus, 42), 0);
	zassert_equal(nilus_valve_get_aperture(&fv.nilus, &aperture), 0);
	zassert_equal(aperture, 42);
}

ZTEST(nilus_valve, test_set_aperture_rejects_out_of_range)
{
	struct fake_valve fv;

	fake_valve_init(&fv);

	zassert_equal(nilus_valve_set_aperture(&fv.nilus, 101), -EINVAL);
}

ZTEST(nilus_valve, test_ops_failure_propagates)
{
	struct fake_valve fv;

	fake_valve_init(&fv);
	fv.force_ret = -EIO;

	zassert_equal(nilus_valve_open(&fv.nilus), -EIO);
}

struct cb_record {
	bool fired;
	bool is_open;
	uint8_t aperture;
};

static void test_cb(struct nilus_valve *valve, bool is_open, uint8_t aperture, void *user_data)
{
	struct cb_record *rec = user_data;

	ARG_UNUSED(valve);
	rec->fired = true;
	rec->is_open = is_open;
	rec->aperture = aperture;
}

ZTEST(nilus_valve, test_callback_fires_on_success)
{
	struct fake_valve fv;
	struct cb_record rec = { 0 };
	struct nilus_valve_cb entry = { .cb = test_cb, .user_data = &rec };

	fake_valve_init(&fv);
	zassert_equal(nilus_valve_register_cb(&fv.nilus, &entry), 0);

	nilus_valve_open(&fv.nilus);

	zassert_true(rec.fired);
	zassert_true(rec.is_open);
	zassert_equal(rec.aperture, 100);
}

ZTEST(nilus_valve, test_callback_skipped_on_failure)
{
	struct fake_valve fv;
	struct cb_record rec = { 0 };
	struct nilus_valve_cb entry = { .cb = test_cb, .user_data = &rec };

	fake_valve_init(&fv);
	fv.force_ret = -EIO;
	zassert_equal(nilus_valve_register_cb(&fv.nilus, &entry), 0);

	zassert_equal(nilus_valve_open(&fv.nilus), -EIO);
	zassert_false(rec.fired);
}

ZTEST(nilus_valve, test_unregister_stops_callback)
{
	struct fake_valve fv;
	struct cb_record rec = { 0 };
	struct nilus_valve_cb entry = { .cb = test_cb, .user_data = &rec };

	fake_valve_init(&fv);
	zassert_equal(nilus_valve_register_cb(&fv.nilus, &entry), 0);
	zassert_equal(nilus_valve_unregister_cb(&fv.nilus, &entry), 0);

	nilus_valve_open(&fv.nilus);
	zassert_false(rec.fired);
}

ZTEST(nilus_valve, test_null_args_rejected)
{
	bool is_open;

	zassert_equal(nilus_valve_open(NULL), -EINVAL);
	zassert_equal(nilus_valve_close(NULL), -EINVAL);
	zassert_equal(nilus_valve_get_state(NULL, &is_open), -EINVAL);
}

ZTEST_SUITE(nilus_valve, NULL, NULL, NULL, NULL, NULL);
