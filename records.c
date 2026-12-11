#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <ziran_value.h>

static void require_text(zx_value text, const char *message) {
  if (!zxv_is_string(text)) {
    zxv_throw(zxv_string(message));
  }
}

static int parse_unsigned(zx_value text, size_t start, size_t end) {
  if (start == end) {
    return -1;
  }
  double result = 0;
  while (start < end) {
    int digit = (int)zxv_char_code(text, start++) - '0';
    if (digit < 0 || digit > 9) {
      return -1;
    }
    result = result * 10 + digit;
    if (result > INT_MAX) {
      return -1;
    }
  }
  return (int)result;
}

static size_t find(zx_value text, size_t start, size_t end, int delimiter) {
  while (start < end && zxv_char_code(text, start) != delimiter) {
    start++;
  }
  return start;
}

static double nonnegative(zx_value text, size_t start, size_t end) {
  int value = parse_unsigned(text, start, end);
  return value < 0 ? 0 : value;
}

double zx_records_unsigned_integer(zx_value text) {
  require_text(text, "records.unsignedInteger requires a string");
  return parse_unsigned(text, 0, (size_t)zxv_length(text));
}

double zx_records_get(zx_value text, double day) {
  require_text(text, "records.recordGet requires a string");
  size_t length = (size_t)zxv_length(text);
  for (size_t start = 0; start < length;) {
    size_t end = find(text, start, length, ',');
    size_t separator = find(text, start, end, ':');
    if (separator < end && parse_unsigned(text, start, separator) == day) {
      return nonnegative(text, separator + 1, end);
    }
    start = end + 1;
  }
  return 0;
}

zx_value zx_records_set(zx_value text, double day, double value) {
  require_text(text, "records.recordSet requires a string");
  size_t length = (size_t)zxv_length(text);
  if (length > SIZE_MAX / 2 - 130) {
    zxv_throw(zxv_string("records.recordSet result is too long"));
  }
  zx_value result = zxv_string("");
  for (size_t start = 0; start < length;) {
    size_t end = find(text, start, length, ',');
    size_t separator = find(text, start, end, ':');
    if (separator < end && parse_unsigned(text, start, separator) != day) {
      if (zxv_length(result)) {
        result = zxv_concat(result, zxv_string(","));
      }
      result = zxv_concat(
          result, zxv_method2(text, "slice", zxv_number(start), zxv_number(end)));
    }
    start = end + 1;
  }
  if (value > 0) {
    if (zxv_length(result)) {
      result = zxv_concat(result, zxv_string(","));
    }
    result = zxv_concat(result, zxv_to_string(zxv_number(day)));
    result = zxv_concat(result, zxv_string(":"));
    result = zxv_concat(result, zxv_to_string(zxv_number(value)));
  }
  return result;
}

double zx_records_meta_get(zx_value text, double index) {
  require_text(text, "records.metaGet requires a string");
  if (index < 0) {
    return 0;
  }
  size_t length = (size_t)zxv_length(text);
  size_t start = 0;
  for (size_t i = 0; (double)i < index; i++) {
    start = find(text, start, length, ',');
    if (start == length) {
      return 0;
    }
    start++;
  }
  return nonnegative(text, start, find(text, start, length, ','));
}

zx_value zx_records_meta_set(zx_value text, double index, double value) {
  require_text(text, "records.metaSet requires a string");
  if (index < 0) {
    return text;
  }
  if (index != index) {
    return zxv_string("");
  }
  size_t length = (size_t)zxv_length(text);
  size_t fields = length != 0;
  for (size_t i = 0; i < length; i++) {
    fields += zxv_char_code(text, i) == ',';
  }
  double wanted = ceil((double)fields > index + 1 ? (double)fields : index + 1);
  if (wanted >= (double)((SIZE_MAX / 2 - 64) / 11)) {
    zxv_throw(zxv_string("records.metaSet result is too long"));
  }
  fields = (size_t)wanted;
  zx_value result = zxv_string("");
  size_t start = 0;
  for (size_t i = 0; i < fields; i++) {
    size_t end = find(text, start, length, ',');
    if (i) {
      result = zxv_concat(result, zxv_string(","));
    }
    double field = (double)i == index ? value : nonnegative(text, start, end);
    result = zxv_concat(result, zxv_to_string(zxv_number(field)));
    start = end < length ? end + 1 : end;
  }
  return result;
}

zx_value zx_records_ordered_indices(zx_value keys) {
  if (!zxv_is_array(keys)) {
    zxv_throw(zxv_string("records.orderedIndices requires an array"));
  }
  size_t length = (size_t)zxv_length(keys);
  zx_value source = zxv_array();
  zx_value target = zxv_array();
  for (size_t i = 0; i < length; i++) {
    zxv_set(source, zxv_number(i), zxv_number(i));
  }
  for (size_t width = 1; width < length; width *= 2) {
    for (size_t start = 0; start < length; start += width * 2) {
      size_t middle = start + width < length ? start + width : length;
      size_t end = start + width * 2 < length ? start + width * 2 : length;
      size_t left = start, right = middle;
      for (size_t at = start; at < end; at++) {
        zx_value left_index = zxv_get(source, zxv_number(left));
        zx_value right_index = zxv_get(source, zxv_number(right));
        if (right == end ||
            (left < middle &&
             zxv_less_equal(zxv_get(keys, left_index), zxv_get(keys, right_index)))) {
          zxv_set(target, zxv_number(at), left_index);
          left++;
        } else {
          zxv_set(target, zxv_number(at), right_index);
          right++;
        }
      }
    }
    zx_value previous = source;
    source = target;
    target = previous;
  }
  return source;
}
