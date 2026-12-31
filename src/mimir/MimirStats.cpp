#include "MimirStats.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <PersistableStore.h>

#include <cstdio>
#include <cstring>

namespace mimir {

namespace {
constexpr const char* TAG = "MIMIR_STATS";
}  // namespace

bool MimirStatsStore::load(MimirStats& out, const char* path) {
  out = MimirStats{};
  if (!path) return false;

  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(path, doc)) {
    return false;
  }

  strlcpy(out.date, doc["date"] | "2027-01-01", sizeof(out.date));
  out.libraryMinutesToday = doc["library_minutes_today"] | 0U;
  out.libraryMinutesTotal = doc["library_minutes_total"] | 0U;
  out.wellPromptDoneToday = doc["well_prompt_done_today"] | false;
  out.wellPromptsTotal = doc["well_prompts_total"] | 0U;
  out.tasksDoneToday = doc["tasks_done_today"] | 0U;
  out.tasksCompletedTotal = doc["tasks_completed_total"] | 0U;
  out.tokensEarned = doc["tokens_earned"] | 0U;
  out.tokensSpent = doc["tokens_spent"] | 0U;
  return true;
}

bool MimirStatsStore::save(const MimirStats& stats, const char* path) {
  if (!path) return false;

  char buf[512];
  const int len = snprintf(
      buf, sizeof(buf),
      "{\n"
      "  \"date\": \"%s\",\n"
      "  \"library_minutes_today\": %u,\n"
      "  \"library_minutes_total\": %u,\n"
      "  \"well_prompt_done_today\": %s,\n"
      "  \"well_prompts_total\": %u,\n"
      "  \"tasks_done_today\": %u,\n"
      "  \"tasks_completed_total\": %u,\n"
      "  \"tokens_earned\": %u,\n"
      "  \"tokens_spent\": %u\n"
      "}\n",
      stats.date,
      static_cast<unsigned>(stats.libraryMinutesToday),
      static_cast<unsigned>(stats.libraryMinutesTotal),
      stats.wellPromptDoneToday ? "true" : "false",
      static_cast<unsigned>(stats.wellPromptsTotal),
      static_cast<unsigned>(stats.tasksDoneToday),
      static_cast<unsigned>(stats.tasksCompletedTotal),
      static_cast<unsigned>(stats.tokensEarned),
      static_cast<unsigned>(stats.tokensSpent));

  if (len <= 0 || static_cast<size_t>(len) >= sizeof(buf) ||
      static_cast<size_t>(len) > MAX_STATS_BYTES) {
    LOG_ERR(TAG, "stats json size invalid");
    return false;
  }

  Storage.mkdir("/mimir");
  HalFile file = Storage.open(path, O_WRONLY | O_CREAT | O_TRUNC);
  if (!file || !file.isOpen()) {
    LOG_ERR(TAG, "stats open failed: %s", path);
    return false;
  }

  const size_t written = file.write(reinterpret_cast<const uint8_t*>(buf), static_cast<size_t>(len));
  file.flush();
  file.close();
  return written == static_cast<size_t>(len);
}

uint8_t MimirStatsStore::completionPercent(const MimirStats& stats,
                                           const MimirTargets& targets) {
  const uint64_t points = static_cast<uint64_t>(stats.libraryMinutesTotal) +
                          static_cast<uint64_t>(stats.wellPromptsTotal) *
                              static_cast<uint64_t>(targets.wellPromptWeightMinutes);
  if (points == 0) return 0;
  if (targets.yearlyTargetPoints == 0) return 100;

  uint64_t pct = (points * 100ULL) / targets.yearlyTargetPoints;
  if (pct < 1ULL) return 1;
  if (pct > 100ULL) return 100;
  return static_cast<uint8_t>(pct);
}

}  // namespace mimir
