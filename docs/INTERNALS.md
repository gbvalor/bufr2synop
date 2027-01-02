# bufr2synop internals

This guide explains how the code works inside, for someone who did not write it or who wrote it a
long time ago. It covers the mechanisms and tricks that cannot be seen by reading one file alone.
For building, testing and the directory layout see [AGENTS.md](../AGENTS.md) and the README.

The rules that the code applies come from the WMO Manual on Codes, WMO-No. 306:

- Volume I.1: the traditional alphanumeric codes (TAC): SYNOP, SHIP, BUOY, TEMP, CLIMAT…
  Regulations are cited as `12.2.1.3.2` and code tables with four digits (`code table 1600`).
- Volume I.2: BUFR. Regulations are cited as `94.6.3`; BUFR tables and descriptors as `0 20 011`.
- Volume II: regional and national practices (e.g. the period of Tmax/Tmin in Region IV).

When the code does something that is not obvious, the comment next to it should cite the rule.

## 1. The pipeline

```
BUFR file
  -> libbufrdeco   (src/bufrdeco)   generic BUFR decoder: sections, tables, descriptor tree, values
  -> libbufr2tac   (src/libraries)  meteorological meaning: values -> groups of a TAC report
  -> struct metreport               up to four TAC parts and the metadata of one subset
  -> output                         plain text, JSON, XML, CSV or HTML (src/libraries/bufr2tac_*.c)
```

`bufrtotac` (src/apps/bufrtotac.c) drives it: for each BUFR file it calls `bufrdeco_read_bufr()`,
then for each subset `bufrdeco_get_target_subset_sequence_data()` (values of that subset) and
`bufrtotac_parse_subset_sequence()` (bufrtotac_io.c, which sets the options of the run in the report
and calls `bufr2tac_parse_observation()` of the library to get the TAC), and prints `REPORT` in the
chosen format. `bufr2tac_parse_subset()` is the entry point for any program that decodes with
libbufrdeco: it turns the descriptors of Section 3 into integers, takes the data category and the
international subcategory of Section 1 and calls `parse_subset_sequence()`.

A subset is one observation, but a few BUFR (ISAX30 LOWM) have in it the observations of a station every
10 minutes: the data of the station, a delayed replicator and a block with date for each one.
`bufr2tac_count_observations()` tells how many there are and `bufr2tac_parse_observation()` gives the
report of one, made with the data of the station and its block only. `bufr2tac_parse_subset()` gives the last.

A good reading order: `bufrtotac.c` -> `bufrtotac_io.c` -> `bufr2tac_sqparse.c` -> `bufr2tac_synop.c` -> one handler,
e.g. `bufr2tac_x12.c` (temperatures) -> `bufr2tac_print_synop.c`.

## 2. libbufrdeco

### 2.1 Tables

BUFR tables B, C and D are CSV files under `share/`, one set per master table version
(`BUFR_<version>_0_0_Table{B,C,D}_en.csv`), plus local tables. The version comes from Section 1 of
each message.

- The tables are read once per version. When the next message uses the same tables,
  `bufr_read_tableB()` only restores the original values (`scale_ori`, `reference_ori`,
  `nbits_ori`), because operators 2 01, 2 02, 2 03 and 2 07 of the previous message may have
  changed them. Optionally a cache keeps the last 16 sets of tables (`struct bufr_tables_cache`, `-T`).
  A set is known by the paths of its files, so all the centres without local tables share the one of WMO.
- `BUFR_MAXLINES_TABLE{B,C,D}` are the most lines that a table can have, the ones of WMO plus the local
  ones; the rest are ignored. The lines of table B are in `bufr_tables.b_item`, at the end of the struct, to
  keep the place of the other members for the programs already built.
- The directory given with `-t` must end with `/`: the code appends file names to it as is.

### 2.2 Descriptor tree

Section 3 gives a list of descriptors. `bufrdeco` expands it once per message into a tree of
sequences (F = 3 descriptors expanded with table D, replications F = 1 resolved when the data are
read). Each subset is then decoded by walking that tree.

### 2.3 Uncompressed data

The values of a subset follow each other in Section 4, each with the width of table B (changed by
the operators in force). The width of a subset is not known until it is decoded (delayed
replications), so to get subset N all the subsets before it must be decoded first.
`bufrdeco_get_target_subset_sequence_data()` does that, with the JSON output turned off for the
subsets that were not asked for. With `-W`/`-R` the bit offset of each subset is written to or read
from a `.offs` file, to jump directly to a subset.

