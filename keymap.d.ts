// Generated from the ZX01 image descriptor table.
export interface KeyMap {
  readonly size: number;
}

export interface Lookup {
  readonly found: boolean;
  readonly key: any;
  readonly value: any;
}

export declare function size(arg0: KeyMap): number;

export declare function recentSlots(
  arg0: number[],
  arg1: number,
  arg2: number
): number[] | null;

export declare function entries(arg0: KeyMap): any[][];

export declare function copy(arg0: KeyMap): KeyMap;

export declare function clear(arg0: KeyMap): void;

export declare function erase(arg0: KeyMap, arg1: any): Lookup;

export declare function put(arg0: KeyMap, arg1: any, arg2: any): Lookup;

export declare function lookup(arg0: KeyMap, arg1: any): Lookup;

export declare function create(
  arg0: (arg0: any) => number | bigint,
  arg1: (arg0: any, arg1: any) => boolean
): KeyMap;
