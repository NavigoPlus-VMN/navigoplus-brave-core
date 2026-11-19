/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_NEW_TAB_FOCUS_H_
#define BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_NEW_TAB_FOCUS_H_

class GURL;

namespace content {
class WebContents;
}  // namespace content

// NavigoPlus: New Tab and New Window open a web page (navigoplus.com) instead
// of chrome://newtab, and Chromium only puts the cursor in the address bar for
// its own New Tab Page. These make a tab opened that way behave like the New
// Tab Page: the address bar gets the focus, both when the tab opens and when
// the user switches back to it, as long as the tab still shows that page.
namespace navigoplus {

// Marks `contents` as a new tab opened on `url`, and focuses the address bar
// if `contents` is the active tab.
void OpenedAsNewTab(content::WebContents* contents, const GURL& url);

// True if `contents` was opened by OpenedAsNewTab() and its current (pending
// or committed) navigation entry is still that page.
bool IsShowingNewTabPage(content::WebContents* contents);

}  // namespace navigoplus

#endif  // BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_NEW_TAB_FOCUS_H_
