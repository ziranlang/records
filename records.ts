import { native } from "ziran/host";

// Shared codecs for day:count records and comma-separated numeric metadata.
export const unsignedInteger: (text: string) => number = native(
  "records.unsignedInteger"
);
export const recordGet: (records: string, day: number) => number =
  native("records.recordGet");
export const recordSet: (records: string, day: number, value: number) => string =
  native("records.recordSet");
export const metaGet: (meta: string, index: number) => number =
  native("records.metaGet");
export const metaSet: (meta: string, index: number, value: number) => string =
  native("records.metaSet");