### 2.4 Compressed data (Regulation 94.6.3, Note 2)

Each element is written once for all the subsets:

```
R0 (table B width)  NBINC (6 bits)  I1 I2 ... In (NBINC bits each, only if NBINC > 0)
value of subset k = R0 + Ik, plus the table B reference, times 10^-scale
```

- All bits of R0 set to 1 means "missing in all subsets"; all bits of Ik set to 1, missing in
  subset k. NBINC = 0 means the same value in all subsets, and no increments follow.
- For CCITT IA5 (text), R0 is the text and NBINC is a number of characters (octets), not bits.
- `bufrdeco_parse_compressed()` reads every element once and stores its R0, NBINC, width,
  reference, scale and the bit offset of R0 in a `struct bufrdeco_compressed_ref`
  (`bufrdeco_tableB_compressed()` builds it). The value of subset k is computed later, from that
  bit offset, in `bufrdeco_get_atom_data_from_compressed_data_ref()`.
- The `bitacora` (logbook) records the order of the events while the tree is walked (data,
  sequence start and end, replications, bitmaps) and which compressed reference each data event
  uses, so that the subset is rebuilt in the order of the tree.

### 2.5 Operators (BUFR Table C)

The state of the operators is in `b->state` and applies to the elements that follow, until it is
cancelled with Y = 0 or until the end of the subset (Note 1 of Table C):

| Operator | Field | Effect |
|---|---|---|
| 2 01 YYY | `added_bit_length` | width + (YYY - 128) |
| 2 02 YYY | `added_scale` | scale + (YYY - 128) |
| 2 03 YYY | `changing_reference` | the following elements are new reference values of YYY bits, until 2 03 255; 2 03 000 restores the table B references (Note 3) |
| 2 04 YYY | `associated` (stack) | a field of YYY bits before each element, meaning given by 0 31 021 |
| 2 07 YYY | `added_scale`, `factor_reference`, `added_bit_length` | scale + YYY, reference x 10^YYY, width + (10 YYY + 2) / 3 |
| 2 08 YYY | `fixed_ccitt` | CCITT IA5 width = YYY characters |

2 01, 2 02 and 2 07 do not apply to code tables, flag tables or CCITT IA5 elements. The compressed
and uncompressed paths (`bufrdeco_tableB_compressed()` and `bufrdeco_tableB_val()`) must apply the
same rules; the regression cases `bufrdeco_compressed_*` check it.

With compressed data, bufrdeco reads a new reference value of 2 03 YYY as R0 (YYY bits) followed
by NBINC, which must be 0, as any compressed value. The Manual does not say it explicitly, and
ecCodes reads it without NBINC; no real message with compressed 2 03 has been seen.

### 2.6 Errors

libbufrdeco writes the reason of a failure in `b->error` (`char[1024]`) and returns non zero. It
does not print anything itself.

## 3. libbufr2tac

### 3.1 Choosing the report type

`parse_subset_sequence()` (bufr2tac_sqparse.c) decides the TAC type from the data category of
Section 1 (`ksec1[5]`: 0 surface land, 1 surface sea, 2 upper air), the local subcategory
(`ksec1[6]`) and the sequences found in Section 3 (`kdtlst`), e.g. 3 07 079-3 07 086, 3 07 091,
3 07 092 or 3 07 096 -> SYNOP, 3 08 009 -> SHIP, 3 15 008 -> BUOY, 3 09 052 -> TEMP,
3 09 050 or 3 09 051 -> PILOT,
3 07 071-3 07 073 -> CLIMAT. The order of the
checks matters: the explicit sequences go before the fallbacks on the subcategory, which many
centres leave unset. Some centres put a wrong data category, so when the category gives no type
the templates that can only be a buoy (3 15 008/009) or a ship (3 08 009/014) decide it. If nothing
matches, the subset gives "Cannot find the report type" ("The data category N is not parsed" for
categories above 2).

### 3.2 Walking the subset: `struct bufr2tac_subset_state`

`parse_subset_as_synop()` (and its BUOY, TEMP, PILOT and CLIMAT twins) walks the values of the subset in
order and passes each one to the handler of its class X: `syn_parse_x12()` for 0 12 xxx, and so on
(`bufr2tac_xNN.c`, one function per report type in each file). The handlers share a state struct,
because the meaning of a value often depends on values seen before it:

