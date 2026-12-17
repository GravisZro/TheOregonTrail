#include "app_runner.h"
#include "oregon.h"

#include <unistd.h>

std::vector<std::vector<uint8_t>> runReconstructionReplay(const std::vector<int>& keys, uint32_t seed,
                                                          const std::string& workDir,
                                                          const ReplayRaftScript* raftScript, ReplayExtras* extrasOut)
{
  std::string oldDir;
  if (!workDir.empty())
  {
    char buf[4096];
    if (getcwd(buf, sizeof(buf)))
      oldDir = buf;
    if (chdir(workDir.c_str()) != 0)
      return {};
  }
  std::vector<std::vector<uint8_t>> frames;
  runReplay(keys, seed, &frames, raftScript, extrasOut);
  if (!workDir.empty() && !oldDir.empty())
  {
    if (chdir(oldDir.c_str()) != 0)
    {
    }
  }
  return frames;
}
