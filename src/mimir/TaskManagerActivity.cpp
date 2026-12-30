#include "TaskManagerActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>

#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"

namespace mimir {

namespace fui = freeink::ui;

TaskManagerActivity::TaskManagerActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : UiListActivity("MimirTaskManager", renderer, mappedInput) {}

void TaskManagerActivity::onEnter() {
  UiListActivity::onEnter();
  model.loadFromSd();  // leaves the list empty (count() == 0) on a missing/bad file
  rebuildRowItems();
}

// Derives rowItems/rowSubtitles from `model` only when the task list changes
// (load, complete, snooze) — not on every repaint. Mirrors
// EpubReaderBookmarksActivity::rebuildBookmarkRowItems().
void TaskManagerActivity::rebuildRowItems() {
  rowSubtitles.clear();
  rowItems.clear();
  const size_t n = model.count();
  rowSubtitles.reserve(n);
  rowItems.reserve(n);
  for (size_t i = 0; i < n; i++) {
    const TaskItem& task = model.at(i);
    rowSubtitles.push_back(task.completed ? tr(STR_DONE) : std::string());

    fui::ListItem item;
    item.label = task.title;
    item.value = task.window;
    item.subtitle = rowSubtitles.back().empty() ? nullptr : rowSubtitles.back().c_str();
    item.actionValue = static_cast<int16_t>(i);
    rowItems.push_back(item);
  }
}

void TaskManagerActivity::activateIndex(const int index) {
  if (actionPopup.isActive()) return;
  if (index < 0 || index >= listCount()) return;
  app.clearTapFlash();
  showTaskActions(static_cast<size_t>(index));
}

bool TaskManagerActivity::handleCustomInput() { return actionPopup.handleInput(mappedInput, [this] { requestUpdate(); }); }

void TaskManagerActivity::showTaskActions(const size_t index) {
  if (index >= model.count() || actionPopup.isActive()) return;
  const TaskItem& task = model.at(index);
  const char* options[] = {tr(STR_MIMIR_TASK_COMPLETE), tr(STR_MIMIR_TASK_SNOOZE_1H), tr(STR_MIMIR_TASK_SNOOZE_4H),
                           tr(STR_CANCEL)};
  // Cancel (index 3) starts highlighted so a stray Confirm press doesn't
  // complete or snooze a task the person only meant to look at.
  actionPopup.showMessage(task.title, task.notes[0] ? task.notes : nullptr, options, 4, 3, [this, index](int idx) {
    if (idx == 0) {
      completeTaskAt(index);
    } else if (idx == 1) {
      snoozeTaskAt(index, 1);
    } else if (idx == 2) {
      snoozeTaskAt(index, 4);
    }
    requestUpdate();
  });
  requestUpdate();
}

void TaskManagerActivity::completeTaskAt(const size_t index) {
  if (index >= model.count()) return;
  if (!model.completeTask(index)) {
    LOG_ERR("MIMIR", "task complete not queued to outbox (index %u)", static_cast<unsigned>(index));
  }
  rebuildRowItems();
}

void TaskManagerActivity::snoozeTaskAt(const size_t index, const uint8_t hours) {
  if (index >= model.count()) return;
  if (!model.snoozeTask(index, hours)) {
    LOG_ERR("MIMIR", "task snooze not queued to outbox (index %u)", static_cast<unsigned>(index));
  }
  rebuildRowItems();
}

void TaskManagerActivity::buildScreen(UiScreen& screen) {
  screen.setContentMarginFromScreen(safeAreaContentMargin(renderer));

  if (model.count() == 0) {
    screen.centeredText(tr(STR_MIMIR_NO_TASKS), screen.theme().bodyText);
    return;
  }

  fui::ListProps props = makeListProps();
  props.items = rowItems.data();
  props.count = static_cast<uint16_t>(rowItems.size());
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  syncListViewport(screen, props);
  screen.list(props);
}

void TaskManagerActivity::render(RenderLock&&) {
  renderer.clearScreen();
  drawChrome();
  renderUi();

  if (actionPopup.processRender(renderer, mappedInput)) return;

  drawFooter();
  renderer.displayBuffer();
}

const char* TaskManagerActivity::headerTitle() const { return tr(STR_MIMIR_TASKS); }

}  // namespace mimir
