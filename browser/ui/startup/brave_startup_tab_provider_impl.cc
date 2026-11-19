/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/startup/brave_startup_tab_provider_impl.h"

#include "base/command_line.h"
#include "brave/browser/navigoplus/navigoplus_external_settings.h"
#include "brave/browser/ui/startup/navigoplus_startup_layout.h"
#include "brave/components/constants/webui_url_constants.h"
#include "brave/components/containers/buildflags/buildflags.h"
#include "chrome/browser/extensions/extension_url_overrides.h"
#include "chrome/browser/first_run/first_run.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/startup/startup_tab.h"
#include "chrome/common/webui_url_constants.h"
#include "url/url_constants.h"

#if BUILDFLAG(ENABLE_CONTAINERS)
#include "brave/browser/containers/containers_service_factory.h"
#include "brave/components/containers/core/browser/command_line_container.h"
#include "brave/components/containers/core/browser/container_specifier.h"
#endif  // BUILDFLAG(ENABLE_CONTAINERS)

StartupTabs BraveStartupTabProviderImpl::GetNewTabPageTabs(
    const base::CommandLine& command_line,
    Profile* profile) const {
  // NavigoPlus: don't substitute the homepage when an extension (e.g. a
  // Chrome Web Store "New Tab" override) is actively controlling
  // chrome://newtab - this used to unconditionally win over any such
  // extension, so installing one and choosing "Keep it" at Chromium's own
  // "This extension changed your New Tab page" prompt had no visible
  // effect: every new tab/window still opened here instead of the
  // extension's page. The extension's manifest targets the literal
  // "chrome://newtab" identifier regardless of this fork's own
  // navigoplus:// scheme rename - that's just the key the override registry
  // itself uses, unrelated to what scheme our own internal pages use.
  if (profile &&
      ExtensionUrlOverrides::GetExtensionControllingURL(
          GURL(chrome::kChromeUINewTabURL), profile)) {
    return StartupTabProviderImpl::GetNewTabPageTabs(command_line, profile);
  }
  if (profile && !profile->IsOffTheRecord() && !profile->IsGuestSession()) {
    return {StartupTab(navigoplus::GetHomepageURL())};
  }
  return StartupTabProviderImpl::GetNewTabPageTabs(command_line, profile);
}

StartupTabs BraveStartupTabProviderImpl::GetDistributionFirstRunTabs(
    StartupBrowserCreator* browser_creator) const {
  StartupTabs tabs =
      StartupTabProviderImpl::GetDistributionFirstRunTabs(browser_creator);
  if (first_run::IsChromeFirstRun()) {
    tabs.emplace_back(GURL(kWelcomeURL));
  }
  return tabs;
}

StartupTabs BraveStartupTabProviderImpl::GetCommandLineTabs(
    const base::CommandLine& command_line,
    const base::FilePath& cur_dir,
    Profile* profile) const {
  // NavigoPlus: --np-layout=<file> opens one about:blank placeholder; the
  // window is then filled from the layout file off the UI thread (see
  // navigoplus_startup_layout.h). Other command-line URLs are ignored.
  if (navigoplus::HasStartupLayoutSwitch(command_line)) {
    return {StartupTab(GURL(url::kAboutBlankURL))};
  }
  StartupTabs tabs = StartupTabProviderImpl::GetCommandLineTabs(
      command_line, cur_dir, profile);

#if BUILDFLAG(ENABLE_CONTAINERS)
  // Don't create a temporary container when there's nothing to open in it. The
  // factory returns null when the Containers feature is disabled and for guest
  // and system profiles, so those launches get no container either.
  if (auto* containers_service =
          ContainersServiceFactory::GetForProfile(profile);
      containers_service && !tabs.empty()) {
    const containers::ContainerSpecifier container_specifier =
        containers::GetContainerSpecifierForCommandLineTabs(command_line,
                                                            containers_service);
    for (auto& tab : tabs) {
      tab.container = container_specifier;
    }
  }
#endif  // BUILDFLAG(ENABLE_CONTAINERS)

  return tabs;
}
