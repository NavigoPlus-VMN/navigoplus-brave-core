/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/navigoplus/navigoplus_new_tab_focus.h"

#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"
#include "url/gurl.h"

namespace navigoplus {

namespace {

class NewTabMarker : public content::WebContentsUserData<NewTabMarker> {
 public:
  NewTabMarker(const NewTabMarker&) = delete;
  NewTabMarker& operator=(const NewTabMarker&) = delete;
  ~NewTabMarker() override = default;

  const GURL& url() const { return url_; }

 private:
  friend class content::WebContentsUserData<NewTabMarker>;

  NewTabMarker(content::WebContents* contents, const GURL& url)
      : content::WebContentsUserData<NewTabMarker>(*contents), url_(url) {}

  const GURL url_;

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(NewTabMarker);

}  // namespace

void OpenedAsNewTab(content::WebContents* contents, const GURL& url) {
  if (!contents) {
    return;
  }
  contents->RemoveUserData(NewTabMarker::UserDataKey());
  NewTabMarker::CreateForWebContents(contents, url);
  // The tab was already made active (and its focus decided) before it was
  // marked, so decide it again. SetInitialFocus() focuses the address bar when
  // FocusLocationBarByDefault() is true; that goes through the browser's
  // ShouldFocusLocationBarByDefault(), which is false for a background tab, so
  // only the active tab is touched.
  if (contents->FocusLocationBarByDefault()) {
    contents->SetInitialFocus();
  }
}

bool IsShowingNewTabPage(content::WebContents* contents) {
  NewTabMarker* marker =
      contents ? NewTabMarker::FromWebContents(contents) : nullptr;
  if (!marker) {
    return false;
  }
  content::NavigationController& controller = contents->GetController();
  content::NavigationEntry* entry = controller.GetPendingEntry()
                                        ? controller.GetPendingEntry()
                                        : controller.GetLastCommittedEntry();
  // The original request URL also matches when the server redirected.
  return entry && (entry->GetURL() == marker->url() ||
                   entry->GetOriginalRequestURL() == marker->url());
}

}  // namespace navigoplus
