#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mimir {

// One task loaded from /mimir/tasks.json (written by
// mimir-well/build_snapshot.py). Field lengths match that script's
// truncation: id[:30], title[:62], notes[:126], window either "HH:MM" or
// "All-day".
struct TaskItem {
  char id[32] = {0};
  char title[64] = {0};
  char window[24] = {0};
  char notes[128] = {0};
  bool completed = false;
  uint8_t snoozeCount = 0;
};

// Loads /mimir/tasks.json into a fixed-size, heap-free array and appends
// offline mutations (complete/snooze) to /mimir/outbox.ndjson for
// mimir-well to replay next sync. All SD access goes through
// PersistableStoreBase/HalStorage (see TaskManagerApp.cpp); this header
// stays free of SDK/HAL types so including it elsewhere stays cheap.
//
// Selection/list-vs-detail UI state belongs to TaskManagerActivity
// (ActivityManager owns one of those per screen); this class only owns the
// loaded tasks and the outbox append, like BookmarkFile owns a book's
// bookmarks without any UI/navigation state of its own.
class TaskManagerApp {
 public:
  static constexpr size_t MAX_TASKS = 24;
  // Hard cap on the outbox file. Unlike PluginEvents' events.jsonl (which
  // drops the oldest lines wholesale once over cap, because a stale event
  // is worthless anyway), a dropped line here is a lost "complete" or
  // "snooze" the person actually tapped. appendOutbox() refuses new writes
  // past the cap and logs instead of truncating; see TaskManagerApp.cpp.
  static constexpr size_t MAX_OUTBOX_BYTES = 8 * 1024;

  // Loads tasks from `path`, replacing any previously loaded list. Returns
  // false (leaving the list empty) when the file is missing or malformed.
  bool loadFromSd(const char* path = "/mimir/tasks.json");

  size_t count() const { return count_; }
  const TaskItem& at(size_t index) const { return tasks_[index]; }

  // Marks task `index` completed in memory and appends a "complete" line to
  // the outbox. The in-memory flag is set regardless of the append result
  // (the person's tap still reflects on-screen); the return value tells the
  // caller whether the mutation actually reached the outbox.
  bool completeTask(size_t index, const char* outboxPath = "/mimir/outbox.ndjson");
  // Bumps the snooze counter and appends a "snooze" line carrying `hours`.
  bool snoozeTask(size_t index, uint8_t hours, const char* outboxPath = "/mimir/outbox.ndjson");

 private:
  TaskItem tasks_[MAX_TASKS]{};
  size_t count_ = 0;

  bool appendOutbox(const char* outboxPath, const char* action, const TaskItem& item, uint8_t hours = 0);
};

}  // namespace mimir
