#include "TaskManagerApp.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <PersistableStore.h>

#include <cstdio>
#include <cstring>

namespace mimir {

namespace {
constexpr const char* TAG = "MIMIR";
}  // namespace

bool TaskManagerApp::loadFromSd(const char* path) {
  count_ = 0;

  JsonDocument doc;
  // Silently returns false when the file doesn't exist yet (first boot
  // before mimir-well has synced); logs on an actual read/parse failure.
  if (!PersistableStoreBase::readDocFromFile(path, doc)) {
    return false;
  }

  JsonArrayConst arr = doc["tasks"].as<JsonArrayConst>();
  if (arr.isNull()) {
    LOG_ERR(TAG, "tasks.json has no \"tasks\" array");
    return false;
  }

  for (JsonObjectConst obj : arr) {
    if (count_ >= MAX_TASKS) {
      LOG_DBG(TAG, "tasks.json has more than %u tasks; truncating", static_cast<unsigned>(MAX_TASKS));
      break;
    }
    TaskItem& t = tasks_[count_];
    // Read as const char* (see PersistableStore.h): the std::string
    // converter would drag ArduinoJson's serializer into this TU's flash.
    strlcpy(t.id, obj["id"] | "", sizeof(t.id));
    strlcpy(t.title, obj["title"] | "Untitled", sizeof(t.title));
    strlcpy(t.window, obj["window"] | "", sizeof(t.window));
    strlcpy(t.notes, obj["notes"] | "", sizeof(t.notes));
    t.completed = obj["completed"] | false;
    t.snoozeCount = obj["snooze_count"] | static_cast<uint8_t>(0);
    count_++;
  }
  return true;
}

bool TaskManagerApp::completeTask(size_t index, const char* outboxPath) {
  if (index >= count_) return false;
  TaskItem& item = tasks_[index];
  item.completed = true;
  return appendOutbox(outboxPath, "complete", item);
}

bool TaskManagerApp::snoozeTask(size_t index, uint8_t hours, const char* outboxPath) {
  if (index >= count_) return false;
  TaskItem& item = tasks_[index];
  if (item.snoozeCount < 255) item.snoozeCount++;
  return appendOutbox(outboxPath, "snooze", item, hours);
}

bool TaskManagerApp::appendOutbox(const char* outboxPath, const char* action, const TaskItem& item,
                                  const uint8_t hours) {
  HalFile file = Storage.open(outboxPath, O_WRONLY | O_CREAT | O_APPEND);
  if (!file || !file.isOpen()) {
    LOG_ERR(TAG, "outbox open failed: %s", outboxPath);
    return false;
  }

  // See MAX_OUTBOX_BYTES: a full outbox refuses the append (and the caller
  // surfaces that to the person) instead of dropping older, still-unsynced
  // actions the way PluginEvents' outbox does.
  if (file.fileSize() >= MAX_OUTBOX_BYTES) {
    LOG_ERR(TAG, "outbox at %u-byte cap; dropping \"%s\" for task %s", static_cast<unsigned>(MAX_OUTBOX_BYTES),
             action, item.id);
    file.close();
    return false;
  }

  char line[256];
  const int len = (strcmp(action, "snooze") == 0)
                      ? snprintf(line, sizeof(line), "{\"action\":\"%s\",\"id\":\"%s\",\"hours\":%u,\"snooze_count\":%u}\n",
                                 action, item.id, static_cast<unsigned>(hours), static_cast<unsigned>(item.snoozeCount))
                      : snprintf(line, sizeof(line), "{\"action\":\"%s\",\"id\":\"%s\"}\n", action, item.id);
  if (len <= 0 || static_cast<size_t>(len) >= sizeof(line)) {
    LOG_ERR(TAG, "outbox line build failed for task %s", item.id);
    file.close();
    return false;
  }

  const uint64_t before = file.fileSize64();
  const bool appended =
      file.write(reinterpret_cast<const uint8_t*>(line), static_cast<size_t>(len)) == static_cast<size_t>(len);
  if (!appended) {
    // A torn line would glue onto whatever is appended next and corrupt
    // both as ndjson; cut back to the last complete line instead (mirrors
    // PluginEvents::emit()'s short-write rollback).
    LOG_ERR(TAG, "short outbox append for task %s; rolled back", item.id);
    file.truncate(before);
    file.close();
    return false;
  }
  file.flush();
  file.close();
  return true;
}

}  // namespace mimir
