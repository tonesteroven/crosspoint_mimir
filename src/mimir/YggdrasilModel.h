#pragma once
#include <stddef.h>
#include <stdint.h>

#include "MimirStats.h"

namespace mimir {

struct RealmNode {
  char id[24] = {0};
  char name[24] = {0};
  bool unlocked = false;
  uint32_t cost = 0;
};

class YggdrasilModel {
 public:
  static constexpr size_t MAX_REALMS = 7;

  bool load(const char* path = "/mimir/yggdrasil_state.json");
  bool save(const char* path = "/mimir/yggdrasil_state.json") const;

  size_t count() const { return count_; }
  const RealmNode& at(size_t i) const { return realms_[i]; }
  uint8_t completionPercent() const { return completionPercent_; }

  // Spends tokens in /mimir/stats.json to unlock realm `index` in order.
  bool unlockRealm(size_t index, MimirStats& stats,
                   const char* statsPath = "/mimir/stats.json",
                   const char* statePath = "/mimir/yggdrasil_state.json");

  void refreshCompletion(const MimirStats& stats,
                         const MimirTargets& targets = MimirTargets{});

 private:
  RealmNode realms_[MAX_REALMS]{};
  size_t count_ = 0;
  uint8_t completionPercent_ = 0;
};

}  // namespace mimir
