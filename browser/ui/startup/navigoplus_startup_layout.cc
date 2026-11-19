/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/startup/navigoplus_startup_layout.h"

#include <algorithm>
#include <utility>

#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "brave/browser/navigoplus/navigoplus_external_settings.h"
#include "chrome/browser/tab_group_sync/tab_group_sync_service_factory.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/saved_tab_groups/public/tab_group_sync_service.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "content/public/browser/web_contents.h"
#include "url/url_constants.h"

namespace navigoplus {

namespace {

constexpr size_t kMaxLayoutFileBytes = 1024 * 1024;
constexpr size_t kMaxTabs = 100;

struct ColorName {
  const char* name;
  tab_groups::TabGroupColorId color;
};
constexpr ColorName kColors[] = {
    {"grey", tab_groups::TabGroupColorId::kGrey},
    {"gray", tab_groups::TabGroupColorId::kGrey},
    {"blue", tab_groups::TabGroupColorId::kBlue},
    {"red", tab_groups::TabGroupColorId::kRed},
    {"yellow", tab_groups::TabGroupColorId::kYellow},
    {"green", tab_groups::TabGroupColorId::kGreen},
    {"pink", tab_groups::TabGroupColorId::kPink},
    {"purple", tab_groups::TabGroupColorId::kPurple},
    {"cyan", tab_groups::TabGroupColorId::kCyan},
    {"orange", tab_groups::TabGroupColorId::kOrange},
};

void AddNote(std::string* error, const std::string& note) {
  if (!error) {
    return;
  }
  if (!error->empty()) {
    error->append("; ");
  }
  error->append(note);
}

std::optional<GURL> ParseUrl(const std::string& spec, std::string* error) {
  GURL url(spec);
  if (!url.is_valid() || !url.SchemeIsHTTPOrHTTPS()) {
    AddNote(error, "skipped URL (only valid http/https allowed): " + spec);
    return std::nullopt;
  }
  return url;
}

std::optional<LayoutTab> ParseTab(const base::Value& value,
                                  size_t* total,
                                  std::string* error) {
  const base::DictValue* dict = value.GetIfDict();
  if (!dict) {
    AddNote(error, "skipped a tab that is not an object");
    return std::nullopt;
  }
  LayoutTab tab;
  if (const std::string* url = dict->FindString("url")) {
    if (auto parsed = ParseUrl(*url, error)) {
      tab.urls.push_back(*parsed);
    }
  } else if (const base::ListValue* urls = dict->FindList("urls")) {
    for (const base::Value& item : *urls) {
      const std::string* spec = item.GetIfString();
      if (!spec) {
        continue;
      }
      if (auto parsed = ParseUrl(*spec, error)) {
        tab.urls.push_back(*parsed);
      }
    }
    if (tab.urls.size() > 2) {
      AddNote(error, "a split view shows at most two pages; extra URLs dropped");
      tab.urls.resize(2);
    }
  }
  if (tab.urls.empty()) {
    AddNote(error, "skipped a tab with no usable URL");
    return std::nullopt;
  }
  if (*total + tab.urls.size() > kMaxTabs) {
    AddNote(error, "too many tabs; the rest of the layout was dropped");
    return std::nullopt;
  }
  *total += tab.urls.size();
  if (const std::string* split = dict->FindString("split")) {
    if (*split == "stacked") {
      tab.split_layout = split_tabs::SplitTabLayout::kStacked;
    } else if (*split != "side-by-side") {
      AddNote(error, "unknown split \"" + *split + "\", using side-by-side");
    }
  }
  if (std::optional<double> ratio = dict->FindDouble("ratio")) {
    tab.split_ratio = std::clamp(*ratio, 0.1, 0.9);
  }
  return tab;
}

bool ParseTabs(const base::ListValue* list,
               LayoutSection* section,
               size_t* total,
               std::string* error) {
  if (!list) {
    return false;
  }
  for (const base::Value& value : *list) {
    if (auto tab = ParseTab(value, total, error)) {
      section->tabs.push_back(std::move(*tab));
    }
  }
  return !section->tabs.empty();
}

struct LoadResult {
  std::optional<StartupLayout> layout;
  std::string error;
};

LoadResult ReadAndParse(const base::FilePath& path) {
  LoadResult result;
  std::string contents;
  if (!base::ReadFileToStringWithMaxSize(path, &contents,
                                         kMaxLayoutFileBytes)) {
    result.error = "cannot read " + path.AsUTF8Unsafe();
    return result;
  }
  result.layout = ParseStartupLayout(contents, &result.error);
  return result;
}

void ApplyLayout(base::WeakPtr<BrowserWindowInterface> browser,
                 base::WeakPtr<content::WebContents> placeholder,
                 LoadResult result) {
  if (!browser) {
    return;
  }
  TabStripModel* tab_strip = browser->GetTabStripModel();
  int insert_at = tab_strip->count();
  if (placeholder) {
    int index = tab_strip->GetIndexOfWebContents(placeholder.get());
    if (index != TabStripModel::kNoTab) {
      insert_at = index + 1;
    }
  }

  if (!result.layout) {
    LOG(ERROR) << "NavigoPlus --" << kLayoutSwitch << ": " << result.error
               << " - opening the homepage instead";
    chrome::AddTabAt(browser.get(), GetHomepageURL(), insert_at,
             /*foreground=*/true);
  } else {
    if (!result.error.empty()) {
      LOG(WARNING) << "NavigoPlus --" << kLayoutSwitch << ": " << result.error;
    }
    content::WebContents* first = nullptr;
    for (const LayoutSection& section : result.layout->sections) {
      std::vector<int> section_indices;
      for (const LayoutTab& tab : section.tabs) {
        std::vector<int> tab_indices;
        for (const GURL& url : tab.urls) {
          content::WebContents* contents = chrome::AddAndReturnTabAt(
              browser.get(), url, insert_at, /*foreground=*/false);
          if (!contents) {
            continue;
          }
          if (!first) {
            first = contents;
          }
          // Read back the real index rather than trusting `insert_at`.
          int index = tab_strip->GetIndexOfWebContents(contents);
          tab_indices.push_back(index);
          insert_at = index + 1;
        }
        if (tab_indices.size() == 2) {
          tab_strip->AddToNewSplit(
              tab_indices,
              split_tabs::SplitTabVisualData(tab.split_layout,
                                             tab.split_ratio),
              split_tabs::SplitTabCreatedSource::kTabContextMenu);
        }
        section_indices.insert(section_indices.end(), tab_indices.begin(),
                               tab_indices.end());
      }
      if (section.is_group && !section_indices.empty()) {
        std::sort(section_indices.begin(), section_indices.end());
        tab_groups::TabGroupId group =
            tab_strip->AddToNewGroup(section_indices);
        tab_strip->ChangeTabGroupVisuals(
            group, tab_groups::TabGroupVisualData(section.title,
                                                  section.color));
      }
    }
    if (first) {
      tab_strip->ActivateTabAt(tab_strip->GetIndexOfWebContents(first));
    }
  }

  if (placeholder) {
    int index = tab_strip->GetIndexOfWebContents(placeholder.get());
    if (index != TabStripModel::kNoTab && tab_strip->count() > 1) {
      tab_strip->CloseWebContentsAt(index, TabCloseTypes::CLOSE_NONE);
    }
  }
}

// Builds the layout once the tab group sync service is initialized. A group
// created before that keeps empty visuals: the sync service stores a saved
// copy at creation (title/color still unset) and, when it was not initialized
// yet, its post-init reconciliation copies that saved copy back over the
// local group (LocalTabGroupListener::UpdateFromSync), so the title and color
// set here were lost. Owns itself; deleted after Run().
class LayoutApplier : public tab_groups::TabGroupSyncService::Observer {
 public:
  static void Start(base::WeakPtr<BrowserWindowInterface> browser,
                    base::WeakPtr<content::WebContents> placeholder,
                    LoadResult result) {
    if (!browser) {
      return;
    }
    tab_groups::TabGroupSyncService* service =
        tab_groups::TabGroupSyncServiceFactory::GetForProfile(
            browser->GetProfile());
    auto* applier =
        new LayoutApplier(browser, placeholder, std::move(result));
    if (!service) {
      applier->Run();
      return;
    }
    // Never wait forever if the service does not come up.
    applier->timeout_.Start(FROM_HERE, base::Seconds(10),
                            base::BindOnce(&LayoutApplier::Run,
                                           applier->weak_factory_.GetWeakPtr()));
    // Calls OnInitialized() at once when the service is already initialized.
    applier->observation_.Observe(service);
  }

