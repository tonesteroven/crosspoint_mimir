#pragma once

#include <string>
#include <vector>

#include "TaskManagerApp.h"
#include "activities/UiListActivity.h"
#include "components/OptionPopup.h"

namespace mimir {

// Lists tasks loaded from /mimir/tasks.json (TaskManagerApp). Selecting a
// row opens an action popup carrying its notes (the "detail" view) with
// Complete / Snooze 1h / Snooze 4h / Cancel — the same list-plus-action-popup
// shape as EpubReaderBookmarksActivity, reused here instead of a second full
// screen for "detail".
class TaskManagerActivity final : public UiListActivity {
 public:
  explicit TaskManagerActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void render(RenderLock&&) override;

 private:
  TaskManagerApp model;
  // Rebuilt from `model` only on load/mutation (see rebuildRowItems()), not
  // on every repaint — same reasoning as
  // EpubReaderBookmarksActivity::rebuildBookmarkRowItems().
  std::vector<std::string> rowSubtitles;
  std::vector<freeink::ui::ListItem> rowItems;
  OptionPopup actionPopup;

  void rebuildRowItems();

  int listCount() const override { return static_cast<int>(model.count()); }
  void buildScreen(UiScreen& screen) override;
  void activateIndex(int index) override;
  bool handleCustomInput() override;
  const char* headerTitle() const override;

  void showTaskActions(size_t index);
  void completeTaskAt(size_t index);
  void snoozeTaskAt(size_t index, uint8_t hours);
};

}  // namespace mimir