| Field | Meaning |
|---|---|
| `a`, `i` | current value (`struct bufr_atom_data`) and its index in the subset |
| `ival`, `val` | the current value as int and as double |
| `itval`, `jtval` | the last and the previous time displacement (0 04 023/024/025), in seconds, negative into the past. `itmask`/`jtmask` say if they were missing and `k_itval`/`k_jtval` where they were. `time_period_duration()` turns them into a period: two consecutive displacements (-6 h, 0) give 6 h |
| `clayer` | cloud layer being read, set from 0 08 002 in `syn_parse_x08()`: 1-4 the individual layers (groups 8NsChshs), 7-9 low, middle and high cloud (CL, CM, CH), 5 and 62 the codes used with N = 9 and N = 0, negative for clouds with base below the station (section 4): -1 top above the station, -2 top below it, 0 none |
| `n4layer` | number of such layers below the station seen so far: one N'C'H'H'Ct group each (Regulation 12.5.5) |
| `isq`, `isq_val` | the value is a significance qualifier (class 08) that changes the meaning of what follows |
| `sst_method`, `wet_bulb_method` | 0 02 038 and 0 02 039 plus one, so that 0 means "not given" |
| `mask` | `SUBSET_MASK_*` bits: what has been found (latitude, WMO or WIGOS id, date…) |
| `tw1w2` | period of past weather W1W2 (seconds), the time displacement given with 0 20 004/005 |

The data of a SYNOP often come in an order that does not allow to code a group when its value is
read, so `parse_subset_as_synop()` has a second pass after the loop. It decides what depends on
the whole subset: ss and sw from the method of measurement, iR (where the 6RRRtR groups are), the
omission of 7wwW1W2, ix and iw, vs of 222Dsvs in the units of iw…

### 3.3 Chunks: the groups before they are printed

The result of the handlers is a `*_chunks` struct per report type (`metsynop.h`, `metbuoy.h`,
`mettemp.h`, `metpilot.h`, `metclimat.h`): one small string per TAC symbol, e.g. `syn->s1.TTT`, `syn->s4.l[i].Ct`.

- An empty string means "not set": the group is omitted or written with `/`.
- `/` written by a handler means "known not to be available".
- Bits in `mask` (`SYNOP_SEC1`… `SYNOP_SEC5`, `BUOY_SEC4`…) say which sections have something to
  print.

The `print_*` functions (bufr2tac_print_synop.c etc.) build the text with `snprintf_append()`,
which returns the characters actually written, so that a truncated write cannot make `used` pass
the end of the buffer. Each section printer returns the length it wrote, or 0 if the section had
nothing and must not appear (e.g. no ` 444` without a group after it).

### 3.4 Conversions to code tables

The conversions from a BUFR value to a TAC figure are small pure functions: `m_to_H1H1()`,
`kelvin_to_snTTT()`, `vism_to_VV_sea()`, `temperature_change_to_dT()`… Their Doxygen block names
the code table and the regulation, and each has unit tests in `tests/unit/` with values taken from
the Manual. Add one when a new code table is used.

### 3.5 Time

The BUFR date is UTC (`timegm()`). The hour used for the rules (e.g. 5EEEiE only at 00, 06 and
12 UTC) is the nominal hour of the report, with HH:30 rounded down to HH.

### 3.6 Errors

`bufr2tac_set_error()` pushes a message with a severity on `s->e`. In strict mode (`-p 0`) a subset
with errors gives no report; in permissive mode (default) the report is coded with the values that
are right.

### 3.7 TEMP and PILOT soundings

A sounding is parsed in two steps. `temp_parse_sequence()` (bufr2tac_temp.c) walks the subset and
puts each level in a `struct temp_raw_data` (`s->r`) and each wind shear level in a
`struct temp_raw_wind_shear_data` (`s->w`), as they come in the BUFR. Then `parse_temp_raw_data()`
or `parse_pilot_raw_data()` choose the levels of each part from the flags of 0 08 042 (bit 1 is the
most significant one: surface is 131072, see `TEMP_POINT_MASK_*` in mettemp.h).

