/* created 10/10/20205,  by Peter Miller.
 Note that there is no formal definition of an indefinite NAN - values embedded here are "typical", selected to match UCRT/MSVCRT under W32/64
 For float & double 3 options are mutually exclusive.
 
 

    For single precision (32-bit):
        Sign bit: either 0 or 1 (usually 0)
        Exponent: all 1s (8 bits) = 11111111
        Fraction (significand) / payload: any nonzero pattern. A conventional canonical “indefinite” used by some implementations is the quiet NaN with top fraction bit set and remaining zero:
            Fraction: 10000000000000000000000 (23 bits)
        Full 32-bit pattern (binary): 0 11111111 10000000000000000000000
        Hex (common canonical qNaN): 0x7FC00000

    For double precision (64-bit):
        Sign bit: either 0 or 1 (usually 0)
        Exponent: all 1s (11 bits) = 11111111111
        Fraction (52 bits): set the most significant fraction bit (the quiet bit) and zeros for the rest for a canonical qNaN:
            Fraction: 1000000000000000000000000000000000000000000000000000
        Full 64-bit pattern (binary): 0 11111111111 1000000000000000000000000000000000000000000000000000
        Hex (common canonical qNaN): 0x7FF8000000000000

 
    x86 80-bit extended precision (Intel/most x86 long double on Linux/gcc)

    Total bits: 80 (stored in 96 or 128 bytes with padding)
    Layout (explicit): 1 sign bit, 15-bit exponent (biased by 16383), 1 integer bit (explicit integer/implicit?), 63-bit fraction (fraction/significand excluding integer bit)
    NaN pattern: exponent all 1s (15 ones) and fraction (including integer bit + fraction) nonzero.
    Common canonical quiet-NaN (hex, 10 bytes little-endian representation as stored on x86):
        Sign = 0, Exponent = 0x7FFF, Integer bit = 1 (quiet), Fraction high/low = 0
        80-bit hex (big-endian logical fields): 0x7FFF C000 0000 0000 0000
        Stored little-endian in memory (10 bytes): C0 FF 7F 00 00 00 00 00 00 00
        As 16‑byte padded representation (e.g., memory with 6 bytes padding): C0 FF 7F 00 00 00 00 00 00 00 00 00 00 00 00 00

    128-bit IEEE 754 quadruple precision (binary128) (used on some platforms / with _Float128)

    Total bits: 128 (1 sign, 15-bit exponent, 112-bit fraction)
    NaN: exponent all 1s (15 ones) and fraction nonzero.
    Canonical quiet-NaN (most-significant fraction bit = 1):
        Binary fields: sign=0, exp=0x7FFF, fraction MSB=1, rest zero.
        Hex (big-endian field): 0x7FFF 8000 0000 0000 0000 0000 0000 0000
        Common little-endian 16-byte sequence: 00 00 00 00 00 00 00 00 00 00 00 00 00 80 FF 7F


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
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <float.h>
#include <math.h>
#include "nan_type.h"
#include <stdio.h> /* debugging only */

// #define NO_IND /* disable nan(ind) functions (they always return false) - may be needed as this is not well defined */
#define _NAN_FLOAT_MATCH_SPRINTF /* if defined float versions of these functions match printing via sprintf [ which implicitly includes a float->double type conversion] */
/* code below cannot be compiled with -Ofast as this makes the compiler break some C rules that we need, so make sure of this here */
/* we also need -msse2 and -mfpmath=sse to actually use the sse instructions for float and double maths */
/* there seems to be no way to duplicate "-fexcess-precision=standard" using a pragma - so that must be present on the command line [see comments at head of this file that suggest "-fexcess-precision=standard" is not required any more ] */
#if (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 7)) || defined(__clang__)
 #pragma GCC push_options
 #pragma GCC optimize ("-O3") /* cannot use Ofast, normally -O3 is OK. Note macro expansion does not work here ! */
 // based on  https://jdebp.uk/FGA/predefined-macros-processor.html "__i386__" is set by GCC,Clang,Intel which is good enough as the outer #if limits us to gcc and clang
 #ifdef __i386__
   #pragma GCC target("sse2,fpmath=sse") /* -msse2 and -mfpmath=sse */
 #endif 
#endif

/* Helpers for single/double */
#if 0
static bool bits_is_nan_u32(uint32_t u) {
    uint32_t exp = (u >> 23) & 0xFF;
    uint32_t frac = u & 0x7FFFFF;
    return (exp == 0xFF && frac != 0);
}
#endif

