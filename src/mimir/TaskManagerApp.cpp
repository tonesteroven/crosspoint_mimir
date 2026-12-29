#include "TaskManagerApp.h"
#include <ArduinoJson.h>
#include <FS.h>
#include <SD.h>
#include <stdio.h>
#include <string.h>

namespace mimir {

bool TaskManagerApp::loadFromSd(const char* path) {
  count_ = 0;
  cursor_ = 0;
  mode_ = TaskViewMode::List;

  File f = SD.open(path, FILE_READ);
  if (!f) return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  JsonArray arr = doc["tasks"].as<JsonArray>();
  if (arr.isNull()) return false;

  for (JsonObject obj : arr) {
    if (count_ >= MAX_TASKS) break;
    TaskItem& t = tasks_[count_];
    strlcpy(t.id, obj["id"] | "", sizeof(t.id));
    strlcpy(t.title, obj["title"] | "Untitled", sizeof(t.title));
    strlcpy(t.window, obj["window"] | "", sizeof(t.window));
    strlcpy(t.notes, obj["notes"] | "", sizeof(t.notes));
    t.completed = obj["completed"] | false;
    t.snooze_count = obj["snooze_count"] | 0;
    count_++;
  }
  return true;
}

void TaskManagerApp::moveCursor(int delta) {
  if (count_ == 0 || mode_ == TaskViewMode::Detail) return;
  int next = cursor_ + delta;
  if (next < 0) next = static_cast<int>(count_) - 1;
  if (next >= static_cast<int>(count_)) next = 0;
  cursor_ = next;
}

void TaskManagerApp::toggleDetail() {
  if (count_ == 0) return;
  mode_ = (mode_ == TaskViewMode::List) ? TaskViewMode::Detail : TaskViewMode::List;
}

const TaskItem* TaskManagerApp::selected() const {
  if (count_ == 0 || cursor_ < 0 || static_cast<size_t>(cursor_) >= count_) return nullptr;
  return &tasks_[cursor_];
}

bool TaskManagerApp::completeSelected(const char* outbox_path) {
  TaskItem* item = const_cast<TaskItem*>(selected());
  if (!item) return false;
  item->completed = true;
  return appendOutbox(outbox_path, "complete", *item);
}

bool TaskManagerApp::snoozeSelectedHours(uint8_t hours, const char* outbox_path) {
  TaskItem* item = const_cast<TaskItem*>(selected());
  if (!item) return false;
  item->snooze_count++;
  snprintf(item->window, sizeof(item->window), "+%uh", hours);
  return appendOutbox(outbox_path, "snooze", *item);
}

bool TaskManagerApp::appendOutbox(const char* outbox_path, const char* action, const TaskItem& item) {
  File f = SD.open(outbox_path, FILE_APPEND);
  if (!f) return false;
  f.printf("{\"action\":\"%s\",\"id\":\"%s\",\"snooze_count\":%u}\n",
           action, item.id, item.snooze_count);
  f.close();
  return true;
}

}  // namespace mimir
