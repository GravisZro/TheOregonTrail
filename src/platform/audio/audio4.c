/* audio4 backend for miniaudio.

   This unit compiles the miniaudio implementation with only the audio4
   backend enabled.  CMake selects exactly one of the audio/*.c files. */

#define MA_ENABLE_ONLY_SPECIFIC_BACKENDS
#define MA_ENABLE_AUDIO4
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