#ifdef _UCRT
static bool bits_is_qnan_u32(uint32_t u) {
    uint32_t exp = (u >> 23) & 0xFF;
    uint32_t frac = u & 0x7FFFFF;
#ifdef _NAN_FLOAT_MATCH_SPRINTF
	return (exp == 0xFF && frac != 0);
#else    
    return (exp == 0xFF && frac != 0 && (frac & (1u << 22)) != 0);
#endif
}
static bool bits_is_snan_u32(uint32_t u) {
#ifdef _NAN_FLOAT_MATCH_SPRINTF
	return false; /* none! */
#else   
    uint32_t exp = (u >> 23) & 0xFF;
    uint32_t frac = u & 0x7FFFFF;
    return (exp == 0xFF && frac != 0 && (frac & (1u << 22)) == 0);
#endif    
}
#endif

/* Double */
#if 0
static bool bits_is_nan_u64(uint64_t u) {
    uint64_t exp = (u >> 52) & 0x7FF;
    uint64_t frac = u & 0xFFFFFFFFFFFFFULL;
    return (exp == 0x7FF && frac != 0);
}
#endif

#ifdef _UCRT /* under UCRT 3 possible types of NAN are supported and print differently for floats & doubles */
static bool bits_is_qnan_u64(uint64_t u) {
    uint64_t exp = (u >> 52) & 0x7FF;
    uint64_t frac = u & 0xFFFFFFFFFFFFFULL;
    return (exp == 0x7FF && frac != 0 && (frac & (1ull << 51)) != 0);
}
static bool bits_is_snan_u64(uint64_t u) {
    uint64_t exp = (u >> 52) & 0x7FF;
    uint64_t frac = u & 0xFFFFFFFFFFFFFULL;
    return (exp == 0x7FF && frac != 0 && (frac & (1ull << 51)) == 0);
}

/* Public float/double checks */

bool ya_is_qnan_float(float f) {
    uint32_t u;
	union _d_andi32
		{float uf;
		 uint32_t ui;
		} d_i;
	d_i.uf=f;
	u=d_i.ui;
    return bits_is_qnan_u32(u) && !ya_is_indefinite_float(f); // && bit means only 1 of these 3 functions is ever true
}
bool ya_is_snan_float(float f) {
    uint32_t u;
	union _d_andi32
		{float uf;
		 uint32_t ui;
		} d_i;
	d_i.uf=f;
	u=d_i.ui;
    return bits_is_snan_u32(u) && !ya_is_indefinite_float(f);
}
bool ya_is_indefinite_float(float f) {
    uint32_t u;
	union _d_andi32
		{float uf;
		 uint32_t ui;
		} d_i;
	d_i.uf=f;
	u=d_i.ui;
#ifdef NO_IND
	return false;
#else   
    return u == 0xFFC00000u; /* MSVC common canonical quiet NaN (indefinite) - note its negative in the UCRT so FFC not 7FC */
#endif
}

bool ya_is_qnan_double(double d) {
    uint64_t u;
	union _d_andi64
		{double uf;
		 uint64_t ui;
		} d_i;
	d_i.uf=d;
	u=d_i.ui;    
    return bits_is_qnan_u64(u) && !ya_is_indefinite_double(d); // && bit means only 1 of these 3 functions is ever true
}
bool ya_is_snan_double(double d) {
    uint64_t u;
	union _d_andi64
		{double uf;
		 uint64_t ui;
		} d_i;
	d_i.uf=d;
	u=d_i.ui;
    return bits_is_snan_u64(u) && !ya_is_indefinite_double(d);
}
bool ya_is_indefinite_double(double d) {
    uint64_t u;
	union _d_andi64
		{double uf;
		 uint64_t ui;
		} d_i;
	d_i.uf=d;
	u=d_i.ui; 
#ifdef NO_IND
	return false;
#else     
    return u == 0xFFF8000000000000ULL; /* MSVC common canonical quiet NaN (indefinite) - note its negative in the UCRT so FFF8 not 7FF8  */
#endif    
}

#else /* if not using the UCRT then we just have a single NAN type (qnan) */
bool ya_is_qnan_float(float f) {return isnan(f);};
bool ya_is_snan_float(float f) {return false;}
bool ya_is_indefinite_float(float f) {return false;}
bool ya_is_qnan_double(double d) {return isnan(d);}
bool ya_is_snan_double(double d) {return false;}
bool ya_is_indefinite_double(double d) {return false;}

#endif

