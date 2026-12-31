#ifndef ZIRAN_RECORDS_LRU_H
#define ZIRAN_RECORDS_LRU_H
#include <stddef.h>

/* Most recent first. The caller keeps keys and payloads in stable slots.
 * order holds a permutation of [0, used) and space for one more slot
 * when used is below capacity.
 * Pass capacity for a miss. The result is the touched slot, or capacity on
 * invalid input. On a successful miss, grow used by one unless already full. */
static inline size_t zx_records_lru_touch(size_t *order, size_t used, size_t capacity,
                                          size_t slot) {
  if (!order || !capacity || used > capacity) {
    return capacity;
  }
  size_t pos = 0;
  if (slot == capacity) {
    pos = used < capacity ? used : used - 1;
    slot = used < capacity ? used : order[pos];
  } else {
    while (pos < used && order[pos] != slot) {
      pos++;
    }
    if (pos == used) {
      return capacity;
    }
  }
  while (pos) {
    order[pos] = order[pos - 1];
    pos--;
  }
  order[0] = slot;
  return slot;
}
#endif
