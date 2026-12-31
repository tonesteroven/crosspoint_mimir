#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mimir {

struct TaskItem {
  char id[32] = {0};
  char title[64] = {0};
  char window[24] = {0};
  char notes[128] = {0};
  bool completed = false;
  uint8_t snoozeCount = 0;
};

struct WellPromptItem {
  uint16_t day = 1;
  char date[16] = {0};
  char theme[40] = {0};
  char prompt[240] = {0};
};

class TaskManagerApp {
 public:
  static constexpr size_t MAX_TASKS = 24;
  static constexpr size_t MAX_OUTBOX_BYTES = 8 * 1024;

  bool loadFromSd(const char* path = "/mimir/tasks.json");
  bool loadWellPrompt(uint16_t dayOfYear, WellPromptItem& out,
                      const char* path = "/mimir/prompts_year.json");

  size_t count() const { return count_; }
  const TaskItem& at(size_t index) const { return tasks_[index]; }

  bool completeTask(size_t index, const char* outboxPath = "/mimir/outbox.ndjson");
  bool snoozeTask(size_t index, uint8_t hours, const char* outboxPath = "/mimir/outbox.ndjson");

  bool recordTaskCompletionStats(size_t index,
                                 const char* statsPath = "/mimir/stats.json");
  bool completeWellPrompt(const char* dateYmd,
                          const char* statsPath = "/mimir/stats.json");

 private:
  TaskItem tasks_[MAX_TASKS]{};
  size_t count_ = 0;

  bool appendOutbox(const char* outboxPath, const char* action, const TaskItem& item, uint8_t hours = 0);
};

}  // namespace mimir
