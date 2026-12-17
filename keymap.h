#ifndef ZIRAN_RECORDS_KEYMAP_H
#define ZIRAN_RECORDS_KEYMAP_H
#include <stddef.h>
#include <stdint.h>
#include <zx.h>

/* Ordered open-addressed storage with injected integer hash and equality.
 * Hashes are retained per entry. The probe visits are observable when equality
 * invokes caller code. See CPython 3.13.5 Objects/dictobject.c (PSF license).
 * This core contains no Python types, names, errors, or callback conventions. */
static Value km_new(Value hash, Value equal) {
  return zx_props("slots", zx_array(), "capacity", zx(8), "usable", zx(5), "order",
                  zx_array(), "size", zx(0), "version", zx(0), "sequence", zx(0),
                  "hash", hash, "equal", equal);
}

static uint64_t km_hash_bits(Value hash) {
  Value text = zxv_to_string(hash);
  size_t count = (size_t)zx_length(text), i = 0;
  int negative = count && zxv_char_code(text, 0) == '-';
  if (negative) {
    i++;
  }
  uint64_t bits = 0;
  for (; i < count; i++) {
    bits = bits * 10 + (uint64_t)(zxv_char_code(text, (double)i) - '0');
  }
  return negative ? (uint64_t)0 - bits : bits;
}

static void km_changed(Value table, int delta) {
  zx_set(table, "size", zx_number(zx_get(table, "size")) + delta);
  zx_set(table, "version", zx_number(zx_get(table, "version")) + 1);
}

static Value km_find(Value table, Value key, Value hash) {
  uint64_t bits = km_hash_bits(hash);
  for (;;) {
    Value slots = zx_get(table, "slots");
    size_t mask = (size_t)zx_number(zx_get(table, "capacity")) - 1;
    uint64_t perturb = bits;
    size_t at = (size_t)bits & mask;
    int restart = 0;
    for (;;) {
      Value entry = zx_get(slots, at);
      if (zx_equal(entry, zx_undefined())) {
        return zx_undefined();
      }
      if (!zx_equal(entry, zx_null())) {
        Value stored = zx_get(entry, "key");
        if (zx_equal(stored, key)) {
          return entry;
        }
        if (zx_equal(zx_get(entry, "hash"), hash)) {
          Value matched = zxv_call2(zx_get(table, "equal"), stored, key);
          if (!zx_truth(zx_get(entry, "live")) ||
              !zx_equal(zx_get(table, "slots"), slots)) {
            restart = 1;
            break;
          }
          if (zx_truth(matched)) {
            return entry;
          }
        }
      }
      perturb >>= 5;
      at = (at * 5 + 1 + (size_t)perturb) & mask;
    }
    if (!restart) {
      return zx_undefined();
    }
  }
}

static void km_index(Value table, Value entry) {
  size_t mask = (size_t)zx_number(zx_get(table, "capacity")) - 1;
  uint64_t perturb = km_hash_bits(zx_get(entry, "hash"));
  size_t at = (size_t)perturb & mask;
  Value slots = zx_get(table, "slots");
  for (;;) {
    Value existing = zx_get(slots, at);
    if (zx_equal(existing, zx_undefined()) || zx_equal(existing, zx_null())) {
      break;
    }
    perturb >>= 5;
    at = (at * 5 + 1 + (size_t)perturb) & mask;
  }
  zx_set(slots, at, entry);
  zx_set(entry, "slot", zx(at));
}

static void km_resize(Value table, size_t wanted) {
  size_t capacity = 8;
  while (capacity < wanted) {
    capacity *= 2;
  }
  Value old = zx_get(table, "order"), order = zx_array();
  zx_set(table, "slots", zx_array());
  zx_set(table, "capacity", zx(capacity));
  for (size_t i = 0; i < (size_t)zx_length(old); i++) {
    Value entry = zx_get(old, i);
    if (!zx_truth(zx_get(entry, "live"))) {
      continue;
    }
    km_index(table, entry);
    zx_method(order, "push", entry);
  }
  zx_set(table, "order", order);
  zx_set(table, "usable", zx(capacity * 2 / 3 - (size_t)zx_length(order)));
}

static Value km_result(Value entry) {
  int found = !zx_equal(entry, zx_undefined());
  return zx_props("entry", entry, "found", zx_bool(found), "key",
                  found ? zx_get(entry, "key") : zx_undefined(), "value",
                  found ? zx_get(entry, "value") : zx_undefined());
}

static Value km_lookup(Value table, Value key) {
  Value hash = zxv_call1(zx_get(table, "hash"), key);
  return km_result(km_find(table, key, hash));
}

