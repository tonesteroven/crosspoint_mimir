#include "YggdrasilActivity.h"

#include <GfxRenderer.h>
#include <Logging.h>

#include <cstdio>
#include <cstring>

namespace mimir {

namespace {
constexpr const char* TAG = "MIMIR_YGG_UI";
constexpr const char* STATS_PATH = "/mimir/stats.json";
constexpr const char* STATE_PATH = "/mimir/yggdrasil_state.json";
}  // namespace

YggdrasilActivity::YggdrasilActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : renderer_(renderer), mappedInput_(mappedInput) {}

void YggdrasilActivity::onEnter() {
  selectedIndex_ = 0;
  statusMsg_[0] = '\0';
  reloadState();
}

void YggdrasilActivity::reloadState() {
  if (!MimirStatsStore::load(stats_, STATS_PATH)) {
    stats_ = MimirStats{};
    strlcpy(stats_.date, "2027-01-01", sizeof(stats_.date));
  }

  if (!model_.load(STATE_PATH)) {
    LOG_DBG(TAG, "yggdrasil_state.json missing or unreadable; starting empty");
  }
  model_.refreshCompletion(stats_);
}

bool YggdrasilActivity::handleInput() {
  // Hook this into your X4C button/input mapper:
  // - Up/Down adjusts selectedIndex_ (0 .. model_.count() - 1)
  // - Confirm calls tryUnlockSelected()
  // Keep this stub safe so non-mapped builds still compile cleanly.
  (void)mappedInput_;
  return false;
}

void YggdrasilActivity::tryUnlockSelected() {
  if (model_.count() == 0 || selectedIndex_ >= model_.count()) return;

  const RealmNode& realm = model_.at(selectedIndex_);
  if (realm.unlocked) {
    snprintf(statusMsg_, sizeof(statusMsg_), "%s is already unlocked.", realm.name);
    return;
  }

  if (model_.unlockRealm(selectedIndex_, stats_, STATS_PATH, STATE_PATH)) {
    model_.refreshCompletion(stats_);
    snprintf(statusMsg_, sizeof(statusMsg_), "Unlocked %s!", realm.name);
  } else {
    snprintf(statusMsg_, sizeof(statusMsg_), "Need %u tokens (%u avail).",
             static_cast<unsigned>(realm.cost),
             static_cast<unsigned>(stats_.availableTokens()));
  }
}

void YggdrasilActivity::render() {
  renderer_.clearScreen();

  char header[96];
  snprintf(header, sizeof(header), "Yggdrasil  %u%%  |  Tokens: %u",
           static_cast<unsigned>(model_.completionPercent()),
           static_cast<unsigned>(stats_.availableTokens()));
  renderer_.drawText(16, 20, header);

  const size_t n = model_.count();
  for (size_t i = 0; i < n; i++) {
    const RealmNode& r = model_.at(i);
    const char cursor = (i == selectedIndex_) ? '>' : ' ';
    char line[96];
    if (r.unlocked) {
      snprintf(line, sizeof(line), "%c [OK] %s", cursor, r.name);
    } else {
      snprintf(line, sizeof(line), "%c [%uT] %s", cursor, static_cast<unsigned>(r.cost), r.name);
    }
    renderer_.drawText(16, static_cast<int>(64 + i * 34), line);
  }

  if (statusMsg_[0] != '\0') {
    renderer_.drawText(16, 330, statusMsg_);
  }

  renderer_.displayBuffer();
}

}  // namespace mimir
