import { zx_records_ordered_indices } from "./records.c";

// Stable lexicographic ordering without mutating keys or requiring a comparator
// callback. Return positions so callers can order any row type with the same keys.
export const orderedIndices = zx_records_ordered_indices as (
  keys: string[]
) => number[];
