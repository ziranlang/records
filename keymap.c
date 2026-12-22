/* Language-independent ordered key storage; adapters own key semantics. */
#include "keymap.h"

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

static void zx_module_init(void) {
  zxv_type_source(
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
  zxv_export(
      "create", zxv_bind(create, zx_null()));
  zxv_export("lookup", zxv_bind(lookup, zx_null()));
  zxv_export("put", zxv_bind(put, zx_null()));
  zxv_export("erase", zxv_bind(erase, zx_null()));
  zxv_export("clear", zxv_bind(clear, zx_null()));
  zxv_export("copy", zxv_bind(copy, zx_null()));
  zxv_export("entries", zxv_bind(entries, zx_null()));
  zxv_export("size", zxv_bind(size, zx_null()));
}
