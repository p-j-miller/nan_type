/* test program to try and identify what bit patterns produce the different "nan" outputs when using the UCRT or MSVCRT.
This code also identifies an issue with BuilderC++ (clang) "w64 modern" whereby fpclassify(long double) and therefore isnan(long double) etc do not work correctly

 Written by Peter Miller 11-10-2025
 
 Warning both UCRT & MSVCRT assume long doubles are 64 bits [ 8 bytes] (they use exactly the same format as doubles), whereas mingw-64 gcc uses 
 128 bits [16 bytes] in "float80" format (mingw-64 gcc also supports float128 using all the bits in those 16 bytes).
 See for example https://stackoverflow.com/questions/77806794/are-long-doubles-broken-using-mingw-w64
 
 There are also known bugs in the UCRT that impact this, e.g. %#.0f prints incorrectly (e.g. "n.an") [reported to Microsoft in 2023 see https://developercommunity.visualstudio.com/t/UCRTs-formatting-functions-may-incorrec/10519861 ]
 Note the printf() in MSVCRT is even worse than the CRT (failing many more tests than the UCRT and not supporting any new C99 functionality)
  - I have not attempted to "fix" operation with the MSVCRT here, assuming __USE_MINGW_ANSI_STDIO will be set to 1 in this case 
 
 Note this issue was considered by the C committee in 2018 see https://www.open-std.org/jtc1/sc22/wg14/www/docs/n2301.htm 
  - looking at C17 it says:
	 A double argument representing a NaN is converted in one of the styles [-]nan or [-]nan(n-char-sequence) — which style, and
	the meaning of any n-char-sequence, is implementation-defined. The F conversion specifier
	produces INF, INFINITY, or NAN instead of inf, infinity, or nan, respectively.281)

	 281)When applied to infinite and NaN values, the -, +, and space flag characters have their usual meaning; the # and 0 flag
	characters have no effect
meaning the 2018 proposal was unfortunately ignored...

The constant NAN defined in math.h the C17 standard says: 
 The macro NAN is defined if and only if the implementation supports quiet NaNs for the float type. 
 It expands to a constant expression of type float representing a quiet NaN.

C17 also says:
	7.12.11.2 The nan functions
	Synopsis
	 #include <math.h>
	 double nan(const char *tagp);
	 float nanf(const char *tagp);
	 long double nanl(const char *tagp);
	Description
	The nan, nanf, and nanl functions convert the string pointed to by tagp according to the
	following rules. The call nan("n-char-sequence") is equivalent to strtod("NAN(n-char-sequence)",
	(char**)NULL); the call nan("") is equivalent to strtod("NAN()",(char**)NULL). If
	tagp does not point to an n-char sequence or an empty string, the call is equivalent to
	strtod("NAN",(char**)NULL). Calls to nanf and nanl are equivalent to the corresponding calls
	to strtof and strtold.
	Returns
	The nan functions return a quiet NaN, if available, with content indicated through tagp. If the
	implementation does not support quiet NaNs, the functions return zero.
	Forward references: the strtod, strtof, and strtold functions (7.22.1.3)

Later in 7.22.1.3 it adds
The expected form of the subject sequence is an optional plus or minus sign, then one of the
following:
	....
	— NAN or NAN(n-char-sequenceopt), ignoring case in the NAN part, where:
	n-char-sequence:
		digit
		nondigit
		n-char-sequence digit
		n-char-sequence nondigit
	The subject sequence is defined as the longest initial subsequence of the input string, starting with
	the first non-white-space character, that is of the expected form. The subject sequence contains no
	characters if the input string is not of the expected form.
 	
 	A character sequence NAN or NAN(n-char-sequenceopt) is interpreted as a quiet NaN, if
	supported in the return type, else like a subject sequence part that does not have the expected form;
	the meaning of the n-char sequence is implementation-defined.298) 
 
 	298)An implementation may use the n-char sequence to determine extra information to be represented in the NaN’s
	significand.
	
	That that "nondigit" is defined in 6.4.2.1 as
		nondigit: one of
			_ a b c d e f g h i j k l m
			n o p q r s t u v w x y z
			A B C D E F G H I J K L M
			N O P Q R S T U V W X Y Z
		digit: one of
			0 1 2 3 4 5 6 7 8 9	

 The format for printf etc is defined in C17:7.21.6 which says after a % the following appear in sequence:
	— Zero or more flags (in any order) that modify the meaning of the conversion specification.
	— An optional minimum field width. If the converted value has fewer characters than the field
	width, it is padded with spaces (by default) on the left (or right, if the left adjustment flag,
	described later, has been given) to the field width. The field width takes the form of an asterisk
	* (described later) or a nonnegative decimal integer.)
	— An optional precision that gives the minimum number of digits to appear for the d, i, o, u, x,
	and X conversions, the number of digits to appear after the decimal-point character for a, A, e,
	E, f, and F conversions, the maximum number of significant digits for the g and G conversions,
	or the maximum number of bytes to be written for s conversions. The precision takes the form
	of a period (.) followed either by an asterisk * (described later) or by an optional decimal
	integer; if only the period is specified, the precision is taken as zero. If a precision appears
	with any other conversion specifier, the behavior is undefined.
	— An optional length modifier that specifies the size of the argument.
	— A conversion specifier character that specifies the type of conversion to be applied.

 The Microsoft conventions (which don't all match the C standard) are given at https://learn.microsoft.com/en-us/cpp/c-runtime-library/format-specification-syntax-printf-and-wprintf-functions?view=msvc-170
 IBM (which is a little different again) is described at https://www.ibm.com/docs/en/i/7.6.0?topic=functions-printf-print-formatted-characters
  This allows "%3$g %2$g %1$g",a,b,c  - which would print c b a 
   It also allows %*m$ to pickup a width or precision from a numbered argument
 The use of %n$ and *m$ both come from the POSIX definition of printf - https://pubs.opengroup.org/onlinepubs/9699919799/functions/printf.html 
 POSIX.1-2024/IEEE Std 1003.1-2024/The Open Group Base Specifications Issue 8 is at https://pubs.opengroup.org/onlinepubs/9799919799/functions/printf.html 
 In these CX seems to mean something Posix unqiue (compared to C99) and this includes %n$ and *m$ 
 
  Here, check_printf() (in my_printf.c) checks against the base ISO C17 standard (which is what ya_printf is based on), or if EFORMAT is defined (in my_printf.c) checks the complete syntax accepted by ya_printf()
  
  A couple of older printf bugs are described at https://github.com/jmeubank/tdm-gcc/issues/9:
  r=printf("%5g",(double) 1000); // returns 4 and only prints "1000" !
  printf("%.5A",(double)0); // This line causes a crash (stuck in an infinite loop?) at run time !
  

Under Windows using winlibs gcc 15.2.0 (the changes for Linux should be obvious):
  C:\winlibs\winlibs-x86_64-posix-seh-gcc-15.2.0-mingw-w64ucrt-13.0.0-r2\mingw64\bin\gcc -Wall -m64 -fexcess-precision=standard -Ofast  -std=gnu99 -I. main.c ../double-double/double-double.c ../u2_64-128bits-with-two-u64/u2_64.c ../my_printf/my_printf.c ../nan_type/nan_type.c  ../fma/fmaq.c -lquadmath -static -o test.exe
Expected output:
sizeof float=4 double=8 long double=16
__SIZEOF_FLOAT__ is defined and set to 4
__SIZEOF_DOUBLE__ is defined and set to 8
__SIZEOF_LONG_DOUBLE__ is defined and is set to 16
__SIZEOF_FLOAT128__ is defined and set to 16
__SIZEOF_INT128__ is defined and set to 16
number of bits in mantissa of float is FLT_MANT_DIG=24  and max exponent is 2^FLT_MAX_EXP=128 max exponent (decimal)=FLT_MAX_10_EXP=38
number of bits in mantissa of double is DBL_MANT_DIG=53  and max exponent is 2^DBL_MAX_EXP=1024 max exponent (decimal)=DBL_MAX_10_EXP=308
number of bits in mantissa of long double is LDBL_MANT_DIG=64  and max exponent is 2^LDBL_MAX_EXP=16384 max exponent (decimal)=LDBL_MAX_10_EXP=4932
 max difference between 1 and next larger representable number for doubles is  DBL_EPSILON=((double)2.22044604925031308084726333618164062e-16L)
number of bits in mantissa of float128 is __FLT128_MANT_DIG__=113  and max exponent is 2^__FLT128_MAX_EXP__=16384 max exponent (decimal)=__FLT128_MAX_10_EXP__=4932
__GNUC__ defined, __GNUC__=15 __GNUC_MINOR__=2
__MINGW32__ defined and is set to 1
__USE_MINGW_ANSI_STDIO is defined as 0
Using UCRT for sprintf() &  snprintf()
__MINGW64__ defined and is set to 1
_UCRT defined and is set to
__MSVCRT__ defined and is set to 1
_WIN32 defined and is set to 1
_WIN64 defined and is set to 1
__x86_64 defined and is set to 1
NAN for float is defined as 0X7FC00000 which displays via sprintf as "nan"
NAN for double is defined as 0X7FF8000000000000 which displays via sprintf as "nan"
static initialisation to NAN for float gives 0X7FC00000 which displays via sprintf as "nan"
static initialisation to NAN for float gives 0X7FF8000000000000 which displays via sprintf as "nan"
-NAN for float gives 0XFFC00000 which displays via sprintf as "-nan(ind)"
-NAN for double gives 0XFFF8000000000000 which displays via sprintf as "-nan(ind)"
sqrt(-1) for float gives 0XFFC00000 which displays via sprintf as "-nan(ind)"
sqrt(-1) for double gives 0XFFF8000000000000 which displays via sprintf as "-nan(ind)"
nanf("") for float gives 0X7FC00000 which displays via sprintf as "nan"
nanf("") for double gives 0X7FF8000000000000 which displays via sprintf as "nan"
nan("") for float gives 0X7FC00000 which displays via sprintf as "nan"
nan("") for double gives 0X7FF8000000000000 which displays via sprintf as "nan"
nanl("") for float gives 0X7FC00000 which displays via sprintf as "nan"
nanl("") for double gives 0X7FF8000000000000 which displays via sprintf as "nan"
nanf("1") for float gives 0X7FC00001 which displays via sprintf as "nan"
nanf("1") for double gives 0X7FF8000020000000 which displays via sprintf as "nan"
nan("1") for float gives 0X7FC00000 which displays via sprintf as "nan"
nan("1") for double gives 0X7FF8000000000001 which displays via sprintf as "nan"
nanl("1") for float gives 0X7FC00000 which displays via sprintf as "nan"
nanl("1") for double gives 0X7FF8000000000000 which displays via sprintf as "nan"
0/0 for float gives 0XFFC00000 which displays via sprintf as "-nan(ind)"
0/0 for double gives 0XFFF8000000000000 which displays via sprintf as "-nan(ind)"
ya_is_qnan_float(NAN) returns True
ya_is_snan_float(NAN) returns False
ya_is_indefinite_float(NAN) returns False
ya_is_qnan_double(NAN) returns True
ya_is_snan_double(NAN) returns False
ya_is_indefinite_double(NAN) returns False
ya_is_qnan_longdouble(NAN) returns True
ya_is_snan_longdouble(NAN) returns False
ya_is_indefinite_longdouble(NAN) returns False
ya_is_qnan_float(-NAN) returns False
ya_is_snan_float(-NAN) returns False
ya_is_indefinite_float(-NAN) returns True
ya_is_qnan_double(-NAN) returns False
ya_is_snan_double(-NAN) returns False
ya_is_indefinite_double(-NAN) returns True
ya_is_qnan_longdouble(-NAN) returns True
ya_is_snan_longdouble(-NAN) returns False
ya_is_indefinite_longdouble(-NAN) returns False
ya_is_qnan_float(nanf("1")) returns True
ya_is_snan_float(nanf("1")) returns False
ya_is_indefinite_float(nanf("1")) returns False
ya_is_qnan_double(nan("1")) returns True
ya_is_snan_double(nan("1")) returns False
ya_is_indefinite_double(nan("1")) returns False
ya_is_qnan_longdouble(nanl("1")) returns True
ya_is_snan_longdouble(nanl("1")) returns False
ya_is_indefinite_longdouble(nanl("1")) returns False

Checking NAN is_..... functions against sprintf():
 NANs: 0 errors , 0 unexpected results from sprintf, 0 identified (incorrectly) as not nan

should be 0:
[long double] isnan(0.000000) is false!
  fpclassify(long double) gives FP_ZERO
  fpclassify(double) gives FP_ZERO
  isnan(long double=False, isnan(double)=False
should be 1:
[long double] isnan(1.000000) is false!
  fpclassify(long double) gives FP_NORMAL
  fpclassify(double) gives FP_NORMAL
  isnan(long double=False, isnan(double)=False
should be -1:
[long double] isnan(-1.000000) is false!
  fpclassify(long double) gives FP_NORMAL
  fpclassify(double) gives FP_NORMAL
  isnan(long double=False, isnan(double)=False

Checking long double functions:
 long double functions: 0 errors

Checking fma functions:
double (DBL_EPSILON = 2.22044604925031308084726333618164062e-16 so e^2=4.9303806576313237838233035330172e-32 :
1+epsilon=1.00000000000000022e+00 1+2*epsilon=1.00000000000000044e+00
   direct=0.00000000000000000e+00
      fma=4.93038065763132378e-32
     f128=4.930380657631323783823303533017414e-32
 all f128=4.930380657631323783823303533017414e-32
  - double check passed

long double (LDBL_EPSILON = 1.08420217248550443400745280086994171e-19 so e^2=1.1754943508222875079687365372222e-38 :
1+epsilon=1.000000000000000000108e+00 1+2*epsilon=1.000000000000000000217e+00
   direct=0.000000000000000000000e+00
     fmal=1.175494350822287507969e-38
     f128=0.000000000000000000000000000000000e+00
 all f128=1.175494350822287507968736537222246e-38
  - long double check passed

float128 (FLT128_EPSILON = 1.92592994438723585305597794258492732e-34 so e^2=3.7092061506874213857317352615475e-68 :
1+epsilon=1.000000000000000000000000000000000193e+00 1+2*epsilon=1.000000000000000000000000000000000385e+00
   direct=0.000000000000000000000000000000000000e+00
     fmaq=3.709206150687421385731735261547639513e-68
  - float128 check passed

double-double (DBL_EPSILON = 2.22044604925031308084726333618164062e-16 so e^2=4.9303806576313237838233035330172e-32 :
 (1+e)*(1+e) - (1+2e) gives:
   double-double=4.93038065763132378e-32 0.00000000000000000e+00
            f128=4.930380657631323783823303533017414e-32
 (1+e)*(1-e) gives (should be 1-e^2):
   double-double=1.00000000000000000e+00 -4.93038065763132378e-32
            f128=9.999999999999999999999999999999507e-01
          f128-1=-4.930380657631323783823303533017414e-32
  - double-double check passed

long double-double (LDBL_EPSILON = 1.08420217248550443400745280086994171e-19 so e^2=1.1754943508222875079687365372222e-38 :
 (1+e)*(1+e) - (1+2e) gives:
   double-double=1.175494350822287507969e-38 0.000000000000000000000e+00
            f128=1.175494350822287507968736537222246e-38
 (1+e)*(1-e) gives (should be 1-e^2):
   double-double=1.000000000000000000000e+00 -1.175494350822287507969e-38
          f128-1=-1.175494350822287507968736537222246e-38
  - long double-double check passed

float128-double-double: (FLT128_EPSILON = 1.92592994438723585305597794258492732e-34 so e^2=3.7092061506874213857317352615475e-68 :
1+epsilon=1.000000000000000000000000000000000193e+00 1+2*epsilon=1.000000000000000000000000000000000385e+00
 (1+e)*(1+e) - (1+2e) gives:
                 direct= 0.000000000000000000000000000000000000e+00
                   fmaq= 3.709206150687421385731735261547639513e-68
  as f128 double-double= 3.709206150687421385731735261547639513e-68 , 0.000000000000000000000000000000000000e+00
 (1+e)*(1-e) gives (should be 1-e^2):
  as f128 double-double= 1.000000000000000000000000000000000000e+00 , -3.709206150687421385731735261547639513e-68
  - double-double-float128 check passed


Checking for UCRT printf bugs like %#.0f when printing NAN or INF:
%#.0f:
 12.34: 12.
 -12.34: 12.
 0.34: 0.
 -0.34: 0.
 0: 0.
 -0: -0.
 NAN: n.an
 -NAN: -.nan(ind)
 INF: i.nf
 -INF: -.inf
%#.1f:
 12.34: 12.3
 -12.34: 12.3
 0.34: 0.3
 -0.34: 0.3
 0: 0.0
 -0: -0.0
 NAN: nan
 -NAN: -nan(ind)
 INF: inf
 -INF: -inf
%#.0F:
 12.34: 12.
 -12.34: 12.
 0.34: 0.
 -0.34: 0.
 0: 0.
 -0: -0.
 NAN: N.AN
 -NAN: -.NAN(IND)
 INF: I.NF
 -INF: -.INF
%#.0e:
 12.34: 1.e+01
 -12.34: 1.e+01
 0.34: 3.e-01
 -0.34: 3.e-01
 0: 0.e+00
 -0: -0.e+00
 NAN: n.an
 -NAN: -.nan(ind)
 INF: i.nf
 -INF: -.inf
%#.1e:
 12.34: 1.2e+01
 -12.34: 1.2e+01
 0.34: 3.4e-01
 -0.34: 3.4e-01
 0: 0.0e+00
 -0: -0.0e+00
 NAN: nan
 -NAN: -nan(ind)
 INF: inf
 -INF: -inf
%#.0E:
 12.34: 1.E+01
 -12.34: 1.E+01
 0.34: 3.E-01
 -0.34: 3.E-01
 0: 0.E+00
 -0: -0.E+00
 NAN: N.AN
 -NAN: -.NAN(IND)
 INF: I.NF
 -INF: -.INF
%#.0g:
 12.34: 1.e+01
 -12.34: 1.e+01
 0.34: 0.3
 -0.34: 0.3
 0: 0.
 -0: -0.
 NAN: nan
 -NAN: -nan(ind)
 INF: inf
 -INF: -inf
%#.1g:
 12.34: 1.e+01
 -12.34: 1.e+01
 0.34: 0.3
 -0.34: 0.3
 0: 0.
 -0: -0.
 NAN: nan
 -NAN: -nan(ind)
 INF: inf
 -INF: -inf
%#.0G:
 12.34: 1.E+01
 -12.34: 1.E+01
 0.34: 0.3
 -0.34: 0.3
 0: 0.
 -0: -0.
 NAN: NAN
 -NAN: -NAN(IND)
 INF: INF
 -INF: -INF
%#.0a:
 12.34: 0x2.p+3
 -12.34: 0x2.p+3
 0.34: 0x1.p-2
 -0.34: 0x1.p-2
 0: 0x0.p+0
 -0: -0x0.p+0
 NAN: n.an
 -NAN: -0x.nan(ind)
 INF: i.nf
 -INF: -0x.inf
%#.1a:
 12.34: 0x1.9p+3
 -12.34: 0x1.9p+3
 0.34: 0x1.6p-2
 -0.34: 0x1.6p-2
 0: 0x0.0p+0
 -0: -0x0.0p+0
 NAN: nan
 -NAN: -nan(ind)
 INF: inf
 -INF: -inf
%#.0A:
 12.34: 0X2.P+3
 -12.34: 0X2.P+3
 0.34: 0X1.P-2
 -0.34: 0X1.P-2
 0: 0X0.P+0
 -0: -0X0.P+0
 NAN: N.AN
 -NAN: -0X.NAN(IND)
 INF: I.NF
 -INF: -0X.INF

Fixed versions using my_printf():
 %#.0f NAN: nan
 %#.0F NAN: NAN
 %#.0e NAN: nan
 %#.0E NAN: NAN
 %#.0g NAN: nan
 %#.0G NAN: NAN
 %#.0a NAN: nan
 %#.0A NAN: NAN



*/
/*----------------------------------------------------------------------------
 * MIT License:
 *
 * Copyright (c) 2025 Peter Miller
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHOR OR COPYRIGHT HOLDER BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *--------------------------------------------------------------------------*/
#include <stdio.h>
#include <stdlib.h>
#include <quadmath.h> /* see https://gcc.gnu.org/onlinedocs/libquadmath/quadmath_005fsnprintf.html#quadmath_005fsnprintf - also needs quadmath library linking in */
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <float.h>
#include <math.h>
#include "nan_type.h"
#include "nan_type.h"
#include <inttypes.h>
#include <ctype.h>
#include <stdarg.h>
#include "../my_printf/my_printf.h"
#include "../double-double/double-double.h"