  // tab_groups::TabGroupSyncService::Observer:
  void OnInitialized() override {
    // Not from inside AddObserver(): finish in a fresh task.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&LayoutApplier::Run, weak_factory_.GetWeakPtr()));
  }
  void OnWillBeDestroyed() override { observation_.Reset(); }

 private:
  LayoutApplier(base::WeakPtr<BrowserWindowInterface> browser,
                base::WeakPtr<content::WebContents> placeholder,
                LoadResult result)
      : browser_(browser),
        placeholder_(placeholder),
        result_(std::move(result)) {}
  ~LayoutApplier() override = default;

  void Run() {
    observation_.Reset();
    timeout_.Stop();
    ApplyLayout(browser_, placeholder_, std::move(result_));
    delete this;
  }

  base::WeakPtr<BrowserWindowInterface> browser_;
  base::WeakPtr<content::WebContents> placeholder_;
  LoadResult result_;
  base::OneShotTimer timeout_;
  base::ScopedObservation<tab_groups::TabGroupSyncService,
                          tab_groups::TabGroupSyncService::Observer>
      observation_{this};
  base::WeakPtrFactory<LayoutApplier> weak_factory_{this};
};

}  // namespace

LayoutTab::LayoutTab() = default;
LayoutTab::LayoutTab(const LayoutTab&) = default;
LayoutTab& LayoutTab::operator=(const LayoutTab&) = default;
LayoutTab::~LayoutTab() = default;

LayoutSection::LayoutSection() = default;
LayoutSection::LayoutSection(const LayoutSection&) = default;
LayoutSection& LayoutSection::operator=(const LayoutSection&) = default;
LayoutSection::~LayoutSection() = default;

StartupLayout::StartupLayout() = default;
StartupLayout::StartupLayout(const StartupLayout&) = default;
StartupLayout& StartupLayout::operator=(const StartupLayout&) = default;
StartupLayout::~StartupLayout() = default;

std::optional<StartupLayout> ParseStartupLayout(std::string_view json,
                                                std::string* error) {
  std::optional<base::DictValue> root = base::JSONReader::ReadDict(
      json, base::JSON_ALLOW_TRAILING_COMMAS | base::JSON_ALLOW_COMMENTS);
  if (!root) {
    AddNote(error, "not a valid JSON object");
    return std::nullopt;
  }
  StartupLayout layout;
  size_t total = 0;

  LayoutSection ungrouped;
  if (ParseTabs(root->FindList("tabs"), &ungrouped, &total, error)) {
    layout.sections.push_back(std::move(ungrouped));
  }

  if (const base::ListValue* groups = root->FindList("groups")) {
    for (const base::Value& value : *groups) {
      const base::DictValue* dict = value.GetIfDict();
      if (!dict) {
        AddNote(error, "skipped a group that is not an object");
        continue;
      }
      LayoutSection group;
      group.is_group = true;
      if (const std::string* title = dict->FindString("title")) {
        group.title = base::UTF8ToUTF16(*title);
      }
      if (const std::string* color = dict->FindString("color")) {
        auto* it = std::find_if(
            std::begin(kColors), std::end(kColors),
            [&](const ColorName& c) { return *color == c.name; });
        if (it != std::end(kColors)) {
          group.color = it->color;
        } else {
          AddNote(error, "unknown color \"" + *color + "\", using grey");
        }
      }
      if (ParseTabs(dict->FindList("tabs"), &group, &total, error)) {
        layout.sections.push_back(std::move(group));
      } else {
        AddNote(error, "skipped a group with no usable tab");
      }
    }
  }

  if (layout.sections.empty()) {
    AddNote(error, "the layout has no usable tab");
    return std::nullopt;
  }
  return layout;
}

bool HasStartupLayoutSwitch(const base::CommandLine& command_line) {
  return command_line.HasSwitch(kLayoutSwitch);
}

void MaybeApplyStartupLayout(BrowserWindowInterface* browser,
                             const base::CommandLine& command_line,
                             const base::FilePath& cur_dir) {
  if (!browser || !HasStartupLayoutSwitch(command_line)) {
    return;
  }
  base::FilePath path = command_line.GetSwitchValuePath(kLayoutSwitch);
  if (!path.IsAbsolute() && !cur_dir.empty()) {
    path = cur_dir.Append(path);
  }
  content::WebContents* active =
      browser->GetTabStripModel()->GetActiveWebContents();
  base::WeakPtr<content::WebContents> placeholder;
  if (active && active->GetVisibleURL() == GURL(url::kAboutBlankURL)) {
    placeholder = active->GetWeakPtr();
  }
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_BLOCKING},
      base::BindOnce(&ReadAndParse, path),
      base::BindOnce(&LayoutApplier::Start, browser->GetWeakPtr(),
                     std::move(placeholder)));
}

}  // namespace navigoplus
