export declare function zx_records_unsigned_integer(text: string): number;

export declare function zx_records_get(text: string, day: number): number;

export declare function zx_records_set(
  text: string,
  day: number,
  value: number
): string;

export declare function zx_records_meta_get(text: string, index: number): number;

export declare function zx_records_meta_set(
  text: string,
  index: number,
  value: number
): string;

export declare function zx_records_ordered_indices(keys: string[]): number[];
