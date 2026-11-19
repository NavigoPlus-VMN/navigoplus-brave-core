// Copyright (c) 2021 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at http://mozilla.org/MPL/2.0/.

#include "brave/common/extensions/brave_extensions_client.h"

#include <string>

#include "base/check_is_test.h"
#include "base/command_line.h"
#include "brave/components/skus/common/skus_utils.h"
#include "extensions/common/extension_urls.h"

namespace extensions {

BraveExtensionsClient::BraveExtensionsClient() = default;

void BraveExtensionsClient::InitializeWebStoreUrls(
    base::CommandLine* command_line) {
  // Upstream Brave rewrites the webstore update URL to their own
  // go-updater.brave.com proxy (via the --component-updater=url-source=
  // switch appended in BraveMainDelegate::PostEarlyInitialization). That
  // proxy requires a production brave_services_key to authenticate and is
  // not available to this fork, so Chrome Web Store installs/updates must
  // go to the real, public Google endpoint instead.
  webstore_update_url_ = extension_urls::GetDefaultWebstoreUpdateUrl();
  ChromeExtensionsClient::InitializeWebStoreUrls(command_line);
}

bool BraveExtensionsClient::IsScriptableURL(const GURL& url,
                                            std::string* error) const {
  if (skus::IsSafeOrigin(url)) {
    if (error) {
      *error = "This site is protected and cannot be scripted.";
    }
    return false;
  }
  return ChromeExtensionsClient::IsScriptableURL(url, error);
}

const GURL& BraveExtensionsClient::GetWebstoreUpdateURL() const {
  return webstore_update_url_;
}

}  // namespace extensions
