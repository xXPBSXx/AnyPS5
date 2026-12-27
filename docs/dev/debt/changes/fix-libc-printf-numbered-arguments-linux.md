# libc

## add Functional

- [Mixed numbered and unnumbered printf conversions](../../../core/libs/prx/libc/include/WindowsFormatting.hpp) (libc) follow a payload process on a PS5 (firmware 11.60, two runs, `snprintf` and `swprintf`, `int` arguments only): an unnumbered conversion or `*` takes the next argument, and `N$` takes the Nth from there without advancing, so `%2$d %1$d %d` gives `2 1 1` (firmware 13.60 too) and `%d %2$d %d` gives `1 3 2`. How the console counts across `double`, `long double`, pointer and 64-bit arguments is not measured; here every position is one argument. Known difference, from one case: the console did not take a numbered width, `%2$*1$d %d` with the arguments 1 to 8 gave `%1$d 2`, which reads as `*` taking the first argument and `1` being an unknown conversion. Here `*N$` still selects an argument, counted the same way.
