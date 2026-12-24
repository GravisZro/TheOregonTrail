/* winmm backend for miniaudio.

   This unit compiles the miniaudio implementation with only the winmm
   backend enabled.  CMake selects exactly one of the audio/*.c files. */

#define MA_ENABLE_ONLY_SPECIFIC_BACKENDS
#define MA_ENABLE_WINMM
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