static Value km_append(Value table, Value key, Value value, Value hash) {
  if (!zx_truth(zx_get(table, "usable"))) {
    km_resize(table, (size_t)zx_number(zx_get(table, "size")) * 3);
  }
  zx_set(table, "sequence", zx_number(zx_get(table, "sequence")) + 1);
  Value entry = zx_props("key", key, "value", value, "hash", hash, "live", zx_bool(1),
                         "sequence", zx_get(table, "sequence"));
  km_index(table, entry);
  zx_method(zx_get(table, "order"), "push", entry);
  zx_set(table, "usable", zx_number(zx_get(table, "usable")) - 1);
  km_changed(table, 1);
  return entry;
}

static Value km_assign_hash(Value table, Value key, Value value, Value hash,
                            int only_missing) {
  Value entry = km_find(table, key, hash);
  if (!zx_equal(entry, zx_undefined())) {
    Value result = km_result(entry);
    if (!only_missing) {
      zx_set(entry, "value", value);
    }
    return result;
  }
  Value inserted = km_append(table, key, value, hash),
        result = km_result(zx_undefined());
  zx_set(result, "entry", inserted);
  return result;
}

static Value km_assign(Value table, Value key, Value value, int only_missing) {
  Value hash = zxv_call1(zx_get(table, "hash"), key);
  return km_assign_hash(table, key, value, hash, only_missing);
}

static Value km_remove_entry(Value table, Value entry) {
  Value result = km_result(entry);
  if (!zx_equal(entry, zx_undefined())) {
    zx_set(zx_get(table, "slots"), zx_get(entry, "slot"), zx_null());
    zx_set(entry, "live", zx_bool(0));
    zx_set(entry, "key", zx_undefined());
    zx_set(entry, "value", zx_undefined());
    km_changed(table, -1);
  }
  return result;
}

static Value km_erase(Value table, Value key) {
  Value hash = zxv_call1(zx_get(table, "hash"), key);
  return km_remove_entry(table, km_find(table, key, hash));
}

static void km_clear(Value table) {
  Value old = zx_get(table, "order");
  zx_set(table, "slots", zx_array());
  zx_set(table, "order", zx_array());
  zx_set(table, "capacity", 8);
  zx_set(table, "usable", 5);
  zx_set(table, "size", 0);
  zx_set(table, "version", zx_number(zx_get(table, "version")) + 1);
  for (size_t i = 0; i < (size_t)zx_length(old); i++) {
    Value entry = zx_get(old, i);
    zx_set(entry, "live", zx_bool(0));
    zx_set(entry, "key", zx_undefined());
    zx_set(entry, "value", zx_undefined());
  }
}

/* Clone physical probe layout with independent entries and shared values.
 * A language adapter may compact instead when its copy policy requires it. */
static Value km_clone(Value table) {
  Value result = km_new(zx_get(table, "hash"), zx_get(table, "equal"));
  Value old_order = zx_get(table, "order"), order = zx_array(), slots = zx_array();
  size_t capacity = (size_t)zx_number(zx_get(table, "capacity"));
  Value old_slots = zx_get(table, "slots");
  for (size_t i = 0; i < capacity; i++) {
    if (zx_equal(zx_get(old_slots, i), zx_null())) {
      zx_set(slots, i, zx_null());
    }
  }
  for (size_t i = 0; i < (size_t)zx_length(old_order); i++) {
    Value original = zx_get(old_order, i);
    Value entry = zx_props(
        "key", zx_get(original, "key"), "value", zx_get(original, "value"), "hash",
        zx_get(original, "hash"), "live", zx_get(original, "live"), "sequence",
        zx_get(original, "sequence"), "slot", zx_get(original, "slot"));
    zx_method(order, "push", entry);
    if (zx_truth(zx_get(entry, "live"))) {
      zx_set(slots, zx_get(entry, "slot"), entry);
    }
  }
  zx_set(result, "order", order);
  zx_set(result, "slots", slots);
  zx_set(result, "capacity", zx_get(table, "capacity"));
  zx_set(result, "usable", zx_get(table, "usable"));
  zx_set(result, "size", zx_get(table, "size"));
  zx_set(result, "sequence", zx_get(table, "sequence"));
  return result;
}

static Value km_copy(Value table) {
  Value copy = km_new(zx_get(table, "hash"), zx_get(table, "equal"));
  Value old = zx_get(table, "order");
  for (size_t i = 0; i < (size_t)zx_length(old); i++) {
    Value entry = zx_get(old, i);
    if (zx_truth(zx_get(entry, "live"))) {
      km_append(copy, zx_get(entry, "key"), zx_get(entry, "value"),
                zx_get(entry, "hash"));
    }
  }
  return copy;
}
#endif
