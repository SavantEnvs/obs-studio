/* Scene collections / profiles / service lists are loaded with obs_data_create_from_json. */
#include "fuzz_common.h"
#include "obs-data.h"

static void walk(obs_data_t *d, int depth)
{
	if (depth > 16)
		return;
	for (obs_data_item_t *it = obs_data_first(d); it; obs_data_item_next(&it)) {
		const char *name = obs_data_item_get_name(it);
		(void)name;
		switch (obs_data_item_gettype(it)) {
		case OBS_DATA_STRING:
			(void)obs_data_item_get_string(it);
			break;
		case OBS_DATA_NUMBER:
			(void)obs_data_item_get_int(it);
			(void)obs_data_item_get_double(it);
			break;
		case OBS_DATA_BOOLEAN:
			(void)obs_data_item_get_bool(it);
			break;
		case OBS_DATA_OBJECT: {
			obs_data_t *o = obs_data_item_get_obj(it);
			if (o) {
				walk(o, depth + 1);
				obs_data_release(o);
			}
			break;
		}
		case OBS_DATA_ARRAY: {
			obs_data_array_t *a = obs_data_item_get_array(it);
			size_t n = obs_data_array_count(a);
			for (size_t i = 0; i < n && i < 64; i++) {
				obs_data_t *o = obs_data_array_item(a, i);
				if (o) {
					walk(o, depth + 1);
					obs_data_release(o);
				}
			}
			obs_data_array_release(a);
			break;
		}
		default:
			break;
		}
	}
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	obs_data_t *d = obs_data_create_from_json(s);
	if (d) {
		walk(d, 0);
		(void)obs_data_get_json(d);
		(void)obs_data_get_json_pretty(d);
		(void)obs_data_get_string(d, "name");
		(void)obs_data_get_int(d, "id");
		obs_data_t *copy = obs_data_create();
		obs_data_apply(copy, d);
		obs_data_apply(d, copy);
		(void)obs_data_get_last_json(copy);
		obs_data_release(copy);
		obs_data_release(d);
	}
	free(s);
	return 0;
}
