/* Language-independent ordered key storage; adapters own key semantics. */
#include "keymap.h"
#include "lru.h"
#include <stdlib.h>

static Value create(Value context, Value args) {
  (void)context;
  return km_new(zx_get(args, 0), zx_get(args, 1));
}

static Value lookup(Value context, Value args) {
  (void)context;
  return km_lookup(zx_get(args, 0), zx_get(args, 1));
}

static Value put(Value context, Value args) {
  (void)context;
  return km_assign(zx_get(args, 0), zx_get(args, 1), zx_get(args, 2), 0);
}

static Value erase(Value context, Value args) {
  (void)context;
  return km_erase(zx_get(args, 0), zx_get(args, 1));
}

static Value clear(Value context, Value args) {
  (void)context;
  km_clear(zx_get(args, 0));
  return zx_null();
}

static Value copy(Value context, Value args) {
  (void)context;
  return km_copy(zx_get(args, 0));
}

static Value entries(Value context, Value args) {
  (void)context;
  Value order = zx_get(zx_get(args, 0), "order"), result = zx_array();
  for (size_t i = 0; i < (size_t)zx_length(order); i++) {
    Value entry = zx_get(order, i);
    if (zx_truth(zx_get(entry, "live"))) {
      zx_method(result, "push", zx_list(zx_get(entry, "key"), zx_get(entry, "value")));
    }
  }
  return result;
}

static Value size(Value context, Value args) {
  (void)context;
  return zx_get(zx_get(args, 0), "size");
}

static Value recent_slots(Value context, Value args) {
  (void)context;
  Value input = zx_get(args, 0), cap = zx_get(args, 1), hit = zx_get(args, 2);
  if (!zxv_is_array(input) || !zxv_is_number(cap) || !zxv_is_number(hit)) {
    return zx_null();
  }
  double limit = zx_number(cap), index = zx_number(hit), length = zxv_length(input);
  if (!(limit >= 1 && limit <= 2147483647 && limit == (size_t)limit &&
        length <= limit && length < SIZE_MAX / sizeof(size_t) &&
        (index == -1 || (index >= 0 && index < length && index == (size_t)index)))) {
    return zx_null();
  }
  size_t used = (size_t)length, capacity = (size_t)limit;
  size_t *order = malloc((used + 1) * sizeof *order);
  unsigned char *seen = calloc(used + 1, 1);
  if (!order || !seen) {
    free(order);
    free(seen);
    zxv_throw(zxv_string("Unable to allocate recency order"));
  }
  for (size_t i = 0; i < used; i++) {
    Value item = zx_get(input, i);
    double n = zxv_is_number(item) ? zx_number(item) : -1;
    if (!(n >= 0 && n < length && n == (size_t)n) || seen[(size_t)n]) {
      free(order);
      free(seen);
      return zx_null();
    }
    order[i] = (size_t)n;
    seen[order[i]] = 1;
  }
  free(seen);
  zx_records_lru_touch(order, used, capacity, index == -1 ? capacity : (size_t)index);
  if (index == -1 && used < capacity) {
    used++;
  }
  Value result = zx_array();
  for (size_t i = 0; i < used; i++) {
    zxv_append(result, zxv_number(order[i]));
  }
  free(order);
  return result;
}

static void zx_module_init(void) {
  zxv_type_source(
      "export declare const recentSlots: (order: number[], capacity: number, slot: "
      "number) => number[] | null;\n"
      "export interface Lookup { readonly found: boolean; readonly key: any; "
      "readonly value: any; }\n"
      "export interface KeyMap { readonly size: number; }\n"
      "export declare const create: (hash: (key: any) => number | bigint, "
      "equal: (stored: any, key: any) => boolean) => KeyMap;\n"
      "export declare const lookup: (map: KeyMap, key: any) => Lookup;\n"
      "export declare const put: (map: KeyMap, key: any, value: any) => Lookup;\n"
      "export declare const erase: (map: KeyMap, key: any) => Lookup;\n"
      "export declare const clear: (map: KeyMap) => void;\n"
      "export declare const copy: (map: KeyMap) => KeyMap;\n"
      "export declare const entries: (map: KeyMap) => any[][];\n"
      "export declare const size: (map: KeyMap) => number;\n");
  zxv_export("create", zxv_bind(create, zx_null()));
  zxv_export("lookup", zxv_bind(lookup, zx_null()));
  zxv_export("put", zxv_bind(put, zx_null()));
  zxv_export("erase", zxv_bind(erase, zx_null()));
  zxv_export("clear", zxv_bind(clear, zx_null()));
  zxv_export("copy", zxv_bind(copy, zx_null()));
  zxv_export("entries", zxv_bind(entries, zx_null()));
  zxv_export("recentSlots", zxv_bind(recent_slots, zx_null()));
  zxv_export("size", zxv_bind(size, zx_null()));
}
