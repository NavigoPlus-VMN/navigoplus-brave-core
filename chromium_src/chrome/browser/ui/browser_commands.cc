/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/browser_commands.h"

#include "base/check.h"
#include "brave/browser/navigoplus/navigoplus_external_settings.h"
#include "brave/browser/navigoplus/navigoplus_new_tab_focus.h"
#include "brave/browser/ui/tabs/brave_tab_strip_model.h"
#include "brave/components/commander/common/buildflags/buildflags.h"
#include "brave/components/tor/buildflags/buildflags.h"
#include "chrome/browser/extensions/extension_url_overrides.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/common/webui_url_constants.h"

class ReadingListModel;

namespace {

// Returns true if the reload was handled by Brave (a new Tor connection was
// triggered) and the caller should return early.
bool BraveMaybeHandleReloadBypassingCache(BrowserWindowInterface* browser) {
#if BUILDFLAG(ENABLE_TOR)
  Profile* profile = browser->GetProfile();
  DCHECK(profile);
  // NewTorConnectionForSite will do hard reload after obtaining new identity
  if (profile->IsTor()) {
    brave::NewTorConnectionForSite(browser);
    return true;
  }
#endif  // BUILDFLAG(ENABLE_TOR)
  return false;
}

// NavigoPlus: new windows open on the homepage URL; new tabs and new split
// views on the new-tab URL. Both can come from the partner's external settings
// file (brave/browser/navigoplus/navigoplus_external_settings.h).

// NavigoPlus: see the matching comment in
// brave/browser/ui/startup/brave_startup_tab_provider_impl.cc - don't
// substitute the homepage when an extension is actively controlling
// chrome://newtab, or installing a "New Tab" override extension and
// choosing "Keep it" at Chromium's own prompt has no visible effect.
bool IsNewTabPageControlledByExtension(Profile* profile) {
  return ExtensionUrlOverrides::GetExtensionControllingURL(
      GURL(chrome::kChromeUINewTabURL), profile);
}

}  // namespace

namespace chrome {

// Upstream function, renamed by rewrite rule (see
// brave/rewrite/chrome/browser/ui/browser_commands.cc.yaml). Default
// argument matches the upstream declaration in browser_commands.h, since
// callers within the same original .cc (e.g. NewEmptyWindow) still call the
// unrenamed `OpenEmptyWindow` name, which resolves to the override below
// instead - that's the whole point of only renaming the definition, not
// every call site.
BrowserWindowInterface* OpenEmptyWindow_ChromiumImpl(
    Profile* profile,
    bool should_trigger_session_restore = true);

// Upstream function, renamed by rewrite rule (see
// brave/rewrite/chrome/browser/ui/browser_commands.cc.yaml). Same reasoning
// as OpenEmptyWindow_ChromiumImpl above.
content::WebContents& NewTab_ChromiumImpl(BrowserWindowInterface* browser,
                                          NewTabTypes context);

// NavigoPlus: the URL a new split view's second pane opens on. Called from
// NewSplitTab() in the vendored file, where a rewrite rule replaces upstream's
// whole `new_tab_url` initializer with a call to this (see
// brave/rewrite/chrome/browser/ui/browser_commands.cc.yaml). The whole
// initializer is replaced rather than one constant, because upstream picks
// between two NTP URLs depending on whether the window has more than one tab,
// and both branches have to land on the homepage.
//
// Off-the-record profiles keep upstream's regular-NTP choice, which renders the
// private-window page; and an extension that has taken over the New Tab Page
// is respected, matching NewTab() below.
//
// Deliberately `static`: if the rewrite rule ever stops applying (a silent
// failure mode after Chromium version bumps), this becomes an unused function
// and the compiler says so, instead of split views quietly reverting to the
// default New Tab Page.
static GURL NavigoPlusSplitViewNewTabURL(BrowserWindowInterface* browser) {
  Profile* profile = browser->GetProfile();
  if (profile->IsOffTheRecord()) {
    return chrome::ChromeUINewTabURLAsGURL();
  }
  if (IsNewTabPageControlledByExtension(profile)) {
    return GURL(chrome::kChromeUINewTabURL);
  }
  return navigoplus::GetNewTabURL();
}

// NavigoPlus: open new (non-incognito) windows to the fork's homepage
// instead of the New Tab Page. Rather than trying to redirect the blank tab
// the upstream impl already added (which races against its own pending NTP
// navigation), add a fresh tab with the right URL from the start and close
// the blank one - mirroring how the startup-page override avoids the same
// race by specifying the destination URL upfront.
BrowserWindowInterface* OpenEmptyWindow(Profile* profile,
                                        bool should_trigger_session_restore) {
  BrowserWindowInterface* browser = OpenEmptyWindow_ChromiumImpl(
      profile, should_trigger_session_restore);
  if (browser && !profile->IsOffTheRecord() &&
      !IsNewTabPageControlledByExtension(profile) &&
      browser->GetTabStripModel()->count() == 1) {
    // Like the New Tab Page it replaces, the window opens with the cursor in
    // the address bar.
    const GURL homepage_url = navigoplus::GetHomepageURL();
    navigoplus::OpenedAsNewTab(
        AddAndReturnTabAt(browser, homepage_url, -1, true), homepage_url);
    browser->GetTabStripModel()->CloseWebContentsAt(
        0, TabCloseTypes::CLOSE_NONE);
  }
  return browser;
}

// NavigoPlus: open new tabs (Ctrl+T / the "+" button) to the fork's
// homepage instead of the New Tab Page, for non-incognito browsers. Same
// add-then-close technique as OpenEmptyWindow above, so this isn't racing
// against the blank tab's own pending New Tab Page navigation.
content::WebContents& NewTab(BrowserWindowInterface* browser,
                             NewTabTypes context) {
  content::WebContents& web_contents = NewTab_ChromiumImpl(browser, context);
  if (!browser->GetProfile()->IsOffTheRecord() &&
      !IsNewTabPageControlledByExtension(browser->GetProfile())) {
    TabStripModel* tab_strip_model = browser->GetTabStripModel();
    int index = tab_strip_model->GetIndexOfWebContents(&web_contents);
    if (index != TabStripModel::kNoTab) {
      const GURL new_tab_url = navigoplus::GetNewTabURL();
      content::WebContents* new_contents =
          AddAndReturnTabAt(browser, new_tab_url, index, true);
      // Like the New Tab Page it replaces, the tab opens with the cursor in
      // the address bar.
      navigoplus::OpenedAsNewTab(new_contents, new_tab_url);
      tab_strip_model->CloseWebContentsAt(
          tab_strip_model->GetIndexOfWebContents(&web_contents),
          TabCloseTypes::CLOSE_NONE);
      return *new_contents;
    }
  }
  return web_contents;
}

}  // namespace chrome

#include <chrome/browser/ui/browser_commands.cc>