- 0 04 086 (time since launch) is the first element of a level, so `temp_parse_x04()` opens a new
  level there. A level whose flags are 0 is overwritten by the next one: high resolution BUFR have
  thousands of levels without significance. In a PILOT a missing 0 08 042 (wind profilers give it
  only at the first level) is taken as a significant wind level in `temp_parse_x08()`, otherwise
  the whole profile would collapse into one level.
- The PILOT templates (3 09 050 by pressure, 3 09 051 by height, B/C 20) have the same descriptors
  as the TEMP ones but 0 07 009, so `parse_subset_as_pilot()` (bufr2tac_pilot.c) calls
  `temp_parse_sequence()` with a scratch `temp_chunks` and copies section 1 from it. `m->temp` is
  not used by a PILOT.
- A PILOT by heights has no pressure at its standard levels. The first level with the standard
  flag is matched with the nearest standard surface in the standard atmosphere, and the next ones
  with the next surfaces (850, 700, 500 … hPa). The altitude of the one matched with 100 hPa splits
  Parts A/B from C/D; without it, 16 600 m (Regional practices 1/32.1 and 2/32.1).
- 44 or 55 in section 2: 55 for heights approximating the standard surfaces. Stations with a
  theodolite, radar or GPS also send their standard levels by pressure (3 09 050), so 44 is used only
  with a4 = 0 (pressure instrument) or unknown.
- Section 4 of Parts B and D by height (9tnu1u2u3): one level per unit of 300 m (500 m with indicator
  8 from 30 000 m in Regions I, III and IV). When two levels round to the same unit the regional
  fixed level is kept, then a maximum wind or the top, then the nearest one. The station level is
  u1 = / and shares the group with the next two levels; some centres flag it only as significant,
  so the first level of Part B at the elevation of the station (±30 m) is taken as it.
- The parts with wind data are printed in `m->alphanum` … `m->alphanum4` (bufr2tac_print_pilot.c),
  so the output formats need nothing specific. A subset with station, date and time but without any
  wind is a NIL report (`PILOT_NIL`): parts A and B are printed as `PPAA YYGGa4 IIiii NIL=` and
  `PPBB ... NIL=`, as the stations send them in TAC, and C and D are left out. The date is the one of
  the BUFR even when it is plainly wrong (Pakistan sends the 1st of the month), and a subset without
  date gives no TAC at all. The winds are in m/s and 50 is never added to YY.
  GG is the launch time rounded to the hour, as the Manual defines it, not the nominal hour some
  centres send.

## 4. Outputs

- **Plain**: one line per TAC part, as `YYYYMMDDHHmm TYPE groups=`.
- **JSON** (`-j`): one object per subset, `{"metreport" : {...}}`, or `{"metreport" : [ ... ]}`
  when the subset has several parts (TEMP or PILOT A-D). A subset without any report prints nothing.
- **CSV** (`-c`): one header line, then one line per part with the columns `TYPE, FILE,
  GTS_HEADER, DATETIME, INDEX, NAME, COUNTRY, LATITUDE, LONGITUDE, ALTITUDE, REPORT`, quoted as in
  RFC 4180.
- **XML** (`-x`): one document for the whole run. `print_xml_header()` writes the declaration
  and opens the root `<metreports>`, `print_xml()` writes a `<metreport type="...">` element per
  part, and `print_xml_footer()` closes the root, so a program that calls `print_xml()` must call
  the other two once, before and after. `tests/regression/run.sh` checks the xml goldens with
  `xmllint`.
- **HTML**.
- **Inventory** (`-l`, bufr2tac_inventory.c): a JSON object per file with the descriptors of Section 3
  (not expanded, with the names of the tables), its stations and the subset of each one. It does not go through the parsers of the reports: `bufr2tac_scan_subset()` reads the
  identifiers, date and position from the decoded data, so it works with any BUFR. It follows the same
  rules as the reports for the date of the buoys (0 08 021 = 25 and 26), but it gives the exact launch
  time of a TEMP or PILOT, and all the stations and times of a subset that has several.

The station names come from CCITT IA5 elements that are not always ASCII; `string_to_utf8()`
turns them into valid UTF-8 when they are read, and the JSON and XML printers escape them.

