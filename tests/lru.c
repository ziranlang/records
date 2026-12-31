#include "../lru.h"
#include <assert.h>

int main(void) {
  size_t order[3] = {0};
  assert(zx_records_lru_touch(order, 0, 0, 0) == 0);
  assert(zx_records_lru_touch(order, 0, 3, 3) == 0);
  assert(zx_records_lru_touch(order, 1, 3, 3) == 1);
  assert(zx_records_lru_touch(order, 2, 3, 0) == 0);
  assert(zx_records_lru_touch(order, 2, 3, 3) == 2);
  assert(zx_records_lru_touch(order, 3, 3, 3) == 1);
  assert(zx_records_lru_touch(order, 3, 3, 1) == 1);
  assert(zx_records_lru_touch(order, 3, 3, 4) == 3);
  assert(zx_records_lru_touch(order, 4, 3, 3) == 3);
  assert(order[0] == 1 && order[1] == 2 && order[2] == 0);
  assert(zx_records_lru_touch(order, 1, 3, 2) == 3);
  assert(zx_records_lru_touch(order, 0, 1, 1) == 0);
  assert(zx_records_lru_touch(order, 1, 1, 1) == 0);
}
