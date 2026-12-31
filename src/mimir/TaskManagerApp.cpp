#include "TaskManagerApp.h"

#include "MimirStats.h"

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

bool TaskManagerApp::loadWellPrompt(uint16_t dayOfYear, WellPromptItem& out, const char* path) {
  out = WellPromptItem{};
  if (dayOfYear == 0) dayOfYear = 1;
  if (dayOfYear > 365) dayOfYear = 365;

  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(path, doc)) {
    return false;
  }

  JsonArrayConst arr = doc["prompts"].as<JsonArrayConst>();
  if (arr.isNull()) return false;

  for (JsonObjectConst obj : arr) {
    const uint16_t d = obj["day"] | static_cast<uint16_t>(0);
    if (d == dayOfYear) {
      out.day = d;
      strlcpy(out.date, obj["date"] | "", sizeof(out.date));
      strlcpy(out.theme, obj["theme"] | "Reflection", sizeof(out.theme));
      strlcpy(out.prompt, obj["prompt"] | "", sizeof(out.prompt));
      return true;
    }
  }
  return false;
}

bool TaskManagerApp::completeTask(size_t index, const char* outboxPath) {
  if (index >= count_) return false;
  TaskItem& item = tasks_[index];
  item.completed = true;
  const bool ok = appendOutbox(outboxPath, "complete", item);
  if (ok) {
    recordTaskCompletionStats(index);
  }
  return ok;
}

bool TaskManagerApp::snoozeTask(size_t index, uint8_t hours, const char* outboxPath) {
  if (index >= count_) return false;
  TaskItem& item = tasks_[index];
  if (item.snoozeCount < 255) item.snoozeCount++;
  return appendOutbox(outboxPath, "snooze", item, hours);
}

bool TaskManagerApp::recordTaskCompletionStats(size_t index, const char* statsPath) {
  if (index >= count_) return false;
  MimirStats stats;
  if (!MimirStatsStore::load(stats, statsPath)) {
    strlcpy(stats.date, "2027-01-01", sizeof(stats.date));
  }
  stats.tasksDoneToday++;
  stats.tasksCompletedTotal++;
  stats.tokensEarned++;
  return MimirStatsStore::save(stats, statsPath);
}

bool TaskManagerApp::completeWellPrompt(const char* dateYmd, const char* statsPath) {
  MimirStats stats;
  if (!MimirStatsStore::load(stats, statsPath)) {
    strlcpy(stats.date, dateYmd ? dateYmd : "2027-01-01", sizeof(stats.date));
  }
  if (dateYmd && dateYmd[0] != '\0' && strcmp(stats.date, dateYmd) != 0) {
    strlcpy(stats.date, dateYmd, sizeof(stats.date));
    stats.libraryMinutesToday = 0;
    stats.wellPromptDoneToday = false;
    stats.tasksDoneToday = 0;
  }
  if (!stats.wellPromptDoneToday) {
    stats.wellPromptDoneToday = true;
    stats.wellPromptsTotal++;
    stats.tokensEarned++;
  }
  return MimirStatsStore::save(stats, statsPath);
}

bool TaskManagerApp::appendOutbox(const char* outboxPath, const char* action, const TaskItem& item,
                                  const uint8_t hours) {
  Storage.mkdir("/mimir");
  HalFile file = Storage.open(outboxPath, O_WRONLY | O_CREAT | O_APPEND);
  if (!file || !file.isOpen()) {
    LOG_ERR(TAG, "outbox open failed: %s", outboxPath);
    return false;
  }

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
