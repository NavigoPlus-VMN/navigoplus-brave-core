/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

// NavigoPlus: unconditionally empty (was "https://cr.brave.com" under
// OFFICIAL_BUILD) - that URL is Brave's own crash-collection server, not
// anywhere NavigoPlus/VMN can see reports from. Until a NavigoPlus-owned
// crash-collection endpoint exists, there is no destination worth uploading
// to, so this stays off unconditionally rather than silently reporting to a
// third party's infrastructure. See also enable_crash_dialog in
// browser/metrics/buildflags/buildflags.gni, which independently hides the
// now-moot opt-in dialog for this same reason.
#define BRAVE_CRASH_REPORTER_CLIENT_GET_UPLOAD_URL return std::string();

#include <components/crash/core/app/crash_reporter_client.cc>
#undef BRAVE_CRASH_REPORTER_CLIENT_GET_UPLOAD_URL