#define _mkstr(s) # s
#define mkstr(s) _mkstr(s)      /* creates "s" */

/* the line below defines GCC_OPTIMIZE_AWARE when we can use # pragma GCC optimize ("-O2") */
#define GCC_OPTIMIZE_AWARE (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 7)) || defined(__clang__)
/* code below cannot be compiled with -Ofast as this makes the compiler break some C rules that we need, so make sure of this here */
#if GCC_OPTIMIZE_AWARE
 #pragma GCC push_options
 #pragma GCC optimize ("-O3") /* cannot use Ofast, normally -O3 is OK. Note macro expansion does not work here ! */
 #if defined(_WIN32) && !defined(_WIN64)
  #pragma GCC target("sse2")
 #endif
#endif

#if 1 /* basic checks on all types based on predefined "NAN" which is a float */

#if defined(__BORLANDC__) && !defined(_UCRT) /* ie w32/w64 only under builder c++ */
 #undef NAN /* its already defined - but not a constant ! */
 const float NAN=0.0/0.0;
 // #define NAN (0.0/0.0)
#endif

static float fnan=NAN;
static double dnan=NAN;
uint64_t errs=0,nos_unexpected=0,nos_notnan=0;

// #if defined(__SIZEOF_LONG_DOUBLE__) && __SIZEOF_LONG_DOUBLE__!=16
#if !defined( _WIN64) || ( defined(__BORLANDC__) && !defined(_UCRT) )
 #define _isnanf(x) isnan(x) // _isnanf(x) only defined on windows 64?
#endif

