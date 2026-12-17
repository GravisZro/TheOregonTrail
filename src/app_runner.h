#pragma once
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

// Runs the reconstruction headlessly with a scripted SDL-keycode sequence and
// captures the framebuffer at every keyboard wait.  Used by the Unicorn
// playthrough parity harness.
// Optional deterministic input/capture script for the Columbia River raft
// mini-game.  Keys are keyed by the original raft frame counter (f4) at the
// start of a frame, with raw x86 key codes (0xcb left, 0xcd right, etc.).
// Captures lists frame counters whose pre-frame framebuffer is captured.
struct ReplayRaftScript
{
  std::map<int, int> keys;
  std::set<int> captures;
  bool stopAtRaftEnd = false;
};

struct ReplayExtras
{
  // Trail pacing delays requested by the reconstruction (ms).
  std::vector<int> delays;
  // Presentation-scaled 960x600 CGA map frames, aligned with captured
  // frames (empty vector for non-CGA frames).
  std::vector<std::vector<uint8_t>> presentedCga;
  // Intermediate river-crossing animation frames captured at each delay.
  std::vector<std::vector<uint8_t>> animationFrames;
  // Framebuffers captured immediately before each recorded trail delay.
  std::vector<std::vector<uint8_t>> delayFrames;
  // Draw-order snapshots for each progressive transition (when captured).
  std::vector<std::vector<std::vector<uint8_t>>> transitions;
};

std::vector<std::vector<uint8_t>> runReconstructionReplay(const std::vector<int>& keys, uint32_t seed,
                                                          const std::string& workDir,
                                                          const ReplayRaftScript* raftScript = nullptr,
                                                          ReplayExtras* extrasOut = nullptr);
