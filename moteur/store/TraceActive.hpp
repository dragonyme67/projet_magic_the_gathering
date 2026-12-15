#pragma once

#include <chrpp.hh>

inline bool traceActive = false;

// TRACE de CHR++ fabrique son texte même sans drapeau actif : essayer deux fois plus lent sans ce test
#undef TRACE
#define TRACE(INSTRUCTION) if (traceActive) { INSTRUCTION }
