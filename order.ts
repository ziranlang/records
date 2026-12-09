import { native } from "ziran/host";

// Stable lexicographic ordering without mutating keys or requiring a comparator
// callback. Return positions so callers can order any row type with the same keys.
export const orderedIndices: (keys: string[]) => number[] = native(
  "records.orderedIndices"
);
