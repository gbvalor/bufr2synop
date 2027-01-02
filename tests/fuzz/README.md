# Fuzz test

Decodes with `bufrtotac` thousands of damaged copies of the BUFR files of `examples/` and
`tests/regression/inputs/`. What it prints is not checked, only that no file crashes it, hangs it
or gives a sanitizer report. It needs Python 3 and a build with the sanitizers:

```
cmake -S . -B build_asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer -g"
cmake --build build_asan
tests/fuzz/fuzz.py --bin build_asan/src/apps/bufrtotac --save /tmp/fuzz
```

With clang (macOS) add `-fstrict-flex-arrays=3` to the flags: without it, an index out of an array that is
the last member of its struct is not seen. gcc does not need it.

The CI runs it in the job `sanitizers`, always with the same files. Before a release it is worth a
longer run with other files: `--files 100000 --seed 2`, and `--jobs` for more processes.

AddressSanitizer does not see a write out of a member that stays inside its struct. A normal build
in macOS finds some of them, as its C library checks the size of the destination, so a run
with that build is useful too.

When a file fails, fix the bug and add the file as a case of `tests/regression/`.
