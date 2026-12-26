# bufr2synop

bufr2synop decodes meteorological reports in **BUFR** and writes them in their Traditional
Alphanumeric Code (**TAC**), the text format of the WMO Manual on Codes (WMO-No. 306). Much
software still reads reports as text, while the services send them in BUFR. With bufr2synop that
software can go on working. The project started at [ogimet.com](https://ogimet.com), where it decodes
the BUFR of the WMO Global Telecommunication System every day.

It codes these reports:

| Report | TAC |
|--------|-----|
| FM 12 SYNOP, FM 13 SHIP, FM 14 SYNOP MOBIL | `AAXX`, `BBXX`, `OOXX` |
| FM 18 BUOY | `ZZYY` |
| FM 32 PILOT, FM 33 PILOT SHIP, FM 34 PILOT MOBIL | `PPAA`, `PPBB`, `PPCC`, `PPDD` |
| FM 35 TEMP, FM 36 TEMP SHIP, FM 38 TEMP MOBIL | `TTAA`, `TTBB`, `TTCC`, `TTDD` |
| FM 71 CLIMAT | `CLIMAT` |

The coding follows Volume I.1 of the Manual on Codes and the regional practices of Volume II, and
it is checked against them. Do not expect the result to match the original text report character
by character, because some elements can be coded in more than one valid way. For example, the
cloud base height hshs (code table 1677) can use the range 00-50 or 90-99.

## Contents

The package has three programs:

- **bufrtotac** decodes BUFR files to TAC, as plain text, JSON, CSV, XML or HTML. It can also show
  the BUFR itself: its sections, the expanded descriptors and the decoded data.
- **bufrdeco_json** prints the sections, the expanded tree and the data of a BUFR in JSON, without
  any TAC.
- **bufrnoaa** lists and extracts the BUFR bulletins of the NOAA archives of the GTS
  (`sn.NNNN.bin`).

and two libraries for your own programs:

- **libbufrdeco** decodes any BUFR, edition 3 or 4, compressed or not, with the WMO tables up to
  version 46 and local tables. It can keep the tables of several versions in a cache, and it can
  write and read the bit offsets of the subsets, to reach one subset without decoding the ones
  before it.
- **libbufr2tac** turns a subset decoded by libbufrdeco into its TAC.

The WMO BUFR tables, converted to the csv files that libbufrdeco reads, are installed with the
package. Two more programs, **build_bufrdeco_tables** and **eccodes_local_to_bufrdeco**, convert
tables to that format. Only the maintainers need them.

## Build

bufr2synop is written in C and needs only a C compiler and the math library. It builds with CMake
or with the GNU autotools, on Linux and macOS.

With CMake, in a directory of its own:

    mkdir build
    cd build
    cmake ..
    make

With the autotools, from a clone of the repository (a release tarball already has `configure`):

    make -f Makefile.cvs
    mkdir build0
    cd build0
    ../configure
    make

CMake builds the libraries as shared libraries only. The autotools build both shared and static
libraries.

### Tests

From the root of the sources, after either build:

    tests/unit/run.sh
    tests/regression/run.sh

The unit tests check functions of the libraries. The regression tests decode the BUFR files of
`examples/` and `tests/regression/inputs/` and compare the output with the expected one. Both run
in the CI of the project, on Linux and macOS, with CMake and with the autotools.

## Install

By default everything goes under `/usr/local`, so you need root privileges:

    sudo make install
    sudo ldconfig        # on Linux, for the new shared libraries

This installs the programs, the libraries, the public headers, the pkg-config files
`bufrdeco.pc` and `bufr2tac.pc`, the manual pages, and the BUFR tables in
`share/bufr2synop/`. libbufrdeco looks for the tables in `/usr/local/share/bufr2synop/` and then
in `/usr/share/bufr2synop/`. With another prefix, give the directory with `bufrtotac -t` or
`bufrdeco_set_tables_dir()`.

The shared libraries have their own ABI version in the soname: `libbufrdeco.so.2` and
`libbufr2tac.so.2`. It changes only when a version breaks the ABI. A program built against an
older soname keeps running with the older library, which stays installed. Rebuild the program to
use the new one.

## Quick start

`examples/` has a NOAA archive and three BUFR files.

The NOAA archives of the GTS are at
<https://tgftp.nws.noaa.gov/SL.us008001/DF.bf/DC.intl/>, as `sn.0000.bin` to `sn.0120.bin`.
The one in `examples/` is from 18 October 2014. To extract its land and sea surface bulletins,
one file each:

    bufrnoaa -i sn.0000.bin -T SO -f

Each file is named after the modification time of the archive and the GTS header of the bulletin,
as `20141018211119_ISIN03_EGRR_182100.bufr`, which is also in `examples/`. bufrtotac gets the GTS
header back from that name. Decode it:

    $ bufrtotac -i 20141018211119_ISIN03_EGRR_182100.bufr
    201410182100 AAXX 18214 03301 46463 /1922 10153 20133 39984 40055 53006 333 82/17 87/27 90710 91131=
    ...

It gives 58 SYNOP, one per subset, each starting with the nominal date and time. The other two
files of `examples/` give 19 CLIMAT and the four parts of a TEMP.

The same report in JSON, with the station:

    $ bufrtotac -i 20141018211119_ISIN03_EGRR_182100.bufr -S 0 -j
    {"metreport" : {
      "type": "AAXX",
      "bufrfile": "20141018211119_ISIN03_EGRR_182100.bufr",
      "gts_header": "ISIN03 EGRR 182100 BBB",
      "observation_datetime": "201410182100",
      "geo": {
        "index": "03301",
        "name": "MONA",
        "latitude": 53.259790,
        "longitude": -4.374920,
        "altitude": 60.0
        },
      "report": "201410182100 AAXX 18214 03301 46463 /1922 10153 20133 39984 40055 53006 333 82/17 87/27 90710 91131="
      }
    }

Some more:

    bufrtotac -I list.txt -T -c -o reports.csv   # the files of a list, cache of tables, one CSV
    bufrtotac -i file.bufr -l                    # its stations, with subset, date and position
    bufrtotac -i file.bufr -l -F 03301,2014101821  # is this station and hour there?
    bufrtotac -i file.bufr -D 1                  # why some subsets give no report
    bufrtotac -i file.bufr -n -V                 # the BUFR itself, without TAC
    bufrdeco_json -i file.bufr -13 | jq          # sections 1 and 3 in JSON

Each program has a manual page with all its options: `man bufrtotac`, `man bufrdeco_json` and
`man bufrnoaa`. The pages are also in `docs/man/` of the sources. `-h` gives a short help.

## Using the libraries

The API is what the installed headers declare: `bufrdeco.h` to decode a BUFR and `bufr2tac.h` to
get the TAC (it includes `bufrdeco.h`). This program prints the TAC of every subset of a file, as
bufrtotac does:

```c
#include <stdio.h>
#include <bufr2tac.h>

int main ( int argc, char *argv[] )
{
  struct bufrdeco b;
  struct metreport m;
  struct bufr2tac_subset_state st;
  char err[ERR_SIZE];
  buf_t i;

  if ( argc < 2 || bufrdeco_init ( &b ) )
    return 1;

  // read the file and expand the descriptors of section 3
  if ( bufrdeco_read_bufr ( &b, argv[1] ) || bufrdeco_parse_tree ( &b ) )
    {
      fprintf ( stderr, "%s\n", b.error );
      bufrdeco_close ( &b );
      return 1;
    }

  for ( i = 0; i < b.sec3.subsets; i++ )
    {
      // decode subset i, then get its TAC
      if ( bufrdeco_get_target_subset_sequence_data ( i, &b ) == NULL )
        break;
      bufr2tac_clean_metreport ( &m );
      m.subset = i;
      if ( bufr2tac_parse_subset ( &m, &st, &b, err ) == 0 )
        print_plain ( stdout, &m );
    }

  bufrdeco_close ( &b );
  return 0;
}
```

Build it with pkg-config. libbufr2tac brings libbufrdeco with it:

    cc tac.c $(pkg-config --cflags --libs bufr2tac) -o tac

`pkg-config --variable=tablesdir bufr2tac` gives the directory of the installed tables. With a
prefix other than `/usr` or `/usr/local`, add `PREFIX/lib/pkgconfig` to `PKG_CONFIG_PATH`. In
CMake, `pkg_check_modules(BUFR2TAC REQUIRED bufr2tac)` from `FindPkgConfig` gives the same flags.

Besides `print_plain()`, a report can be printed with `print_json()`, `print_csv()` (after one
`print_csv_header()`), `print_html()`, or `print_xml()` between `print_xml_header()` and
`print_xml_footer()`.

## Documentation

- The manual pages of the programs, in `docs/man/`.
- The reference of the libraries, generated from the comments of the code, at
  <https://gbvalor.github.io/bufr2synop/>. To build it yourself, run `doxygen` in the root of
  the sources and open `html/index.html`.
- [docs/INTERNALS.md](docs/INTERNALS.md), how the code works inside, for whoever wants to change
  it.
- [AGENTS.md](AGENTS.md), the layout of the sources, how to build and test, and the conventions
  of the project.
- [NEWS](NEWS), what changed in each version.

## License

bufr2synop is free software under the GNU General Public License, version 2 or any later version.
See [COPYING](COPYING).

Please report bugs and requests at <https://github.com/gbvalor/bufr2synop/issues>.
