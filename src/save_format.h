#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "game.h"

namespace savefmt {

constexpr int kGameSlots = 40;
constexpr int kGameRecordSize = 143;
constexpr int kHighScoreRecordSize = 18;
constexpr int kHighScoreCount = 10;
constexpr int kTombstoneRecordSize = 55;
constexpr int kTombstoneCount = 2;

using GameRecord = std::array<uint8_t, kGameRecordSize>;
using TombstoneRecord = std::array<uint8_t, kTombstoneRecordSize>;

// Read/write GAMES.REC (40 records of 143 bytes). Missing/short files are
// returned as zero-filled slot arrays, matching an empty original file.
std::vector<GameRecord> readGameRecords(const std::string& path = "GAMES.REC");
bool writeGameRecords(const std::vector<GameRecord>& recs,
                      const std::string& path = "GAMES.REC");
inline bool gameRecordEmpty(const GameRecord& r) { return r[0] == 0; }

// HISCORES.REC: 10 * 18-byte records (length-prefixed name max 15 + uint16 score).
std::vector<HighScore> readHighScores(const std::vector<HighScore>& defaults,
                                      const std::string& path = "HISCORES.REC");
bool writeHighScores(const std::vector<HighScore>& scores,
                     const std::string& path = "HISCORES.REC");
void zeroHighScores(const std::string& path = "HISCORES.REC");

// TOMB.REC: 2 * 55-byte records:
//   +0 currentLandmark, +1 nextLandmark, +2 distanceRemaining,
//   +3 Pascal name (max 10), +14 Pascal epitaph (max 40).
std::array<TombstoneRecord, 2> readTombstoneRecords(const std::string& path = "TOMB.REC");
bool writeTombstoneRecords(const std::array<TombstoneRecord, 2>& recs,
                           const std::string& path = "TOMB.REC");
TombstoneRecord makeTombstoneRecord(const Game& g, const std::string& name,
                                    const std::string& epitaph);
void decodeTombstoneRecord(const TombstoneRecord& r, Tombstone& out);
void zeroTombstoneRecords(const std::string& path = "TOMB.REC");

// JOYCAL.REC: 9 calibration bytes (two 4-byte axis ranges + 1-byte flag).
std::array<uint8_t, 9> readJoycal(const std::string& path = "JOYCAL.REC");
bool writeJoycal(const std::array<uint8_t, 9>& data,
                 const std::string& path = "JOYCAL.REC");

} // namespace savefmt