static void check_flt(float x) 
{
 if(_isnanf(x))
 	{
	 char buff[100];
	 char *bp=buff;
	 my_sprintf(bp,"%f",x);
	 if(*bp=='-') {bp++;}
#if defined(__BORLANDC__) && !defined(_UCRT) /* ie w32/w64 only under builder c++ */
	 if(*bp=='+') {bp++;}    // gives {+/-}NAN
     if(strcmp(bp,"NAN")==0 )
        {// convert NAN to nan
         bp[0]='n'; bp[1]='a'; bp[2]='n';
        }
#endif
	 if(strcmp(bp,"nan")==0 ) 
	   {
 	 	if(!ya_is_qnan_float(x))
		  	{++errs;
		 	 my_printf("[float] output from sprintf(%f) =\"%s\" expected \"nan\"\n",x,buff);	
			 my_printf("  ya_is_qnan_float() returns %s [expected True]\n",ya_is_qnan_float(x)?"True":"False");	  
			 my_printf("  ya_is_snan_double() returns %s [expected False]\n",ya_is_snan_float(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_float() returns %s [expected False]\n",ya_is_indefinite_float(x)?"True":"False");	 	 
			} 	 	 	
	   }
	 if(strcmp(bp,"nan(snan)")==0 ) 
	   {
 	 	if(!ya_is_snan_float(x))
		  	{++errs;	 	
		 	 my_printf("[float] output from sprintf(%f) =\"%s\" expected \"nan(snan)\"\n",x,buff);	
			 my_printf("  ya_is_qnan_float() returns %s [expected False]\n",ya_is_qnan_float(x)?"True":"False");	  
			 my_printf("  ya_is_snan_float() returns %s [expected True]\n",ya_is_snan_float(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_float() returns %s [expected False]\n",ya_is_indefinite_float(x)?"True":"False");				  	  	 
			} 	 	 	
	   }
	 if(strcmp(bp,"nan(ind)")==0 )
	   {
 	 	if(!ya_is_indefinite_float(x))
		  	{++errs;	 	
		 	 my_printf("[float] output from sprintf(%f) =\"%s\" expected \"nan(ind)\"\n",x,buff);
			 my_printf("  ya_is_qnan_float() returns %s [expected False]\n",ya_is_qnan_float(x)?"True":"False");	  
			 my_printf("  ya_is_snan_float() returns [expected False]%s\n",ya_is_snan_float(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_float() returns %s [expected True]\n",ya_is_indefinite_float(x)?"True":"False");				  		  	 
			} 	 	 	
	   }	
	 if(!(strcmp(bp,"nan")==0 || strcmp(bp,"nan(snan)")==0 || strcmp(bp,"nan(ind)")==0))
	 	{nos_unexpected++; 
		 printf("[float] unexpected output from sprintf(%f) =\"%s\"\n",x,buff);
		}	   		   		 
 	}
 else
 	{printf("\nisnanf(%f) is false!\n",x);
 	 nos_notnan++;
 	}
}

static void check_dbl(double x) 
{
 if(isnan(x))
 	{
	 char buff[100];
	 char *bp=buff;
	 my_sprintf(bp,"%f",x);
	 if(*bp=='-') {bp++;}
#if defined(__BORLANDC__) && !defined(_UCRT) /* ie w32/w64 only under builder c++ */
	 if(*bp=='+') {bp++;}    // gives {+/-}NAN
     if(strcmp(bp,"NAN")==0 )
        {// convert NAN to nan
         bp[0]='n'; bp[1]='a'; bp[2]='n';
        }
#endif
	 if(strcmp(bp,"nan")==0 ) 
	   {
 	 	if(!ya_is_qnan_double(x))
		  	{++errs;
		 	 my_printf("[double] output from sprintf(%f) =\"%s\" expected \"nan\"\n",x,buff);	
			 my_printf("  ya_is_qnan_double() returns %s [expected True]\n",ya_is_qnan_double(x)?"True":"False");	  
			 my_printf("  ya_is_snan_double() returns %s [expected False]\n",ya_is_snan_double(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_double() returns %s [expected False]\n",ya_is_indefinite_double(x)?"True":"False");	 	 
			} 	 	
	   }
	 if(strcmp(bp,"nan(snan)")==0 ) 
	   {
 	 	if(!ya_is_snan_double(x))
		  	{++errs;	 	
		 	 my_printf("[double] output from sprintf(%f) =\"%s\" expected \"nan(snan)\"\n",x,buff);	
			 my_printf("  ya_is_qnan_double() returns %s [expected False]\n",ya_is_qnan_double(x)?"True":"False");	  
			 my_printf("  ya_is_snan_double() returns %s [expected True]\n",ya_is_snan_double(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_double() returns %s [expected False]\n",ya_is_indefinite_double(x)?"True":"False");				  	  	 
			} 	 	 	
	   }
	 if(strcmp(bp,"nan(ind)")==0 )
	   {
 	 	if(!ya_is_indefinite_double(x))
		  	{++errs;	 	
		 	 my_printf("[double] output from sprintf(%f) =\"%s\" expected \"nan(ind)\"\n",x,buff);
			 my_printf("  ya_is_qnan_double() returns %s [expected False]\n",ya_is_qnan_double(x)?"True":"False");	  
			 my_printf("  ya_is_snan_double() returns [expected False]%s\n",ya_is_snan_double(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_double() returns %s [expected True]\n",ya_is_indefinite_double(x)?"True":"False");				  		  	 
			} 	 	 	
	   }	
	 if(!(strcmp(bp,"nan")==0 || strcmp(bp,"nan(snan)")==0 || strcmp(bp,"nan(ind)")==0))
	 	{nos_unexpected++; 
		 printf("[double] unexpected output from sprintf(%f) =\"%s\"\n",x,buff);
		}	   		   		 
 	}
 else
 	{printf("\nisnan(%f) is false!\n",x);
 	 nos_notnan++;
 	}
} 	 


#if defined(_UCRT) && defined(__BORLANDC__)
static void check_ldbl(long double lx)
{double x=lx; // in builder C++ w64 modern isnan(LD) does not work even though sizeof(double)==sizeof(long double)
#else
static void check_ldbl(long double x)
{
#endif
 if(isnan(x)) /* no isnanl() */
 	{
	 char buff[100];
	 char *bp=buff;

	 my_sprintf(bp,"%Lf",x);

	 if(*bp=='-') {bp++;}
#if defined(__BORLANDC__) && !defined(_UCRT) /* ie w32/w64 only under builder c++ */
	 if(*bp=='+') {bp++;}    // gives {+/-}NAN
     if(strcmp(bp,"NAN")==0 )
        {// convert NAN to nan
         bp[0]='n'; bp[1]='a'; bp[2]='n';
        }
#endif
	 if(strcmp(bp,"nan")==0 ) 
	   {
 	 	if(!ya_is_qnan_longdouble(x)) 
		  	{++errs;
		 	 my_printf("[long double] output from sprintf(%Lf) =\"%s\" expected \"nan\"\n",x,buff);	
			 my_printf("  ya_is_qnan_longdouble() returns %s [expected True]\n",ya_is_qnan_longdouble(x)?"True":"False");	  
			 my_printf("  ya_is_snan_longdouble() returns %s [expected False]\n",ya_is_snan_longdouble(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_longdouble() returns %s [expected False]\n",ya_is_indefinite_longdouble(x)?"True":"False");	 	 
			}
	   }
	 if(strcmp(bp,"nan(snan)")==0 ) 
	   {
 	 	if(!ya_is_snan_longdouble(x)) 
		  	{++errs;	 	
		 	 my_printf("[long double] output from sprintf(%Lf) =\"%s\" expected \"nan(snan)\"\n",x,buff);	
			 my_printf("  ya_is_qnan_longdouble() returns %s [expected False]\n",ya_is_qnan_longdouble(x)?"True":"False");	  
			 my_printf("  ya_is_snan_longdouble() returns %s [expected True]\n",ya_is_snan_longdouble(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_longdouble() returns %s [expected False]\n",ya_is_indefinite_longdouble(x)?"True":"False");				  	  	 
			} 	 	
	   }
	 if(strcmp(bp,"nan(ind)")==0 )
	   {
 	 	if(!ya_is_indefinite_longdouble(x)) 
		  	{++errs;	 	
		 	 my_printf("[long double] output from sprintf(%Lf) =\"%s\" expected \"nan(ind)\"\n",x,buff);
			 my_printf("  ya_is_qnan_longdouble() returns %s [expected False]\n",ya_is_qnan_longdouble(x)?"True":"False");	  
			 my_printf("  ya_is_snan_longdouble() returns [expected False]%s\n",ya_is_snan_longdouble(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_longdouble() returns %s [expected True]\n",ya_is_indefinite_longdouble(x)?"True":"False");				  		  	 
			} 	 	
	   }	
	 if(!(strcmp(bp,"nan")==0 || strcmp(bp,"nan(snan)")==0 || strcmp(bp,"nan(ind)")==0))
	 	{nos_unexpected++; 	
		 my_printf("[long double] unexpected output from sprintf(%Lf) =\"%s\"\n",x,buff);	
			 my_printf("  ya_is_qnan_longdouble() returns %s\n",ya_is_qnan_longdouble(x)?"True":"False");
			 my_printf("  ya_is_snan_longdouble() returns %s\n",ya_is_snan_longdouble(x)?"True":"False");	 
			 my_printf("  ya_is_indefinite_longdouble() returns %s\n",ya_is_indefinite_longdouble(x)?"True":"False");			  
		}	   		   		 
 	}
 else
 	{		 
	 my_printf("\n[long double] isnan(%Lf) is false!\n",x);
     char *c;
     if( fpclassify(x)==FP_NAN)
        c="FP_NAN";
     else if ( fpclassify(x)==FP_INFINITE )
        c="FP_INFINITE";
     else if ( fpclassify(x)==FP_NORMAL )
        c="FP_NORMAL";
     else if ( fpclassify(x)==FP_SUBNORMAL )
        c="FP_SUBNORMAL";
     else if ( fpclassify(x)==FP_ZERO )
        c="FP_ZERO";
     else
        c="UNKNOWN !" ;
     my_printf("  fpclassify(long double) gives %s\n",c);

     double dx=x;
     if( fpclassify(dx)==FP_NAN)
        c="FP_NAN";
     else if ( fpclassify(dx)==FP_INFINITE )
        c="FP_INFINITE";
     else if ( fpclassify(dx)==FP_NORMAL )
        c="FP_NORMAL";
     else if ( fpclassify(dx)==FP_SUBNORMAL )
        c="FP_SUBNORMAL";
     else if ( fpclassify(dx)==FP_ZERO )
        c="FP_ZERO";
     else
        c="UNKNOWN !";
     my_printf("  fpclassify(double) gives %s\n",c);
     my_printf("  isnan(long double=%s, isnan(double)=%s\n", isnan(x)?"True":"False",isnan(dx)?"True":"False");
 	 nos_notnan++;
 	}
}

/* check a sample of long double maths functions - tests atanl(), sinl(),cosl(),sinhl,coshl(),sqrtl(),powl(),fabsl() as well as +,-,*,/  */
static void check_mldbl(long double ld)
{long double lr,lr1,lpi=atanl(1)+atanl(2)+atanl(3);
 double d=ld,r,r1,pi=atan(1)+atan(2)+atan(3);
 /* from   https://en.wikipedia.org/wiki/List_of_trigonometric_identities pi=arctan(1)+arctan(2)+arctan(3) - 1,2,3 can all b expressed exactly as fp numbers so this should be very accurate */
 if(lpi<3.1415926 || lpi> 3.1415927) // PI=3.14159265....
    {++errs;
     printf("  arctan(1)+arctan(2)+arctan(3)=%Lg should = PI [ as doubles = %g]\n",lpi,pi);
    }
 if((lr=fabsl(lpi-pi))>1e-15) // >1e-15 double should give at least 16 sig figs re 3.xxxxx
    {++errs;
     printf("  arctan(1)+arctan(2)+arctan(3)=%Lg should = PI as doubles = %g, difference=%Lg\n",lpi,pi,lr);
    }
 /* sin(x)^2+cos(x)^2=1 */
 lr=sinl(ld)*sinl(ld)+cosl(ld)*cosl(ld);
 r=sin(d)*sin(d)+cos(d)*cos(d);
 if(lr>1.00000001 || lr<0.99999999)
    {++errs;
     printf("  sin(%Lg)^2+cos(%Lg)^2 = %Lg should = 1 [ as doubles = %g]\n",ld,ld,lr,r);
    }
 lr1=fabsl(lr-1.0L);
 r1=fabs(r-1.0);
 if(r1>DBL_EPSILON && lr1>r1 ) // long double error should be no worse than double error (assuming double error is not 0)
    {++errs;
     printf("  sin(%Lg)^2+cos(%Lg)^2 = %Lg (error %Lg) should = 1 [ as doubles = %g (error=%g)]\n",ld,ld,lr,lr1,r,r1);
    }

 /* cosh(x)^2-sinh(x)^2=1 note sinh(x)=(e^x-e^-x)/2 and cosh(x)=(e^x+e^-x)/2 so we need to be careful of overflow  and loss of resolution due to the subtraction */
 if(fabsl(ld)>3.0L) {ld=3.0L/ld; d=ld;} // try and avoid overflow, |x|<=3 keeps sinh(x) and cosh(x)< ~ +/-10
 lr=coshl(ld)*coshl(ld)-sinhl(ld)*sinhl(ld);
 r=cosh(d)*cosh(d)-sinh(d)*sinh(d);
 if(lr>1.00000001 || lr<0.99999999)
    {++errs;
     printf("  cosh(%Lg)^2-sinh(%Lg)^2 = %.10Lg should = 1 [ as doubles = %.10g]\n",ld,ld,lr,r);
    }
 lr1=fabsl(lr-1.0L);
 r1=fabs(r-1.0);
 if(r1>DBL_EPSILON && lr1>r1) // long double error should be no worse than double error, unless double error is 0
    {++errs;
     printf("  cosh(%Lg)^2-sinh(%Lg)^2 = %Lg (error %Lg) should = 1 [ as doubles = %g (error=%g)]\n",ld,ld,lr,lr1,r,r1);
    }

 // sin(arctan(x))=x/sqrt(1+x^2)  - https://en.wikipedia.org/wiki/List_of_trigonometric_identities#Inverse_trigonometric_functions     -
 lr=sinl(atanl(ld));   // in long double
 lr1=ld/sqrtl(1.0L+powl(ld,2.0L));
 r=sin(atan(d));    // in double
 r1=d/sqrt(1.0+pow(d,2.0));
 lr=fabsl(lr-lr1); // abs error for long double
 r=fabs(r-r1); // abs error for double
 if(r>0 && lr>r) // long double error should be no worse than double error, unless double error is 0 (cannot use DBL_EPSILON here as correct result is not "1" )
    {++errs;
     printf("  sin(arctan(x))=x/sqrt(1+x^2) for x=%Lg:error for long double=%Lg, error for doubles = %g\n",ld,lr,r);
    }

}

static void check_fma(void) // do some checks on fma(), fmal() amd fmaq()
{
 // start double :
 // DBL_DIG=15,DBL_DECIMAL_DIG__ = 17 , __DBL_EPSILON__ = ((double)2.22044604925031308084726333618164062e-16L)
 // use (1+e) * (1+e) = 1+2e+e^2
 // fma(a,b,c) = a*b-c with just a single rounding on the final result
 // we check fma(1+e,1+e,-(1+2e)) which should equal e^2
 char buf128[128],buf128_e[128];
 #define DBL_DECIMAL_DIG __DBL_DECIMAL_DIG__
 {
  double one_e=1.0+DBL_EPSILON;
  double one_2e=one_e+DBL_EPSILON;
  double r_direct=(one_e*one_e)-one_2e;
  double r_fma_d=fma(one_e,one_e,-one_2e);
  __float128 r_128=(__float128)(one_e)*(__float128)(one_e)-(__float128)(one_2e);// "fma" calculated exactly using f128's
  __float128 r_exact_128=(1.0f128+2.22044604925031308084726333618164062e-16f128)*(1.0f128+2.22044604925031308084726333618164062e-16f128)-(1.0f128+2.0f128*2.22044604925031308084726333618164062e-16f128);// all values f128 - so "exact"
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  quadmath_snprintf (buf128_e, sizeof buf128,"%.33Qe",r_exact_128); // 33 is full precision for full 128bit ieee value
  printf("double (DBL_EPSILON = 2.22044604925031308084726333618164062e-16 so e^2=4.9303806576313237838233035330172e-32 :\n");//  e^2 value calculated by "Windows calculator" using its maximum resolution
  printf("1+epsilon=%.*e 1+2*epsilon=%.*e\n",DBL_DECIMAL_DIG,one_e,DBL_DECIMAL_DIG,one_2e);
  printf("   direct=%.*e\n",DBL_DECIMAL_DIG,r_direct);
  printf("      fma=%.*e\n",DBL_DECIMAL_DIG,r_fma_d);
  printf("     f128=%s\n",buf128);
  printf(" all f128=%s\n",buf128_e); 
  if(r_direct==0 && r_fma_d==(double)r_128 && (double)r_128==(double)r_exact_128 && r_fma_d==4.9303806576313237838233035330172e-32) 
  	printf("  - double check passed\n");
  else
  	printf("  - double check failed\n");  
  printf("\n");
 }
 // now long double:
 // __LDBL_DECIMAL_DIG__ 21 __LDBL_DIG__ 18
 // __LDBL_EPSILON__ 1.08420217248550443400745280086994171e-19L
 // __LDBL_MANT_DIG__ 64 __FLT128_MANT_DIG__ 113 => 2*64=128 so a float128 by itself does not have enough mantissa bits to exactly calculate the result (__DBL_MANT_DIG__ 53 so float128 is ok for that)
 // remember: you need to use my_printf() to correctly print longs...
 #define LDBL_DECIMAL_DIG __LDBL_DECIMAL_DIG__
 {
  long double one_e=1.0+LDBL_EPSILON;
  long double one_2e=one_e+LDBL_EPSILON;
  long double r_direct=(one_e*one_e)-one_2e;
  long double r_fma_d=fmal(one_e,one_e,-one_2e);
  __float128 r_128=(__float128)(one_e)*(__float128)(one_e)-(__float128)(one_2e);// "fma" calculated exactly using f128's
  // __float128 r_exact_128=(1.0f128+1.08420217248550443400745280086994171e-19f128)*(1.0f128+1.08420217248550443400745280086994171e-19f128)-(1.0f128+2.0f128*1.08420217248550443400745280086994171e-19f128);// f128 does not have enough mantissa bits to make this exact
  __float128 r_exact_128=fmaq((1.0f128+1.08420217248550443400745280086994171e-19f128),(1.0f128+1.08420217248550443400745280086994171e-19f128),-(1.0f128+2.0f128*1.08420217248550443400745280086994171e-19f128));
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  quadmath_snprintf (buf128_e, sizeof buf128,"%.33Qe",r_exact_128); // 33 is full precision for full 128bit ieee value
  my_printf("long double (LDBL_EPSILON = 1.08420217248550443400745280086994171e-19 so e^2=1.1754943508222875079687365372222e-38 :\n");//  e^2 value calculated by "Windows calculator" using its maximum resolution
  my_printf("1+epsilon=%.*Le 1+2*epsilon=%.*Le\n",LDBL_DECIMAL_DIG,one_e,LDBL_DECIMAL_DIG,one_2e);
  my_printf("   direct=%.*Le\n",LDBL_DECIMAL_DIG,r_direct);
  my_printf("     fmal=%.*Le\n",LDBL_DECIMAL_DIG,r_fma_d);
  my_printf("     f128=%s\n",buf128);// expect this to give zero
  my_printf(" all f128=%s\n",buf128_e); // using fmaq => note the library one works, so don't need to include my own version..
  if(r_direct==0 && r_fma_d==(long double)r_exact_128 && r_128==0 && r_fma_d==1.1754943508222875079687365372222e-38L) 
  	printf("  - long double check passed\n");
  else
  	printf("  - long double check failed\n");  
  printf("\n");  
  
 }
 
 // now __float128: - this is simpler as there is nothing more accurate to compare it with (other than fmaq())
 // __FLT128_DECIMAL_DIG__ 36 __FLT128_DIG__ 33
 // __FLT128_EPSILON__ 1.92592994438723585305597794258492732e-34F128

 #define FLT128_DECIMAL_DIG __FLT128_DECIMAL_DIG__
 {
  __float128 one_e=1.0+FLT128_EPSILON;
  __float128 one_2e=one_e+FLT128_EPSILON;
  __float128 r_direct=(one_e*one_e)-one_2e;
  __float128 r_fma_d=fmaq(one_e,one_e,-one_2e);

  my_printf("float128 (FLT128_EPSILON = 1.92592994438723585305597794258492732e-34 so e^2=3.7092061506874213857317352615475e-68 :\n"); //  e^2 value calculated by "Windows calculator" using its maximum resolution
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,one_e); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,one_2e);  
  my_printf("1+epsilon=%s 1+2*epsilon=%s\n",buf128,buf128_e);
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r_direct); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r_fma_d); 
  my_printf("   direct=%s\n",buf128);
  my_printf("     fmaq=%s\n",buf128_e);
  if(r_direct==0 && (long double)r_fma_d==3.7092061506874213857317352615475e-68L) 
  	printf("  - float128 check passed\n");
  else
  	printf("  - float128 check failed\n");  
  printf("\n");  
 } 
 
 // now look at double-double functions
 // start double :
 // DBL_DIG=15,DBL_DECIMAL_DIG__ = 17 , __DBL_EPSILON__ = ((double)2.22044604925031308084726333618164062e-16L)
 // use (1+e) * (1+e) = 1+2e+e^2
 // fma(a,b,c) = a*b-c with just a single rounding on the final result
 // we check fma(1+e,1+e,-(1+2e)) which should equal e^2
 {
  double one_e_h=1.0,one_e_l=DBL_EPSILON;
  double one_2e_h=1.0,one_2e_l=one_e_l+one_e_l;

  __float128 r_128=((__float128)(one_e_h)+(__float128)(one_e_l))*((__float128)(one_e_h)+(__float128)(one_e_l))-((__float128)(one_2e_h)+(__float128)(one_2e_l));// "fma" calculated exactly using f128's
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
//
  printf("double-double (DBL_EPSILON = 2.22044604925031308084726333618164062e-16 so e^2=4.9303806576313237838233035330172e-32 :\n");//  e^2 value calculated by "Windows calculator" using its maximum resolution
  //printf("1+epsilon=%.*e 1+2*epsilon=%.*e\n",DBL_DECIMAL_DIG,one_e,DBL_DECIMAL_DIG,one_2e);
  printf(" (1+e)*(1+e) - (1+2e) gives:\n");
  double r1h,r1l;
  mult_dd_dd(&r1h,&r1l,one_e_h,one_e_l,one_e_h,one_e_l); //(1+e)*(1+e)
  // printf("  mult_dd_dd =%.*e %.*e\n",DBL_DECIMAL_DIG,r1h,DBL_DECIMAL_DIG,r1l);
  sub_dd_dd(&r1h,&r1l,r1h,r1l,one_2e_h,one_2e_l);
  printf("   double-double=%.*e %.*e\n",DBL_DECIMAL_DIG,r1h,DBL_DECIMAL_DIG,r1l);
  printf("            f128=%s\n",buf128);
  // now do (1+e)*(1-e) = 1+e^2
  printf(" (1+e)*(1-e) gives (should be 1-e^2):\n");
  double r2h,r2l;
  mult_dd_dd(&r2h,&r2l,1.0,DBL_EPSILON,1.0,-DBL_EPSILON); //(1+e)*(1-e)
  printf("   double-double=%.*e %.*e\n",DBL_DECIMAL_DIG,r2h,DBL_DECIMAL_DIG,r2l);
  //r_128=((__float128)(one_e_h)+(__float128)(one_e_l))*((__float128)(one_e_h)-(__float128)(one_e_l));// calculated exactly using f128's
  r_128=(1.0f128+2.22044604925031308084726333618164062e-16f128)*(1.0f128-2.22044604925031308084726333618164062e-16f128);// calculated exactly using f128's
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  printf("            f128=%s\n",buf128);  
  // calc r_128-1
  r_128-=1.0f128;// calculated exactly using f128's
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  printf("          f128-1=%s\n",buf128);    

  if(r1h==4.9303806576313237838233035330172e-32 && r1l==0.0 && (double)r_128==(double)((__float128)r2h+(__float128)r2l - 1.0f128) && (double)r_128==-4.9303806576313237838233035330172e-32) 
  	printf("  - double-double check passed\n");
  else
  	printf("  - double-double check failed\n");   	
  printf("\n");
 } 
 // now for long double-long double 
 {
  long double one_e_h=1.0,one_e_l=LDBL_EPSILON;
  long double one_2e_h=1.0,one_2e_l=one_e_l+one_e_l;
  __float128 r_128=fmaq((1.0f128+1.08420217248550443400745280086994171e-19f128),(1.0f128+1.08420217248550443400745280086994171e-19f128),-(1.0f128+2.0f128*1.08420217248550443400745280086994171e-19f128));
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  my_printf("long double-double (LDBL_EPSILON = 1.08420217248550443400745280086994171e-19 so e^2=1.1754943508222875079687365372222e-38 :\n");//  e^2 value calculated by "Windows calculator" using its maximum resolution  

  printf(" (1+e)*(1+e) - (1+2e) gives:\n");
  long double r1h,r1l;
  mult_ldd_ldd(&r1h,&r1l,one_e_h,one_e_l,one_e_h,one_e_l); //(1+e)*(1+e)
  sub_ldd_ldd(&r1h,&r1l,r1h,r1l,one_2e_h,one_2e_l);
  my_printf("   double-double=%.*Le %.*Le\n",LDBL_DECIMAL_DIG,r1h,LDBL_DECIMAL_DIG,r1l);
  printf("            f128=%s\n",buf128);
  // now do (1+e)*(1-e) = 1+e^2
  printf(" (1+e)*(1-e) gives (should be 1-e^2):\n");
  long double r2h,r2l;
  mult_ldd_ldd(&r2h,&r2l,1.0L,LDBL_EPSILON,1.0L,-LDBL_EPSILON); //(1+e)*(1-e)
  my_printf("   double-double=%.*Le %.*Le\n",LDBL_DECIMAL_DIG,r2h,LDBL_DECIMAL_DIG,r2l);

  r_128=fmaq((1.0f128+1.08420217248550443400745280086994171e-19f128),(1.0f128-1.08420217248550443400745280086994171e-19f128),-1.0f128);// calculated exactly using f128's - need fmaq so have to calculate "-1"
  quadmath_snprintf (buf128, sizeof buf128,"%.33Qe",r_128); // 33 is full precision for full 128bit ieee value
  printf("          f128-1=%s\n",buf128);    

  if(r1h==1.1754943508222875079687365372222e-38L  && r1l==0.0 && (double)r_128==(double)((__float128)r2l) && r2h==1.0L && (double)r_128==-1.1754943508222875079687365372222e-38L) 
  	printf("  - long double-double check passed\n");
  else
  	printf("  - long double-double check failed\n");   	
  printf("\n");
 } 

 // now for f128-f128 
 // __FLT128_DECIMAL_DIG__ 36 __FLT128_DIG__ 33
 // __FLT128_EPSILON__ 1.92592994438723585305597794258492732e-34F128
 {
  __float128 one_e=1.0+FLT128_EPSILON;
  __float128 one_2e=one_e+FLT128_EPSILON;
  __float128 one_e_h=1.0f128,one_e_l=FLT128_EPSILON;
  __float128 one_2e_h=1.0f128,one_2e_l=FLT128_EPSILON+FLT128_EPSILON;
  __float128 r_direct=(one_e*one_e)-one_2e;
  __float128 r_fma_d=fmaq(one_e,one_e,-one_2e);

  my_printf("float128-double-double: (FLT128_EPSILON = 1.92592994438723585305597794258492732e-34 so e^2=3.7092061506874213857317352615475e-68 :\n"); //  e^2 value calculated by "Windows calculator" using its maximum resolution
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,one_e); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,one_2e);  
  my_printf("1+epsilon=%s 1+2*epsilon=%s\n",buf128,buf128_e);
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r_direct); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r_fma_d); 
  my_printf(" (1+e)*(1+e) - (1+2e) gives:\n"); 
  my_printf("                 direct= %s\n",buf128);
  my_printf("                   fmaq= %s\n",buf128_e);
  
  __float128 r1h,r1l;
  f128_mult_dd_dd(&r1h,&r1l,one_e_h,one_e_l,one_e_h,one_e_l); //(1+e)*(1+e)
  f128_sub_dd_dd(&r1h,&r1l,r1h,r1l,one_2e_h,one_2e_l);  
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r1h); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r1l);   
  printf("  as f128 double-double= %s , %s\n",buf128,buf128_e);
  
  // now do (1+e)*(1-e) = 1+e^2
  printf(" (1+e)*(1-e) gives (should be 1-e^2):\n");
  __float128 r2h,r2l;
  f128_mult_dd_dd(&r2h,&r2l,one_e_h,one_e_l,one_e_h,-one_e_l); //(1+e)*(1-e)
  // f128_sub_dd_dd(&r1h,&r1l,r1h,r1l,one_2e_h,one_2e_l);  
  quadmath_snprintf (buf128, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r2h); 
  quadmath_snprintf (buf128_e, sizeof buf128,"%.*Qe",FLT128_DECIMAL_DIG,r2l);   
  printf("  as f128 double-double= %s , %s\n",buf128,buf128_e);
  
  if((long double)r1h==3.7092061506874213857317352615475e-68L && r1l==0.0 &&  r2h==1.0L && (long double)r2l==-3.7092061506874213857317352615475e-68L) 
  	printf("  - double-double-float128 check passed\n");
  else
  	printf("  - double-double-float128 check failed\n");  
  printf("\n");  
 } 

}
 
 
 


int main(int argc, char *argv[])
{
 printf("sizeof float=%zd double=%zd long double=%zd\n",sizeof(float),sizeof(double),sizeof(long double));

#if defined(__SIZEOF_FLOAT__)
 printf("__SIZEOF_FLOAT__ is defined and set to %d\n",__SIZEOF_FLOAT__);
#endif
#if defined(__SIZEOF_DOUBLE__)
 printf("__SIZEOF_DOUBLE__ is defined and set to %d\n",__SIZEOF_DOUBLE__);
#endif
#if defined(__SIZEOF_LONG_DOUBLE__)
 printf("__SIZEOF_LONG_DOUBLE__ is defined and is set to %d\n",__SIZEOF_LONG_DOUBLE__);
#endif
#if defined(__SIZEOF_FLOAT128__)
 printf("__SIZEOF_FLOAT128__ is defined and set to %d\n",__SIZEOF_FLOAT128__);
#endif
#if defined(__SIZEOF_INT128__)
 printf("__SIZEOF_INT128__ is defined and set to %d\n",__SIZEOF_INT128__);
#endif
 printf("number of bits in mantissa of float is FLT_MANT_DIG=%d  and max exponent is 2^FLT_MAX_EXP=%d max exponent (decimal)=FLT_MAX_10_EXP=%d\n",FLT_MANT_DIG, FLT_MAX_EXP,FLT_MAX_10_EXP );
 printf("number of bits in mantissa of double is DBL_MANT_DIG=%d  and max exponent is 2^DBL_MAX_EXP=%d max exponent (decimal)=DBL_MAX_10_EXP=%d\n",DBL_MANT_DIG, DBL_MAX_EXP,DBL_MAX_10_EXP );
 printf("number of bits in mantissa of long double is LDBL_MANT_DIG=%d  and max exponent is 2^LDBL_MAX_EXP=%d max exponent (decimal)=LDBL_MAX_10_EXP=%d\n",LDBL_MANT_DIG, LDBL_MAX_EXP,LDBL_MAX_10_EXP );
 printf(" max difference between 1 and next larger representable number for doubles is  DBL_EPSILON=%s\n",mkstr(DBL_EPSILON));
#ifdef __FLT128_MANT_DIG__
 printf("number of bits in mantissa of float128 is __FLT128_MANT_DIG__=%d  and max exponent is 2^__FLT128_MAX_EXP__=%d max exponent (decimal)=__FLT128_MAX_10_EXP__=%d\n",__FLT128_MANT_DIG__, __FLT128_MAX_EXP__,__FLT128_MAX_10_EXP__ );
#endif
#ifdef  __BORLANDC__
  printf("__BORLANDC__ is defined as\"%s\"\n",mkstr(__BORLANDC__));
#endif
#ifdef __clang__
 printf("__clang__ defined and is set to %s\n",mkstr(__clang__));
#endif
#ifdef __GNUC__
 printf("__GNUC__ defined, __GNUC__=%u __GNUC_MINOR__=%u\n",__GNUC__ ,__GNUC_MINOR__);
#endif
#ifdef __MINGW32__ 
 printf("__MINGW32__ defined and is set to %s\n",mkstr(__MINGW32__));
 #ifdef __USE_MINGW_ANSI_STDIO
  printf("__USE_MINGW_ANSI_STDIO is defined as %d\n",(int)(__USE_MINGW_ANSI_STDIO));
 #else
  printf("__USE_MINGW_ANSI_STDIO is NOT defined\n");
 #endif
 #if defined(__USE_MINGW_ANSI_STDIO) && __USE_MINGW_ANSI_STDIO==1
  printf("Using %s() for sprintf() & snprintf()\n","__mingw_...");
 #elif defined(_UCRT)
  printf("Using UCRT for sprintf() &  snprintf()\n");
 #else
  printf("Using %s() for sprintf() &  snprintf()\n","__ms_...");
 #endif
#else
 printf("__MINGW32__ is not defined\n");
#endif 
#ifdef __MINGW64__
 printf("__MINGW64__ defined and is set to %s\n",mkstr(__MINGW64__));
#endif
#ifdef _CRTBLD
 printf("_CRTBLD defined and is set to %s\n",mkstr(_CRTBLD));
#endif
#ifdef _UCRT
 printf("_UCRT defined and is set to %s\n",mkstr(_UCRT));
#endif
#ifdef __MSVCRT__
 printf("__MSVCRT__ defined and is set to %s\n",mkstr(__MSVCRT__));
#endif
#ifdef  _WIN32 /* true even on w64 */
 printf("_WIN32 defined and is set to %s\n",mkstr(_WIN32));
#endif
#ifdef  _WIN64 /* true even on w64 */
 printf("_WIN64 defined and is set to %s\n",mkstr(_WIN64));
#endif

#ifdef  __x86_64 /* true even on w64 */
 printf("__x86_64 defined and is set to %s\n",mkstr(__x86_64));
#endif

 /* "intel" format 80 bit packed into 16 bytes has LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384
  float has a sign bit, 8 exponent bits and 23 bits in the mantissa 
  double has a sign bit, 11 exponent bits and 52 bits in the mantissa 
  float128 has has a sign bit, 15 exponent bits and 112 bits in the mantissa (giving 128 bits total)
  float80 has a sign bit, 15 exponent bits and 64 bits in the mantissa (there is no "hidden bit" in the mantissa so the 1st mantissa bit is normally 1
  see https://en.wikipedia.org/wiki/Extended_precision for more information on float80
 */
 
  union _f_andi32
		{float uf;
		 uint32_t ui;
		} f_i;
  union _d_andi64
		{double uf;
		 uint64_t ui;
		} d_i;
				
 f_i.uf=NAN;
 printf("NAN for float is defined as 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=NAN;
 printf("NAN for double is defined as 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);
 
 f_i.uf=fnan;
 printf("static initialisation to NAN for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=dnan;
 printf("static initialisation to NAN for float gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);
 
 f_i.uf=-NAN;
 printf("-NAN for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=-NAN;
 printf("-NAN for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf); 
 
 f_i.uf=sqrtf(-1.0f);
 printf("sqrt(-1) for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=sqrt(-1.0);
 printf("sqrt(-1) for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf); 
 
 // gcc on windows give nan("") = NAN
 f_i.uf=nanf("");
 printf("nanf(\"\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nanf("");
 printf("nanf(\"\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);  
 
 f_i.uf=nan("");
 printf("nan(\"\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nan("");
 printf("nan(\"\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);  

 f_i.uf=nanl("");
 printf("nanl(\"\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nanl("");
 printf("nanl(\"\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);   
 // now try "1" as argument
 // gcc on windows gives nan("1") a different value to nan("") - but it still displays by sprintf as "nan"
 f_i.uf=nanf("1");
 printf("nanf(\"1\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nanf("1");
 printf("nanf(\"1\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);  
 
 f_i.uf=nan("1");
 printf("nan(\"1\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nan("1");
 printf("nan(\"1\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);  

 f_i.uf=nanl("1");
 printf("nanl(\"1\") for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=nanl("1");
 printf("nanl(\"1\") for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);   
 

 f_i.uf=0.0f/0.0f;
 printf("0/0 for float gives 0X%X which displays via sprintf as \"%g\"\n",f_i.ui,f_i.uf);
 d_i.uf=0.0/0.0;
 printf("0/0 for double gives 0X%llX which displays via sprintf as \"%g\"\n",d_i.ui,d_i.uf);
 
 printf("ya_is_qnan_float(NAN) returns %s\n",ya_is_qnan_float(NAN)?"True":"False");
 printf("ya_is_snan_float(NAN) returns %s\n",ya_is_snan_float(NAN)?"True":"False");
 printf("ya_is_indefinite_float(NAN) returns %s\n",ya_is_indefinite_float(NAN)?"True":"False");
 
 printf("ya_is_qnan_double(NAN) returns %s\n",ya_is_qnan_double(NAN)?"True":"False");
 printf("ya_is_snan_double(NAN) returns %s\n",ya_is_snan_double(NAN)?"True":"False");
 printf("ya_is_indefinite_double(NAN) returns %s\n",ya_is_indefinite_double(NAN)?"True":"False");
 
 printf("ya_is_qnan_longdouble(NAN) returns %s\n",ya_is_qnan_longdouble(NAN)?"True":"False");
 printf("ya_is_snan_longdouble(NAN) returns %s\n",ya_is_snan_longdouble(NAN)?"True":"False");
 printf("ya_is_indefinite_longdouble(NAN) returns %s\n",ya_is_indefinite_longdouble(NAN)?"True":"False");  
 // now for -NAN
 printf("ya_is_qnan_float(-NAN) returns %s\n",ya_is_qnan_float(-NAN)?"True":"False");
 printf("ya_is_snan_float(-NAN) returns %s\n",ya_is_snan_float(-NAN)?"True":"False");
 printf("ya_is_indefinite_float(-NAN) returns %s\n",ya_is_indefinite_float(-NAN)?"True":"False");
 
 printf("ya_is_qnan_double(-NAN) returns %s\n",ya_is_qnan_double(-NAN)?"True":"False");
 printf("ya_is_snan_double(-NAN) returns %s\n",ya_is_snan_double(-NAN)?"True":"False");
 printf("ya_is_indefinite_double(-NAN) returns %s\n",ya_is_indefinite_double(-NAN)?"True":"False");
 
 printf("ya_is_qnan_longdouble(-NAN) returns %s\n",ya_is_qnan_longdouble(-NAN)?"True":"False");
 printf("ya_is_snan_longdouble(-NAN) returns %s\n",ya_is_snan_longdouble(-NAN)?"True":"False");
 printf("ya_is_indefinite_longdouble(-NAN) returns %s\n",ya_is_indefinite_longdouble(-NAN)?"True":"False");   
   
 // now for nanX("1") where X matches type of function
 printf("ya_is_qnan_float(nanf(\"1\")) returns %s\n",ya_is_qnan_float(nanf("1"))?"True":"False");
 printf("ya_is_snan_float(nanf(\"1\")) returns %s\n",ya_is_snan_float(nanf("1"))?"True":"False");
 printf("ya_is_indefinite_float(nanf(\"1\")) returns %s\n",ya_is_indefinite_float(nanf("1"))?"True":"False");
 
 printf("ya_is_qnan_double(nan(\"1\")) returns %s\n",ya_is_qnan_double(nan("1"))?"True":"False");
 printf("ya_is_snan_double(nan(\"1\")) returns %s\n",ya_is_snan_double(nan("1"))?"True":"False");
 printf("ya_is_indefinite_double(nan(\"1\")) returns %s\n",ya_is_indefinite_double(nan("1"))?"True":"False");
 
 printf("ya_is_qnan_longdouble(nanl(\"1\")) returns %s\n",ya_is_qnan_longdouble(nanl("1"))?"True":"False");
 printf("ya_is_snan_longdouble(nanl(\"1\")) returns %s\n",ya_is_snan_longdouble(nanl("1"))?"True":"False");
 printf("ya_is_indefinite_longdouble(nanl(\"1\")) returns %s\n",ya_is_indefinite_longdouble(nanl("1"))?"True":"False");     
 
 // now check is_... functions against sprintf()
 printf("\nChecking NAN is_..... functions against sprintf():\n");
 float testf[]={-NAN,-nanf(""),-nanf("1"),nanf("1"),nanf(""),NAN,0.0f/0.0f};
 double testd[]={-NAN,-nan(""),-nan("1"),nan("1"),nan(""),NAN,0.0/0.0};
 long double testld[]={-NAN,-nanl(""),-nanl("1"),nanl("1"),nanl(""),NAN,0.0L/0.0L};
 for(int i=0;i<sizeof(testf)/sizeof(testf[0]);++i)
 	{check_flt(testf[i]);
 	 check_dbl(testd[i]);
 	 check_ldbl(testld[i]);
 	}
 printf(" NANs: %llu errors , %llu unexpected results from sprintf, %llu identified (incorrectly) as not nan\n",errs,nos_unexpected,nos_notnan);
#if defined(_UCRT) && defined(__BORLANDC__)
 printf("  remember: for C++ Builder 12 with W64 bit modern target fpclassify(long double) and therefore isnan(long double) etc do not work correctly - that check is disbaled here!\n");
#endif
 printf("\n");
 // check ld not nan's - proves sprintf of long doubles does not work when using the UCRT
 printf("should be 0:");
 check_ldbl(0.0);
 printf("should be 1:");
 check_ldbl(1.0);
 printf("should be -1:");
 check_ldbl(-1.0);

#if 1
 /* do more checks on long doubles that are normal numbers */
 // 355.0L/113.0L = PI to six decimal places - (relative error of about 8E−8)
 errs=0;
 printf("\nChecking long double functions:\n");
 long double testmld[]={-100.0L,-10.0L,-355.0L/113.0L,-1.0L,-0.5L,-0.1L,-0.01L,0.0L,0.01L,0.1L,0.5L,1.0L,355.0L/113.0L,10.0L,100.0L};
 for(int i=0;i<sizeof(testmld)/sizeof(testmld[0]);++i)
 	{
 	 check_mldbl(testmld[i]);
 	}
 printf(" long double functions: %llu errors\n\n",errs);
#endif

#if 1
 printf("Checking fma functions:\n");
 check_fma(); // do some checks on fma(), fmal() amd fmaq()
 printf("\n");
#endif

#if  defined(_UCRT) 
 // check for UCRT bugs - note the printf() in MSVCRT is even worse than the CRT (failing many more tests than the UCRT and not supporting any new C99 functionality)
 printf("Checking for UCRT printf bugs like %%#.0f when printing NAN or INF:\n");
 // %f formats - some errors for %#.0f & %#.0F 
 printf("%%#.0f:\n"); // bad
 printf(" 12.34: %#.0f\n",12.34);
 printf(" -12.34: %#.0f\n",12.34);
 printf(" 0.34: %#.0f\n",0.34);
 printf(" -0.34: %#.0f\n",0.34);
 printf(" 0: %#.0f\n",0.0);
 printf(" -0: %#.0f\n",-0.0); 
 printf(" NAN: %#.0f\n",NAN);
 printf(" -NAN: %#.0f\n",-NAN);
 printf(" INF: %#.0f\n",HUGE_VAL);
 printf(" -INF: %#.0f\n",-HUGE_VAL);
 
 printf("%%#.1f:\n"); // this is OK !
 printf(" 12.34: %#.1f\n",12.34);
 printf(" -12.34: %#.1f\n",12.34);
 printf(" 0.34: %#.1f\n",0.34);
 printf(" -0.34: %#.1f\n",0.34);
 printf(" 0: %#.1f\n",0.0);
 printf(" -0: %#.1f\n",-0.0); 
 printf(" NAN: %#.1f\n",NAN);
 printf(" -NAN: %#.1f\n",-NAN);
 printf(" INF: %#.1f\n",HUGE_VAL);
 printf(" -INF: %#.1f\n",-HUGE_VAL); 
 
 printf("%%#.0F:\n"); // bad
 printf(" 12.34: %#.0F\n",12.34);
 printf(" -12.34: %#.0F\n",12.34);
 printf(" 0.34: %#.0F\n",0.34);
 printf(" -0.34: %#.0F\n",0.34);
 printf(" 0: %#.0F\n",0.0);
 printf(" -0: %#.0F\n",-0.0); 
 printf(" NAN: %#.0F\n",NAN);
 printf(" -NAN: %#.0F\n",-NAN);
 printf(" INF: %#.0F\n",HUGE_VAL);
 printf(" -INF: %#.0F\n",-HUGE_VAL);
 
 // %e formats - some errors for %#.0e & %#.0E
 printf("%%#.0e:\n"); // bad
 printf(" 12.34: %#.0e\n",12.34);
 printf(" -12.34: %#.0e\n",12.34);
 printf(" 0.34: %#.0e\n",0.34);
 printf(" -0.34: %#.0e\n",0.34);
 printf(" 0: %#.0e\n",0.0);
 printf(" -0: %#.0e\n",-0.0); 
 printf(" NAN: %#.0e\n",NAN);
 printf(" -NAN: %#.0e\n",-NAN);
 printf(" INF: %#.0e\n",HUGE_VAL);
 printf(" -INF: %#.0e\n",-HUGE_VAL); 
 
 
 printf("%%#.1e:\n"); // OK
 printf(" 12.34: %#.1e\n",12.34);
 printf(" -12.34: %#.1e\n",12.34);
 printf(" 0.34: %#.1e\n",0.34);
 printf(" -0.34: %#.1e\n",0.34);
 printf(" 0: %#.1e\n",0.0);
 printf(" -0: %#.1e\n",-0.0); 
 printf(" NAN: %#.1e\n",NAN);
 printf(" -NAN: %#.1e\n",-NAN);
 printf(" INF: %#.1e\n",HUGE_VAL);
 printf(" -INF: %#.1e\n",-HUGE_VAL);  
 
 printf("%%#.0E:\n"); // bad
 printf(" 12.34: %#.0E\n",12.34);
 printf(" -12.34: %#.0E\n",12.34);
 printf(" 0.34: %#.0E\n",0.34);
 printf(" -0.34: %#.0E\n",0.34);
 printf(" 0: %#.0E\n",0.0);
 printf(" -0: %#.0E\n",-0.0); 
 printf(" NAN: %#.0E\n",NAN);
 printf(" -NAN: %#.0E\n",-NAN);
 printf(" INF: %#.0E\n",HUGE_VAL);
 printf(" -INF: %#.0E\n",-HUGE_VAL);  
 
 
 // %g formats - all OK !
 printf("%%#.0g:\n"); // OK
 printf(" 12.34: %#.0g\n",12.34);
 printf(" -12.34: %#.0g\n",12.34);
 printf(" 0.34: %#.0g\n",0.34);
 printf(" -0.34: %#.0g\n",0.34);
 printf(" 0: %#.0g\n",0.0);
 printf(" -0: %#.0g\n",-0.0); 
 printf(" NAN: %#.0g\n",NAN);
 printf(" -NAN: %#.0g\n",-NAN);
 printf(" INF: %#.0g\n",HUGE_VAL);
 printf(" -INF: %#.0g\n",-HUGE_VAL); 
 
 
 printf("%%#.1g:\n"); // OK
 printf(" 12.34: %#.1g\n",12.34);
 printf(" -12.34: %#.1g\n",12.34);
 printf(" 0.34: %#.1g\n",0.34);
 printf(" -0.34: %#.1g\n",0.34);
 printf(" 0: %#.1g\n",0.0);
 printf(" -0: %#.1g\n",-0.0); 
 printf(" NAN: %#.1g\n",NAN);
 printf(" -NAN: %#.1g\n",-NAN);
 printf(" INF: %#.1g\n",HUGE_VAL);
 printf(" -INF: %#.1g\n",-HUGE_VAL);  
 
 printf("%%#.0G:\n"); // OK
 printf(" 12.34: %#.0G\n",12.34);
 printf(" -12.34: %#.0G\n",12.34);
 printf(" 0.34: %#.0G\n",0.34);
 printf(" -0.34: %#.0G\n",0.34);
 printf(" 0: %#.0G\n",0.0);
 printf(" -0: %#.0G\n",-0.0); 
 printf(" NAN: %#.0G\n",NAN);
 printf(" -NAN: %#.0G\n",-NAN);
 printf(" INF: %#.0G\n",HUGE_VAL);
 printf(" -INF: %#.0G\n",-HUGE_VAL); 
 
 // %a/A formats
  // %g formats - all OK !
 printf("%%#.0a:\n"); // OK
 printf(" 12.34: %#.0a\n",12.34);
 printf(" -12.34: %#.0a\n",12.34);
 printf(" 0.34: %#.0a\n",0.34);
 printf(" -0.34: %#.0a\n",0.34);
 printf(" 0: %#.0a\n",0.0);
 printf(" -0: %#.0a\n",-0.0); 
 printf(" NAN: %#.0a\n",NAN);
 printf(" -NAN: %#.0a\n",-NAN);
 printf(" INF: %#.0a\n",HUGE_VAL);
 printf(" -INF: %#.0a\n",-HUGE_VAL); 
 
 
 printf("%%#.1a:\n"); // OK
 printf(" 12.34: %#.1a\n",12.34);
 printf(" -12.34: %#.1a\n",12.34);
 printf(" 0.34: %#.1a\n",0.34);
 printf(" -0.34: %#.1a\n",0.34);
 printf(" 0: %#.1a\n",0.0);
 printf(" -0: %#.1a\n",-0.0); 
 printf(" NAN: %#.1a\n",NAN);
 printf(" -NAN: %#.1a\n",-NAN);
 printf(" INF: %#.1a\n",HUGE_VAL);
 printf(" -INF: %#.1a\n",-HUGE_VAL);  
 
 printf("%%#.0A:\n"); // OK
 printf(" 12.34: %#.0A\n",12.34);
 printf(" -12.34: %#.0A\n",12.34);
 printf(" 0.34: %#.0A\n",0.34);
 printf(" -0.34: %#.0A\n",0.34);
 printf(" 0: %#.0A\n",0.0);
 printf(" -0: %#.0A\n",-0.0); 
 printf(" NAN: %#.0A\n",NAN);
 printf(" -NAN: %#.0A\n",-NAN);
 printf(" INF: %#.0A\n",HUGE_VAL);
 printf(" -INF: %#.0A\n",-HUGE_VAL); 
 
 
 printf("\nFixed versions using my_printf():\n");
 my_printf(" %%#.0f NAN: %#.0f\n",NAN);
 my_printf(" %%#.0F NAN: %#.0F\n",NAN);
 my_printf(" %%#.0e NAN: %#.0e\n",NAN);
 my_printf(" %%#.0E NAN: %#.0E\n",NAN);
 my_printf(" %%#.0g NAN: %#.0g\n",NAN);
 my_printf(" %%#.0G NAN: %#.0G\n",NAN);
 my_printf(" %%#.0a NAN: %#.0a\n",NAN);
 my_printf(" %%#.0A NAN: %#.0A\n",NAN); 
#endif
#if defined(__BORLANDC__)
 fprintf(stderr,"Finished - press return to exit:");
 getchar();
#endif
 return 0;
}

#elif 1 /* check doubles - cannot check all doubles in a reasonable time, so only check values that I believe are NAN based on below:
   static bool bits_is_nan_u64(uint64_t u) {
    uint64_t exp = (u >> 52) & 0x7FF;
    uint64_t frac = u & 0xFFFFFFFFFFFFFULL;
    return (exp == 0x7FF && frac != 0);
	}
	even then (as commented in the code below) we can only check a small sample of these...
 */
 /* results for nan_test-0v3:
	 .
	isnan(0X7FF0000000000000) is false!
	................
	isnan(0XFFF0000000000000) is false!
	...............
	536870910 bit images that give NAN found from 0X7FF0000001000000 to 0XFFFFFFFFFF000000
	268435455 bit images that give qNAN found from 0X7FF8000000000000 to 0XFFFFFFFFFF000000
	268435454 bit images that give sNAN found from 0X7FF0000001000000 to 0XFFF7FFFFFF000000
	1 bit images that give iNAN found from 0XFFF8000000000000 to 0XFFF8000000000000
	From sprintf():
	 268435455 bit images that give nan found from 0X7FF8000000000000 to 0XFFFFFFFFFF000000
	 268435454 bit images that give nan(snan) found from 0X7FF0000001000000 to 0XFFF7FFFFFF000000
	 1 bit images that give nan(ind) found from 0XFFF8000000000000 to 0XFFF8000000000000
	 0 bit images that give something else!
	
	0 differences between double functions in nan_type.c and UCRT's sprintf
	
	--------------------------------
	Process exited after 35.44 seconds with return value 0
 */
int main(int argc, char *argv[]) 
{
 uint64_t nos_nan=0,nos_qnan=0,nos_snan=0,nos_inan=0;
 uint64_t first_nan=0,first_qnan=0,first_snan=0,first_inan=0;
 uint64_t last_nan=0,last_qnan=0,last_snan=0,last_inan=0;
 uint64_t nos_neg_nan=0,nos_unexpected=0;
 uint64_t nos_sqnan=0,nos_ssnan=0,nos_sinan=0;
 uint64_t first_sqnan=0,first_ssnan=0,first_sinan=0;
 uint64_t last_sqnan=0,last_ssnan=0,last_sinan=0; 
 union _f_andi64
		{double uf;
		 uint64_t ui;
		} f_i;
 const uint64_t i_inc=0x1000000; // ideally this would be 1 but that would take 7.2 years on my PC ! Needs to be a power of 2. 0x1000000 takes 38.55 secs
 uint64_t errs=0; // differences between functions in nan_type.c and sprintf()
 for(uint64_t i=0x7FF0000000000000ULL;i!=0;i+=i_inc)
 	{// check all expected nan's note 1st bit is sign bit so nan's actually appear in 2 blocks
 	 // note isnan(0X7FF0000000000000) is false!
 	 // also note code at it stands (with ++i) would take 7.2 years to execute so its not even viable to check all possible NAN's 
 	 // try i+=0x10000000
 	 if(i==0x8000000000000000ULL) // end of 1st block of nan's
 	 	{i=0xFFF0000000000000ULL; // restart at 2nd block (negatives)
 	 	}
 	 if((i&(0xffffff * i_inc) )==0) printf(".");
 	 f_i.ui=i;
 	 if(isnan(f_i.uf))
 	 	{nos_nan++;
 	 	 if(first_nan==0) first_nan=i; // assume all nan's are in a single "segment" (this is not actually true due to the sign bit)
 	 	 last_nan=i;
 	 	 if(ya_is_qnan_double(f_i.uf)) 
		   {nos_qnan++;
		    if(first_qnan==0) first_qnan=i; // assume all nan's are in a single "segment"
 	 	 	last_qnan=i;
		   }
 	 	 if(ya_is_snan_double(f_i.uf)) 
		   {nos_snan++;
		    if(first_snan==0) first_snan=i; // assume all nan's are in a single "segment"
 	 	 	last_snan=i;
		   } 	 	 
 	 	 if(ya_is_indefinite_double(f_i.uf)) 
 	 		{nos_inan++;
		     if(first_inan==0) first_inan=i; // assume all nan's are in a single "segment"
 	 	 	 last_inan=i;
		    }
		 char buff[100];
		 char *bp=buff;
		 sprintf(bp,"%f",f_i.uf);// note %#.0f prints incorrectly (e.g. "n.an") [reported to Microsoft in 2023 see https://developercommunity.visualstudio.com/t/UCRTs-formatting-functions-may-incorrec/10519861 ]
		 if(*bp=='-') {bp++;nos_neg_nan++;}
		 if(strcmp(bp,"nan")==0 ) 
		   {nos_sqnan++;
		    if(first_sqnan==0) first_sqnan=i; // assume all nan's are in a single "segment"
 	 	 	last_sqnan=i;
 	 	 	if(!ya_is_qnan_double(f_i.uf)) ++errs;
		   }
		 if(strcmp(bp,"nan(snan)")==0 ) 
		   {nos_ssnan++;
		    if(first_ssnan==0) first_ssnan=i; // assume all nan's are in a single "segment"
 	 	 	last_ssnan=i;
 	 	 	if(!ya_is_snan_double(f_i.uf)) ++errs;
		   }
		 if(strcmp(bp,"nan(ind)")==0 )
		   {nos_sinan++;
		    if(first_sinan==0) first_sinan=i; // assume all nan's are in a single "segment"
 	 	 	last_sinan=i;
 	 	 	if(!ya_is_indefinite_double(f_i.uf)) ++errs;
		   }	
		 if(!(strcmp(bp,"nan")==0 || strcmp(bp,"nan(snan)")==0 || strcmp(bp,"nan(ind)")==0))
		 	{nos_unexpected++; 
			 printf("unexpected output from sprintf(0X%llX) =\"%s\"\n",i,buff);
			}	   		   		 
 	 	}
 	 else
 	 	{printf("\nisnan(0X%llX) is false!\n",i);// prints isnan(0X7FF0000000000000) is false! & isnan(0XFFF0000000000000) is false!
 	 	}
 	}
 printf("\n%llu bit images that give NAN found from 0X%llX to 0X%llX\n",nos_nan,first_nan,last_nan);// 536870910 bit images that give NAN found from 0X7FF0000001000000 to 0XFFFFFFFFFF000000
 printf("%llu bit images that give qNAN found from 0X%llX to 0X%llX\n",nos_qnan,first_qnan,last_qnan);// 268435455 bit images that give qNAN found from 0X7FF8000000000000 to 0XFFFFFFFFFF000000
 printf("%llu bit images that give sNAN found from 0X%llX to 0X%llX\n",nos_snan,first_snan,last_snan);// 268435454 bit images that give sNAN found from 0X7FF0000001000000 to 0XFFF7FFFFFF000000
 printf("%llu bit images that give iNAN found from 0X%llX to 0X%llX\n",nos_inan,first_inan,last_inan);// 1 bit images that give iNAN found from 0XFFF8000000000000 to 0XFFF8000000000000
 printf("From sprintf():\n");
 printf(" %llu bit images that give nan found from 0X%llX to 0X%llX\n",nos_sqnan,first_sqnan,last_sqnan);// 1 bit images that give iNAN found from 0XFFF8000000000000 to 0XFFF8000000000000
 printf(" %llu bit images that give nan(snan) found from 0X%llX to 0X%llX\n",nos_ssnan,first_ssnan,last_ssnan);// 1 bit images that give iNAN found from 0XFFF8000000000000 to 0XFFF8000000000000
 printf(" %llu bit images that give nan(ind) found from 0X%llX to 0X%llX\n",nos_sinan,first_sinan,last_sinan);// 1 bit images that give iNAN found from 0XFFF8000000000000 to 0XFFF8000000000000
 printf(" %llu bit images that give something else!\n",nos_unexpected); // 
 
 printf("\n%llu differences between double functions in nan_type.c and UCRT's sprintf\n",errs);// 0 differences between double functions in nan_type.c and UCRT's sprintf
 return 0;
} 
#else /* check floats - can check all floats in a reasonable time [takes ~ 15 secs]  */
/* results for nan_test-0v3:
With _NAN_FLOAT_MATCH_SPRINTF defined in nan_type:
	................
	Using float functions in nan_types:
	 16777214 bit images that give NAN found from 0X7F800001 to 0Xffffffff
	 16777213 bit images that give qNAN found from 0X7F800001 to 0Xffffffff
	 0 bit images that give sNAN found from 0X0 to 0X0
	 1 bit images that give iNAN found from 0XFFC00000 to 0Xffc00000
	From sprintf():
	 16777213 bit images that give nan found from 0X7F800001 to 0Xffffffff
	 0 bit images that give nan(snan) found from 0X0 to 0X0
	 1 bit images that give nan(ind) found from 0XFFC00000 to 0Xffc00000
	 0 bit images that give something else!
	
	0 differences between float functions in nan_type.c and UCRT's sprintf
	0 differences between double functions in nan_type.c and UCRT's sprintf
	
	--------------------------------
	Process exited after 5.278 seconds with return value 0

Without _NAN_FLOAT_MATCH_SPRINTF defined in nan_type:
	................
	Using float functions in nan_types:
	 16777214 bit images that give NAN found from 0X7F800001 to 0Xffffffff
	 8388607 bit images that give qNAN found from 0X7FC00000 to 0Xffffffff
	 8388606 bit images that give sNAN found from 0X7F800001 to 0Xffbfffff
	 1 bit images that give iNAN found from 0XFFC00000 to 0Xffc00000
	From sprintf():
	 16777213 bit images that give nan found from 0X7F800001 to 0Xffffffff
	 0 bit images that give nan(snan) found from 0X0 to 0X0
	 1 bit images that give nan(ind) found from 0XFFC00000 to 0Xffc00000
	 0 bit images that give something else!
	
	8388606 differences between float functions in nan_type.c and UCRT's sprintf
	0 differences between double functions in nan_type.c and UCRT's sprintf
	
	--------------------------------
	Process exited after 5.274 seconds with return value 0
*/
int main(int argc, char *argv[]) 
{bool first=true;
 uint32_t nos_nan=0,nos_qnan=0,nos_snan=0,nos_inan=0;
 uint32_t first_nan=0,first_qnan=0,first_snan=0,first_inan=0;
 uint32_t last_nan=0,last_qnan=0,last_snan=0,last_inan=0;
 uint32_t nos_neg_nan=0,nos_unexpected=0;
 uint32_t nos_sqnan=0,nos_ssnan=0,nos_sinan=0;
 uint32_t first_sqnan=0,first_ssnan=0,first_sinan=0;
 uint32_t last_sqnan=0,last_ssnan=0,last_sinan=0; 
 uint64_t ferrs=0,derrs=0; // differences between functions in nan_type.c and sprintf() [ check float and double seperately ]
 union _f_andi32
		{float uf;
		 uint32_t ui;
		} f_i;
 for(uint32_t i=0;first || i!=0;++i)
 	{// check all values!
 	 first=false;// want to stop 2nd time we see i=0
 	 if((i&0xfffffff)==0) printf(".");
 	 f_i.ui=i;
 	 if(isnan(f_i.uf))
 	 	{nos_nan++;
 	 	 if(first_nan==0) first_nan=i; // assume all nan's are in a single "segment" (this is not actually true due to the sign bit)
 	 	 last_nan=i;
 	 	 if(ya_is_qnan_float(f_i.uf)) 
		   {nos_qnan++;
		    if(first_qnan==0) first_qnan=i; // assume all nan's are in a single "segment"
 	 	 	last_qnan=i;
		   }
 	 	 if(ya_is_snan_float(f_i.uf)) 
		   {nos_snan++;
		    if(first_snan==0) first_snan=i; // assume all nan's are in a single "segment"
 	 	 	last_snan=i;
		   } 	 	 
 	 	 if(ya_is_indefinite_float(f_i.uf)) 
 	 		{nos_inan++;
		     if(first_inan==0) first_inan=i; // assume all nan's are in a single "segment"
 	 	 	 last_inan=i;
		    }
		 char buff[100];
		 char *bp=buff;
		 sprintf(bp,"%f",f_i.uf);
		 if(*bp=='-') {bp++;nos_neg_nan++;}
		 if(strcmp(bp,"nan")==0 ) 
		   {nos_sqnan++;
		    if(first_sqnan==0) first_sqnan=i; // assume all nan's are in a single "segment"
 	 	 	last_sqnan=i;
 	 	 	if(!ya_is_qnan_float(f_i.uf)) ++ferrs;
 	 	 	if(!ya_is_qnan_double(f_i.uf)) ++derrs;
		   }
		 if(strcmp(bp,"nan(snan)")==0 ) 
		   {nos_ssnan++;
		    if(first_ssnan==0) first_ssnan=i; // assume all nan's are in a single "segment"
 	 	 	last_ssnan=i;
 	 	 	if(!ya_is_snan_float(f_i.uf)) ++ferrs;
 	 	 	if(!ya_is_snan_double(f_i.uf)) ++derrs;
		   }
		 if(strcmp(bp,"nan(ind)")==0 )
		   {nos_sinan++;
		    if(first_sinan==0) first_sinan=i; // assume all nan's are in a single "segment"
 	 	 	last_sinan=i;
 	 	 	if(!ya_is_indefinite_float(f_i.uf)) ++ferrs;
 	 	 	if(!ya_is_indefinite_double(f_i.uf)) ++derrs;
		   }	
		 if(!(strcmp(bp,"nan")==0 || strcmp(bp,"nan(snan)")==0 || strcmp(bp,"nan(ind)")==0))
		 	{nos_unexpected++; 
			 printf("unexpected output from sprintf(0X%X) =\"%s\"\n",i,buff);
			}	   		   		 
 	 	}
 	}
 printf("\nUsing float functions in nan_types:\n");
 printf(" %u bit images that give NAN found from 0X%X to 0X%x\n",nos_nan,first_nan,last_nan);
 printf(" %u bit images that give qNAN found from 0X%X to 0X%x\n",nos_qnan,first_qnan,last_qnan);
 printf(" %u bit images that give sNAN found from 0X%X to 0X%x\n",nos_snan,first_snan,last_snan);
 printf(" %u bit images that give iNAN found from 0X%X to 0X%x\n",nos_inan,first_inan,last_inan);
 printf("From sprintf():\n");
 printf(" %u bit images that give nan found from 0X%X to 0X%x\n",nos_sqnan,first_sqnan,last_sqnan);
 printf(" %u bit images that give nan(snan) found from 0X%X to 0X%x\n",nos_ssnan,first_ssnan,last_ssnan);
 printf(" %u bit images that give nan(ind) found from 0X%X to 0X%x\n",nos_sinan,first_sinan,last_sinan);
 printf(" %u bit images that give something else!\n",nos_unexpected);
 
 /* we expect differences between float functions in nan_types.c and sprintf() as variables are automatically promoted to double for sprintf but left as floats for nan_types 
    (this can be "fixed" by defining _NAN_FLOAT_MATCH_SPRINTF in nan_type.c) 
    Using double functions in nan_types means the values are promoted to doubles in both cases which should therefore give identical results
 */
 printf("\n%llu differences between float functions in nan_type.c and UCRT's sprintf\n",ferrs);
 printf("%llu differences between double functions in nan_type.c and UCRT's sprintf\n",derrs);
 return 0;
}
#endif

/* now restore gcc options to those set by the user */
#if GCC_OPTIMIZE_AWARE
#pragma GCC pop_options
#endif