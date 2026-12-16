#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Runs the reconstruction headlessly with a scripted SDL-keycode sequence and
// captures the framebuffer at every keyboard wait.  Used by the Unicorn
// playthrough parity harness.
std::vector<std::vector<uint8_t>> runReconstructionReplay(
    const std::vector<int>& keys, uint32_t seed, const std::string& workDir);
