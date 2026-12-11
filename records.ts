import {
  zx_records_unsigned_integer,
  zx_records_get,
  zx_records_set,
  zx_records_meta_get,
  zx_records_meta_set
} from "./records.c";

// Shared codecs for day:count records and comma-separated numeric metadata.
export const unsignedInteger = zx_records_unsigned_integer as (text: string) => number;
export const recordGet = zx_records_get as (records: string, day: number) => number;
export const recordSet = zx_records_set as (
  records: string,
  day: number,
  value: number
) => string;
export const metaGet = zx_records_meta_get as (meta: string, index: number) => number;
export const metaSet = zx_records_meta_set as (
  meta: string,
  index: number,
  value: number
) => string;
