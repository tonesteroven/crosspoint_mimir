#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mimir {

struct TaskItem {
  char id[32];
  char title[64];
  char window[24];     // e.g. "14:30" or "All-day"
  char notes[128];
  bool completed = false;
  uint8_t snooze_count = 0;
};

enum class TaskViewMode : uint8_t {
  List,
  Detail
};

class TaskManagerApp {
public:
  static constexpr size_t MAX_TASKS = 24;

  bool loadFromSd(const char* path = "/mimir/tasks.json");
  void moveCursor(int delta);
  void toggleDetail();
  bool completeSelected(const char* outbox_path = "/mimir/outbox.ndjson");
  bool snoozeSelectedHours(uint8_t hours, const char* outbox_path = "/mimir/outbox.ndjson");

  size_t count() const { return count_; }
  int cursor() const { return cursor_; }
  TaskViewMode mode() const { return mode_; }
  const TaskItem* selected() const;
  const TaskItem& at(size_t i) const { return tasks_[i]; }

private:
  TaskItem tasks_[MAX_TASKS]{};
  size_t count_ = 0;
  int cursor_ = 0;
  TaskViewMode mode_ = TaskViewMode::List;

  bool appendOutbox(const char* outbox_path, const char* action, const TaskItem& item);
};

}  // namespace mimir
