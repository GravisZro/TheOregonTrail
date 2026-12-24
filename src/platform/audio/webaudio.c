/* webaudio backend for miniaudio.

   This unit compiles the miniaudio implementation with only the webaudio
   backend enabled.  CMake selects exactly one of the audio/*.c files. */

#define MA_ENABLE_ONLY_SPECIFIC_BACKENDS
#define MA_ENABLE_WEBAUDIO
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
