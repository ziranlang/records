# Ordered keyed storage

`keymap.c` and `keymap.h` share ordered open-addressed storage. Callers inject
an integer hash and key equality; the core owns cached insertion hashes,
identity checks, collision probes, resizing, deletion and ordered entries.
An equality callback may clear, erase or resize the table. Lookup restarts
against the changed storage while retaining the query hash already computed.
The adapter owns its language's hashing, rich comparison, errors and views.

`lookup`, `put` and `erase` return `found`, the retained key and its previous
value. `put` replaces the value of an equal key without replacing that key's
identity or insertion order. Presence is independent of a null value. `copy`
retains cached hashes and key/value references; `entries` returns a snapshot
of live key/value pairs. `clear` preserves the table object, invalidates its old
entries and releases key/value references. Hash callbacks must return signed
64-bit integers, represented by a number or bigint; Python's adapter normalizes
its arbitrary-size hash results before calling this core.

Reuse decision: Records already owns stable ordered records and row indices.
This entry extends that owner rather than creating a second collection runtime.
The CPython 3.13.5 `Objects/dictobject.c` probe and growth behavior was checked
as a behavioral reference (PSF license):
https://github.com/python/cpython/blob/v3.13.5/Objects/dictobject.c
No CPython implementation source is copied. The C99 implementation uses the
existing ZX value and callback APIs and requires no host provider.

Consumers exercise the generic entry from six frontends and the shared header
from the Python dictionary adapter. Those checks establish their explicit
operations, not arbitrary foreign map or full language conformance.

## Bounded cache order

`recentSlots(order, capacity, slot)` returns a new array ordered most recent
first. Start with `[]`. Pass a live slot to promote it or `-1` for a miss.
On a miss, store the new record in the returned first slot. It is the next
unused slot or, at capacity, the least recently used slot. A valid order is a
permutation of `0` through `length - 1`. Invalid orders, unknown hits and
capacities outside the integer range 1 through 2147483647 return null.

Native clients use `lru.h` with caller-owned storage. It moves only slot
numbers, takes linear time in the number of live entries and allocates nothing.
This lets a catalog or a page cache retain its own keys, values and lifetimes.
Ziran's `python-itertools` cache moves Python keys and values in its store.
The MIT-licensed Rust `lru` 0.18.2 uses a hash map and linked nodes. Both were
checked for promotion and eviction semantics. This independent C99 routine
keeps the order separate from either runtime and suits small fixed caches.
