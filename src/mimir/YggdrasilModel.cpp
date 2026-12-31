#include "YggdrasilModel.h"

#include <ArduinoJson.h>
#include <HalStorage.h>
#include <Logging.h>
#include <PersistableStore.h>

#include <cstdio>
#include <cstring>

namespace mimir {

namespace {
constexpr const char* TAG = "MIMIR_YGG";
}  // namespace

bool YggdrasilModel::load(const char* path) {
  count_ = 0;
  completionPercent_ = 0;

  JsonDocument doc;
  if (!PersistableStoreBase::readDocFromFile(path, doc)) {
    return false;
  }

  completionPercent_ = doc["completion_percent"] | static_cast<uint8_t>(0);
  JsonArrayConst arr = doc["realms"].as<JsonArrayConst>();
  if (arr.isNull()) return false;

  for (JsonObjectConst obj : arr) {
    if (count_ >= MAX_REALMS) break;
    RealmNode& r = realms_[count_];
    strlcpy(r.id, obj["id"] | "", sizeof(r.id));
    strlcpy(r.name, obj["name"] | "", sizeof(r.name));
    r.unlocked = obj["unlocked"] | false;
    r.cost = obj["cost"] | 0U;
    count_++;
  }
  return true;
}

bool YggdrasilModel::save(const char* path) const {
  const char* stage = (completionPercent_ >= 100) ? "WorldTree"
                      : (completionPercent_ >= 75)  ? "Canopy"
                      : (completionPercent_ >= 50)  ? "Growing"
                      : (completionPercent_ >= 25)  ? "YoungAsh"
                      : (completionPercent_ >= 10)  ? "Sprout"
                                                    : "Seed";

  char buf[1024];
  int pos = snprintf(buf, sizeof(buf),
                     "{\n  \"completion_percent\": %u,\n  \"stage\": \"%s\",\n  \"realms\": [\n",
                     static_cast<unsigned>(completionPercent_), stage);
  if (pos <= 0 || static_cast<size_t>(pos) >= sizeof(buf)) return false;

  for (size_t i = 0; i < count_; i++) {
    const RealmNode& r = realms_[i];
    const int n = snprintf(buf + pos, sizeof(buf) - static_cast<size_t>(pos),
                           "    {\"id\": \"%s\", \"name\": \"%s\", \"unlocked\": %s, \"cost\": %u}%s\n",
                           r.id, r.name, r.unlocked ? "true" : "false", static_cast<unsigned>(r.cost),
                           (i + 1 < count_) ? "," : "");
    if (n <= 0 || static_cast<size_t>(pos + n) >= sizeof(buf)) return false;
    pos += n;
  }

  const int tail = snprintf(buf + pos, sizeof(buf) - static_cast<size_t>(pos), "]\n}\n");
  if (tail <= 0 || static_cast<size_t>(pos + tail) >= sizeof(buf)) return false;
  pos += tail;

  Storage.mkdir("/mimir");
  HalFile file = Storage.open(path, O_WRONLY | O_CREAT | O_TRUNC);
  if (!file || !file.isOpen()) {
    LOG_ERR(TAG, "yggdrasil save failed: %s", path);
    return false;
  }
  const size_t written = file.write(reinterpret_cast<const uint8_t*>(buf), static_cast<size_t>(pos));
  file.flush();
  file.close();
  return written == static_cast<size_t>(pos);
}

void YggdrasilModel::refreshCompletion(const MimirStats& stats, const MimirTargets& targets) {
  completionPercent_ = MimirStatsStore::completionPercent(stats, targets);
}

bool YggdrasilModel::unlockRealm(size_t index, MimirStats& stats,
                                 const char* statsPath, const char* statePath) {
  if (index >= count_) return false;
  RealmNode& r = realms_[index];
  if (r.unlocked) return true;
  if (stats.availableTokens() < r.cost) return false;

  stats.tokensSpent += r.cost;
  if (!MimirStatsStore::save(stats, statsPath)) {
    stats.tokensSpent -= r.cost;
    return false;
  }

  r.unlocked = true;
  return save(statePath);
}

}  // namespace mimir
