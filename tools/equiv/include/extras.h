// Sonic Rush Adventure equivalence check: stands in for Metrowerks' MSL_Extras <extras.h>, which only
// lib/include/dwc/gs/nonport.h asks for. GCC's C library has the same functions below other headers.
//
// Version 0.1, 30-12-2026. Author: Sebastian Toyos.
#ifndef EQUIV_EXTRAS_H
#define EQUIV_EXTRAS_H

#include <strings.h>
#define stricmp  strcasecmp
#define strnicmp strncasecmp

#endif // EQUIV_EXTRAS_H
