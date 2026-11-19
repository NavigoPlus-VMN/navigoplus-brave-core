/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_STARTUP_NAVIGOPLUS_STARTUP_LAYOUT_H_
#define BRAVE_BROWSER_UI_STARTUP_NAVIGOPLUS_STARTUP_LAYOUT_H_

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tab_groups/tab_group_color.h"
#include "url/gurl.h"

class BrowserWindowInterface;

namespace base {
class CommandLine;
class FilePath;
}  // namespace base

// NavigoPlus: open a window laid out from a JSON file given on the command
// line:
//
//   navigoplus.exe --np-layout=C:\layouts\work.json
//
//   { "tabs":   [ { "url": "https://a.example/" } ],
//     "groups": [ { "title": "Markets", "color": "blue",
//                   "tabs": [ { "urls": ["https://b.example/",
//                                        "https://c.example/"],
//                               "split": "side-by-side", "ratio": 0.5 },
//                             { "url": "https://d.example/" } ] } ] }
//
// "tabs" (ungrouped) open first, then each group in order. A tab shows one
// page ("url") or a two-pane split view ("urls", exactly two; "split" is
// "side-by-side" (default) or "stacked"; "ratio" is the first pane's share,
// 0.1-0.9, default 0.5). Group colors: grey, blue, red, yellow, green, pink,
// purple, cyan, orange. Only http and https URLs are accepted.
//
// Flow: the startup tab provider opens one about:blank placeholder for the
// launch (so the normal startup/already-running paths are unchanged and no
// homepage tab appears), then MaybeApplyStartupLayout() reads and parses the
// file off the UI thread and replaces the placeholder with the layout. An
// unreadable or invalid file opens the NavigoPlus homepage instead and logs
// the reason.
namespace navigoplus {

inline constexpr char kLayoutSwitch[] = "np-layout";

struct LayoutTab {
  LayoutTab();
  LayoutTab(const LayoutTab&);
  LayoutTab& operator=(const LayoutTab&);
  ~LayoutTab();

  std::vector<GURL> urls;  // 1 = normal tab, 2 = split view.
  split_tabs::SplitTabLayout split_layout =
      split_tabs::SplitTabLayout::kSideBySide;
  double split_ratio = 0.5;
};

struct LayoutSection {
  LayoutSection();
  LayoutSection(const LayoutSection&);
  LayoutSection& operator=(const LayoutSection&);
  ~LayoutSection();

  bool is_group = false;
  std::u16string title;
  tab_groups::TabGroupColorId color = tab_groups::TabGroupColorId::kGrey;
  std::vector<LayoutTab> tabs;
};

struct StartupLayout {
  StartupLayout();
  StartupLayout(const StartupLayout&);
  StartupLayout& operator=(const StartupLayout&);
  ~StartupLayout();

  std::vector<LayoutSection> sections;
};

// Parses the JSON described above. Returns std::nullopt and sets `error` when
// the file is not usable (bad JSON, no valid tab). Individual bad entries
// (wrong scheme, more than two URLs, unknown color) are skipped or corrected
// and reported in `error` while parsing still succeeds.
std::optional<StartupLayout> ParseStartupLayout(std::string_view json,
                                                std::string* error);

// True when the command line asks for a layout.
bool HasStartupLayoutSwitch(const base::CommandLine& command_line);

// Called right after the startup browser window is created. No-op without the
// switch. The active tab of `browser` must be the about:blank placeholder.
void MaybeApplyStartupLayout(BrowserWindowInterface* browser,
                             const base::CommandLine& command_line,
                             const base::FilePath& cur_dir);

}  // namespace navigoplus

#endif  // BRAVE_BROWSER_UI_STARTUP_NAVIGOPLUS_STARTUP_LAYOUT_H_