/* long double handling:
   - If sizeof(long double) == sizeof(double): treat same as double.
   - If 80-bit x87 (sizeof 16 with 80-bit payload): layout is 1-bit sign, 15-bit exp, 1 explicit integer bit, 63-bit fraction in 128-bit storage; canonical quiet bit is usually bit 63 of fraction. We'll read as 128-bit container and examine fields for common x86 long double layout.
   - If 16-byte IEEE quad (binary128), the quiet bit is bit 111 (fraction MSB). This implementation handles common cases conservatively.
*/
#if LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384
/* 80-bit x87 long double packed in 16 bytes with explicit integer bit.
   We'll inspect as 128-bit container but interpret fields manually. */
#include <inttypes.h>


static void extract_x87_parts(long double ld, int *exp_out, uint64_t *frac, bool *intbit, bool *sign) {
       /* see https://en.wikipedia.org/wiki/Extended_precision for correct layout */
       /* 1st bit is sign, then 15 bit exponent then 64 bit mantissa . 1st bit of mantissa is "real" (not hidden as in double/float) and so is 1 in a normalised number */
 // win32: 12 byte long double, win64 [ and others?] long double is 16 bytes
	union _d_andi64
		{long double uf;
		 uint64_t ui[2];
		} d_i;
	d_i.ui[0]=0;
	d_i.ui[1]=1;
	d_i.uf=ld;
    uint64_t low = d_i.ui[0];
    uint64_t high = d_i.ui[1];  
    int exp = high  & 0x7FFF;
    bool _intbit=(low & ((uint64_t)(1)<<63))!=0; // gives 0 if bit 63 is 0, 1 if its 1
    bool _sign=(high & 0x8000)!=0;
    *exp_out=exp&0x7fff;
    *frac=low & ~((uint64_t)(1)<<63);// remove intbit
    *intbit=_intbit;
    *sign=_sign;
    // printf("extract_x87_parts  hi=0X%llX lo=0X%llX exp=0X%X mantissa=0X%llX intbit=%d sign=%d\n",high,low,*exp_out,*frac,(int)_intbit,(int)_sign);  	        
}
#ifdef _WIN32 /* true for win 32 & win64 */
	/* in win64 long doubles are 64 bits (8 bytes) for UCRT so we have to use another prinf() which will then only understand "nan" */
	/* in win32 native long doubles are 10 bytes */
bool ya_is_qnan_longdouble(long double ld) { // is effectively "isnanl()"
    int exp;
    uint64_t frac;
    bool intbit;
    bool sign;
	extract_x87_parts(ld, &exp, &frac,&intbit,&sign);
	return (exp == 0x7FFF && frac !=0 && ( ((frac & 0x4000000000000000ULL)!=0 && intbit ) || ( (frac & 0x4000000000000000ULL)==0 && !intbit ) ) );
}

