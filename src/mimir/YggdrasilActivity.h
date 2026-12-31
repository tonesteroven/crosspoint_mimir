#pragma once
#include <stddef.h>
#include <stdint.h>

#include "MimirStats.h"
#include "YggdrasilModel.h"

class GfxRenderer;
class MappedInputManager;

namespace mimir {

class YggdrasilActivity {
 public:
  YggdrasilActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter();
  bool handleInput();
  void render();

  size_t selectedIndex() const { return selectedIndex_; }
  uint8_t completionPercent() const { return model_.completionPercent(); }
  uint32_t availableTokens() const { return stats_.availableTokens(); }
  const char* statusMessage() const { return statusMsg_; }

 private:
  GfxRenderer& renderer_;
  MappedInputManager& mappedInput_;

  MimirStats stats_{};
  YggdrasilModel model_{};

  size_t selectedIndex_ = 0;
  char statusMsg_[96] = {0};

  void reloadState();
  void tryUnlockSelected();
};

}  // namespace mimir
