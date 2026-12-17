# Records

Shared codecs for `day:count` records, comma-separated numeric metadata and
stable ordering by key. The public `records` and `order` entries keep their
existing API and persisted text formats.

The C implementation compiles directly into the application's portable ZX
image. Native and browser ZX runners execute the same algorithms without a
Records native provider or WebAssembly build. TS entries provide the types.

The [keymap entry](KEYMAP.md) adds ordered keyed storage with injected integer
hashing and equality. Python dictionaries reuse the same C99 storage header.
