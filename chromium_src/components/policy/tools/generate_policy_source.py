# Copyright (c) 2024 The Brave Authors. All rights reserved.
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this file,
# You can obtain one at https://mozilla.org/MPL/2.0/.

assert ('CHROMIUM_POLICY_KEY' in globals())

# This override controls the constant written out to:
# `//out/<build_type_here>/gen/components/policy/policy_constants.cc`
# which is then used for the `policy_templates.zip`
# NavigoPlus: this is the actual registry root Chromium's Windows Group
# Policy loader reads ALL policies from at runtime (kRegistryChromePolicyKey
# in chrome_browser_policy_connector.cc), including ExtensionInstallAllowlist
# - completely independent of kCompanyPathName/kProductPathName in
# chromium_install_modes.h. Leaving this as Brave's own path meant our
# installer's ExtensionInstallAllowlist entry (written to
# Software\Policies\NavigoPlus\NavigoPlus\...) was never actually read, since
# the browser was still looking at Software\Policies\BraveSoftware\Brave -
# which is why the preinstalled extension kept showing as "not verified"
# even after that fix.
CHROMIUM_POLICY_KEY = 'SOFTWARE\\\\Policies\\\\NavigoPlus\\\\NavigoPlus'