bool ya_is_snan_longdouble(long double ld) { return false;}
bool ya_is_indefinite_longdouble(long double ld) {return false;}	
#else
bool ya_is_qnan_longdouble(long double ld) {
    int exp;
    uint64_t frac;
    bool intbit;
    bool sign;
#if 0
	// some test cases - use the printf in extract_x87_parts() above to see the results
	printf("0:");
	extract_x87_parts(0, &exp, &frac,&intbit,&sign);
	printf("-0:");
	extract_x87_parts(-0.0, &exp, &frac,&intbit,&sign);	
	printf("1:");
	extract_x87_parts(1, &exp, &frac,&intbit,&sign); 
	printf("expect for 1: 3fff 8000 0000 0000 0000\n"); // https://en.wikipedia.org/wiki/Extended_precision
	printf("-1:");
	extract_x87_parts(-1, &exp, &frac,&intbit,&sign);		
#endif	
    if(ya_is_indefinite_longdouble(ld)) return false; // make sure only 1 case is true
    extract_x87_parts(ld, &exp, &frac,&intbit,&sign);
    /* x87: exponent all ones = 0x7FFF, NaN if fraction != 0. Quiet bit typically is the integer bit (explicit integer bit = 0 for sNaN, 1 for qNaN). integer bit present in frac_hi top bit of those 48 bits: bit 47 of the 48. */
    return (exp == 0x7FFF && frac !=0 && (frac & 0x4000000000000000ULL)!=0 && intbit );
}
bool ya_is_snan_longdouble(long double ld) {
    int exp;
    uint64_t frac;
    bool intbit;
    bool sign;
    if(ya_is_indefinite_longdouble(ld)) return false; // make sure only 1 case is true
    extract_x87_parts(ld, &exp, &frac,&intbit,&sign);
    return (exp == 0x7FFF && frac !=0 && (frac & 0x4000000000000000ULL)==0 && !intbit );
}
bool ya_is_indefinite_longdouble(long double ld) {
    int exp;
    uint64_t frac;
    bool intbit;
    bool sign;
    extract_x87_parts(ld, &exp, &frac,&intbit,&sign);
#ifdef NO_IND
	return false;
#else     
    return (exp == 0x7FFF && frac ==0x4000000000000000ULL && intbit && sign); // to match float & double also requires negative sign
    // return false; // no indefinate long doubles !
#endif    
}
#endif
#elif defined(__SIZEOF_LONG_DOUBLE__) && __SIZEOF_LONG_DOUBLE__ == 16
/* Treat as 128-bit IEEE quad as we have eliminated 80 bit variant above */
#include <inttypes.h>
static bool bits_is_qnan_u128(const unsigned __int128 u) {
    /* layout: sign(1) | exp(15?) for quad128 exp width is 15? Actually binary128 exp is 15 bits.
       For simplicity: exponent all ones => compare mask. */
    const unsigned __int128 exp_mask = (( ( (unsigned __int128)1 << 15) - 1) << 112);
    const unsigned __int128 frac_mask = (((unsigned __int128)1 << 112) - 1);
    unsigned __int128 exp = (u & exp_mask) >> 112;
    unsigned __int128 frac = u & frac_mask;
    unsigned __int128 quiet_bit = (unsigned __int128)1 << 111; /* MSB of fraction */
    return (exp == ((1u << 15) - 1) && frac != 0 && (frac & quiet_bit) != 0);
}
static bool bits_is_snan_u128(const unsigned __int128 u) {
    const unsigned __int128 exp_mask = (( ( (unsigned __int128)1 << 15) - 1) << 112);
    const unsigned __int128 frac_mask = (((unsigned __int128)1 << 112) - 1);
    unsigned __int128 exp = (u & exp_mask) >> 112;
    unsigned __int128 frac = u & frac_mask;
    unsigned __int128 quiet_bit = (unsigned __int128)1 << 111;
    return (exp == ((1u << 15) - 1) && frac != 0 && (frac & quiet_bit) == 0);
}

static bool bits_is_inan_u128(const unsigned __int128 u) {
    const unsigned __int128 exp_mask = (( ( (unsigned __int128)1 << 15) - 1) << 112);
    const unsigned __int128 frac_mask = (((unsigned __int128)1 << 112) - 1);
	const unsigned __int128 frac1_mask = (((unsigned __int128)1 << 111) - 1); // missing msb of fraction
    unsigned __int128 exp = (u & exp_mask) >> 112;
    unsigned __int128 frac = u & frac_mask;
	unsigned __int128 frac1 = u & frac1_mask;
    unsigned __int128 quiet_bit = (unsigned __int128)1 << 111;
    return (exp == ((1u << 15) - 1) && frac != 0 && frac1==0 && (frac & quiet_bit) == 0);// msb of fracion is set rest of fraction is zero
}

bool ya_is_qnan_longdouble(long double ld) {
    unsigned __int128 u = 0;
	union _d_andi128
		{long double uf;
		 unsigned __int128 ui;
		} d_i;
	d_i.uf=ld;
	u=d_i.ui;         
    return bits_is_qnan_u128(u);
}
bool ya_is_snan_longdouble(long double ld) {
    unsigned __int128 u = 0;
	union _d_andi128
		{long double uf;
		 unsigned __int128 ui;
		} d_i;
	d_i.uf=ld;
	u=d_i.ui;
    return bits_is_snan_u128(u);
}
bool ya_is_indefinite_longdouble(long double ld) {
    unsigned __int128 u = 0;
	union _d_andi128
		{long double uf;
		 unsigned __int128 ui;
		} d_i;
	d_i.uf=ld;
	u=d_i.ui;
#ifdef NO_IND
	return false;
#else     
    return bits_is_inan_u128(u);
#endif    
}

#else
/* Fallback: if long double same size as double */
bool ya_is_qnan_longdouble(long double ld) {
    if (sizeof(long double) == sizeof(double)) return ya_is_qnan_double((double)ld);
    /* Unknown layout: conservatively return false */
    return false;
}
bool ya_is_snan_longdouble(long double ld) {
    if (sizeof(long double) == sizeof(double)) return ya_is_snan_double((double)ld);
    return false;
}
bool ya_is_indefinite_longdouble(long double ld) {
    if (sizeof(long double) == sizeof(double)) return ya_is_indefinite_double((double)ld);
    return false;
}
#endif



