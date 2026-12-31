#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mimir {

struct MimirStats {
  char date[16] = {0};              // "YYYY-MM-DD"
  uint32_t libraryMinutesToday = 0;
  uint32_t libraryMinutesTotal = 0;
  bool wellPromptDoneToday = false;
  uint32_t wellPromptsTotal = 0;
  uint32_t tasksDoneToday = 0;
  uint32_t tasksCompletedTotal = 0;
  uint32_t tokensEarned = 0;
  uint32_t tokensSpent = 0;

  uint32_t availableTokens() const {
    return (tokensEarned > tokensSpent) ? (tokensEarned - tokensSpent) : 0;
  }
};

struct MimirTargets {
  uint32_t minutesPerToken = 15;          // +1 token per 15 min in Library
  uint32_t wellPromptWeightMinutes = 15;  // 1 completed prompt ~= 15 min toward tree
  uint32_t yearlyTargetPoints = 5475;     // ~15 pts/day * 365 days = 100%
};

class MimirStatsStore {
 public:
  static constexpr size_t MAX_STATS_BYTES = 2 * 1024;

  static bool load(MimirStats& out, const char* path = "/mimir/stats.json");
  static bool save(const MimirStats& stats, const char* path = "/mimir/stats.json");

  static uint8_t completionPercent(const MimirStats& stats,
                                   const MimirTargets& targets = MimirTargets{});
};

}  // namespace mimir