The position may be unknown: a land SYNOP (AAXX) with index IIiii is coded even when the BUFR gives
no latitude and longitude, because its TAC does not carry them. `met_geo_set_position()` then sets
both to `MET_GEO_MISSING` (-999, the value ogimet's filsql uses as GEO_MISSING) and clears
`MET_GEO_HAVE_POSITION` in `m->g.mask`. The printers look at that bit: JSON gives `null`, CSV
empty fields, XML omits the elements, and the text output with `-G` prints `-999.000 -999.0000` in
the usual column widths. A program reading the struct must check the bit, not compare with 0.

## 5. Tests

- `tests/unit/run.sh`: one C program per area (`test_x12.c`…), with the `CHECK`/`CHECK_STR` macros
  of `unit.h`. Fast, for the conversion functions and the printers.
- `tests/regression/run.sh`: runs `bufrtotac` on the BUFR files of `examples/` and
  `tests/regression/inputs/` with the options of each `cases/*.case`, and compares with
  `golden/`. `--record` writes the goldens again: check the diff of every golden that changes. The
  path of the tables in the output is written as `TABLES/`, so the goldens do not depend on where
  the repository is. A case with `PROGRAM=bufrnoaa` tests `bufrnoaa` on a NOAA archive instead.
- `tests/check_exports.sh [build_dir]`: checks that each shared library exports exactly the
  functions marked in its public header (so that `-fvisibility=hidden` is not lost by a change in
  the build).
- `tests/check_bufrnoaa.sh [build_dir]`: checks the names and the content of the files that
  `bufrnoaa -f` writes.
- Real data: a change to the TAC should be checked by running the old and the new `bufrtotac` on a
  large sample of real BUFR (one whole day, all hours, all types) and reading the reports that
  change; most mistakes only show with real data from many centres.

## 6. Pitfalls

- The two build systems list the sources separately (`CMakeLists.txt` and `Makefile.am`): a new
  `.c` file must go into both. The same with the tables: CMake installs `share/` with a glob, but
  `share/Makefile.am` lists every file, so a new table must be added there (the CI job checks it).
- Each library has two headers. `bufrdeco.h` and `bufr2tac.h` (with the `met*.h` of the report
  types) are the public API, installed, and declare only what programs use. `bufrdeco_internal.h`
  and `bufr2tac_internal.h` add the functions and globals that the sources of the library share;
  they are not installed. The sources of a library and the unit tests include the internal header;
  the apps only the public one. A new function that programs must call goes to the public header,
  marked with `BUFRDECO_API` or `BUFR2TAC_API`; any other goes to the internal one.
- The libraries are compiled with `-fvisibility=hidden`: the shared libraries export only the
  functions marked with `BUFRDECO_API`/`BUFR2TAC_API`. A function of the public header without the
  mark builds fine but fails when a program links with it. Both build systems also make a static
  library with every function (CMake does not install it); the unit tests link with it because
  they call internal functions. libbufr2tac may only call the public functions of libbufrdeco.
- The soname of both libraries (`libbufrdeco.so.N`) is `LIB_SOVERSION`, set in `CMakeLists.txt`
  and in `configure.ac` (the CI checks they agree), and it does not follow the version of the
  project. Raise it in a release that breaks the ABI: any change to a public struct (`struct
  bufrdeco`, `struct metreport` and its chunks...) or to a macro that gives its size, or a public
  function that changes its prototype or goes away. Programs often have these structs as their own
  variables, so a program built with the old headers would run with a library that writes past
  them; with a new soname it keeps loading the old library until it is built again.
- The pkg-config files come from `src/bufrdeco/bufrdeco.pc.in` and `src/libraries/bufr2tac.pc.in`,
  filled by `configure` or by CMake with the same variable names (set in the top `CMakeLists.txt`).
- `bufrnoaa` splits a NOAA archive (`sn.NNNN.bin`) byte by byte with a small state machine: a
  header `****` + 10 digits + `****`, the line with the bulletin name (`IUKK02 AMMC 090000`), then
  `BUFR` up to the length given in section 0, which must end with `7777`. Not every bulletin has a
  BUFR (`NIL`), and some BUFR are cut short, so a new header can come in stage 4 (waiting for
  `BUFR`) or in stage 5 (inside the BUFR). Both stages then go on with that header, because once
  its marks have been read stage 0 cannot see them again. Inside a BUFR only the whole header
  counts: a few bytes like `****0` also turn up in good binary data.
- macOS ships bash 3.2: the test scripts avoid newer bash features.
- Buffers are fixed size strings everywhere; use `snprintf`/`snprintf_append`, check the length
  before `strcpy` and remember the terminating zero (a name of 80 characters does not fit in
  `char[80]`).
