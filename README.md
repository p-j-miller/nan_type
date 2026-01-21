# nan_type
Portable way to recognise different types of NAN (Not A Number) - nan, nan(snan), nan(ind)

 Its functionality matches the sprintf in the UCRT for Win11 24H2 as of 11/10/2025 ,  MSVCRT both using mingw gcc 15.2.0 for w64 and w32
 and Ubuntu Linux ( Ubuntu 24.04.3 LTS (GNU/Linux 6.6.87.2-microsoft-standard-WSL2 x86_64)) both x32 and x64.

 This is used in ya_sprinf() to allow its output to be identical to another compilers, as the bit patterns used for the various NAN's are not standardised (or even documented in some cases).

 # Installation
 Copy files to a directory called nan_type

 To compile the test program under Windows using winlibs gcc 15.2.0 (the changes for Linux should be obvious):
 ~~~
  C:\winlibs\winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64ucrt-13.0.0-r2\mingw64\bin\gcc -Wall -m64 -fexcess-precision=standard -Ofast  -std=gnu99 -I. main.c ../double-double/double-double.c ../u2_64-128bits-with-two-u64/u2_64.c ../my_printf/my_printf.c ../nan_type/nan_type.c  ../fma/fmaq.c -lquadmath -static -o test.exe
~~~~
The expected output from the test program is shown in main.c

Note that as shown by the compilation above, main.c needs other items from [this repo](https://github.com/p-j-miller):
* double-double
* u2_64-128bits-with-two-u64
* my_printf
* fma (optional)
