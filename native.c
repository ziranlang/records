#include "zx/runtime.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static ZxHeap *text(const ZxValue *args, size_t count, const char *function) {
  if (!count || args[0].type != ZX_STRING) {
    zx_error("%s requires a string", function);
  }
  return args[0].heap;
}

static int32_t parse_unsigned(const uint16_t *text, size_t length) {
  if (!length) {
    return -1;
  }
  int64_t result = 0;
  for (size_t i = 0; i < length; i++) {
    int digit = text[i] - '0';
    if (digit < 0 || digit > 9) {
      return -1;
    }
    result = result * 10 + digit;
    if (result > INT32_MAX) {
      return -1;
    }
  }
  return (int32_t)result;
}

static size_t find(const ZxHeap *input, size_t start, size_t end, uint16_t delimiter) {
  while (start < end && input->text[start] != delimiter) {
    start++;
  }
  return start;
}

static double nonnegative(const ZxHeap *input, size_t start, size_t end) {
  int32_t value = parse_unsigned(input->text + start, end - start);
  return value < 0 ? 0 : value;
}

static size_t write_number(uint16_t *out, double value) {
  char number[64];
  zx_format_number(value, number, sizeof number);
  size_t length = 0;
  while (number[length]) {
    out[length] = (unsigned char)number[length];
    length++;
  }
  return length;
}

static uint16_t *buffer(size_t length) {
  uint16_t *out = malloc(length * sizeof *out);
  if (!out) {
    zx_error("out of memory");
  }
  return out;
}

static ZxValue unsigned_integer(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                size_t count) {
  (void)r;
  (void)self;
  ZxHeap *input = text(args, count, "records.unsignedInteger");
  return zx_number(parse_unsigned(input->text, input->length));
}

static ZxValue record_get(ZxRuntime *r, ZxValue self, const ZxValue *args,
                          size_t count) {
  (void)r;
  (void)self;
  ZxHeap *input = text(args, count, "records.recordGet");
  double day = zx_check_number(args, count, 1, "records.recordGet");
  for (size_t start = 0; start < input->length;) {
    size_t end = find(input, start, input->length, ',');
    size_t separator = find(input, start, end, ':');
    if (separator < end &&
        parse_unsigned(input->text + start, separator - start) == day) {
      return zx_number(nonnegative(input, separator + 1, end));
    }
    start = end + 1;
  }
  return zx_number(0);
}

static ZxValue record_set(ZxRuntime *r, ZxValue self, const ZxValue *args,
                          size_t count) {
  (void)self;
  ZxHeap *input = text(args, count, "records.recordSet");
  double day = zx_check_number(args, count, 1, "records.recordSet");
  double value = zx_check_number(args, count, 2, "records.recordSet");
  if (input->length > SIZE_MAX / sizeof(uint16_t) - 130) {
    zx_error("records.recordSet result is too long");
  }
  uint16_t *out = buffer(input->length + 130);
  size_t used = 0;
  for (size_t start = 0; start < input->length;) {
    size_t end = find(input, start, input->length, ',');
    size_t separator = find(input, start, end, ':');
    if (separator < end &&
        parse_unsigned(input->text + start, separator - start) != day) {
      if (used) {
        out[used++] = ',';
      }
      memcpy(out + used, input->text + start, (end - start) * sizeof *out);
      used += end - start;
    }
    start = end + 1;
  }
  if (value > 0) {
    if (used) {
      out[used++] = ',';
    }
    used += write_number(out + used, day);
    out[used++] = ':';
    used += write_number(out + used, value);
  }
  ZxValue result = zx_string(r, out, used);
  free(out);
  return result;
}

static ZxValue meta_get(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)r;
  (void)self;
  ZxHeap *input = text(args, count, "records.metaGet");
  double index = zx_check_number(args, count, 1, "records.metaGet");
  if (index < 0) {
    return zx_number(0);
  }
  size_t start = 0;
  for (size_t i = 0; (double)i < index; i++) {
    start = find(input, start, input->length, ',');
    if (start == input->length) {
      return zx_number(0);
    }
    start++;
  }
  return zx_number(nonnegative(input, start, find(input, start, input->length, ',')));
}

static ZxValue meta_set(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  ZxHeap *input = text(args, count, "records.metaSet");
  double index = zx_check_number(args, count, 1, "records.metaSet");
  double value = zx_check_number(args, count, 2, "records.metaSet");
  if (index < 0) {
    return args[0];
  }
  if (isnan(index)) {
    return zx_utf8(r, "");
  }
  size_t fields = input->length != 0;
  for (size_t i = 0; i < input->length; i++) {
    fields += input->text[i] == ',';
  }
  double wanted = ceil(fmax((double)fields, index + 1));
  if (wanted >= (double)((SIZE_MAX / sizeof(uint16_t) - 64) / 11)) {
    zx_error("records.metaSet result is too long");
  }
  fields = (size_t)wanted;
  uint16_t *out = buffer(fields * 11 + 64);
  size_t used = 0, start = 0;
  for (size_t i = 0; i < fields; i++) {
    size_t end = find(input, start, input->length, ',');
    if (i) {
      out[used++] = ',';
    }
    double field = (double)i == index ? value : nonnegative(input, start, end);
    used += write_number(out + used, field);
    start = end < input->length ? end + 1 : end;
  }
  ZxValue result = zx_string(r, out, used);
  free(out);
  return result;
}

static ZxValue ordered_indices(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)self;
  if (!count || args[0].type != ZX_ARRAY) {
    zx_error("records.orderedIndices requires an array");
  }
  ZxHeap *keys = args[0].heap;
  size_t length = keys->length;
  ZxValue source = zx_array(r, keys->items, length),
          target = zx_array(r, keys->items, length);
  for (size_t i = 0; i < length; i++) {
    source.heap->items[i] = zx_number(i);
  }

  enum { LESS_EQUAL = 9 };

  for (size_t width = 1; width < length; width *= 2) {
    for (size_t start = 0; start < length; start += width * 2) {
      size_t middle = start + width < length ? start + width : length;
      size_t end = start + width * 2 < length ? start + width * 2 : length;
      size_t left = start, right = middle;
      for (size_t at = start; at < end; at++) {
        ZxValue *indices = source.heap->items;
        if (right == end ||
            (left < middle &&
             zx_binary(r, LESS_EQUAL, keys->items[(size_t)indices[left].number],
                       keys->items[(size_t)indices[right].number])
                 .number)) {
          target.heap->items[at] = indices[left++];
        } else {
          target.heap->items[at] = indices[right++];
        }
      }
    }
    ZxValue previous = source;
    source = target;
    target = previous;
  }
  return source;
}

void zx_records_register(ZxRuntime *r, void *platform) {
  (void)platform;
  zx_register_native(r, "records.unsignedInteger", unsigned_integer);
  zx_register_native(r, "records.recordGet", record_get);
  zx_register_native(r, "records.recordSet", record_set);
  zx_register_native(r, "records.metaGet", meta_get);
  zx_register_native(r, "records.metaSet", meta_set);
  zx_register_native(r, "records.orderedIndices", ordered_indices);
}
