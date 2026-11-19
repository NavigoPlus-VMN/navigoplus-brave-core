/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

// NavigoPlus launch statistics: see navigoplus_launch_stats.h.

#include "brave/browser/navigoplus/navigoplus_launch_stats.h"

#include <memory>
#include <string>
#include <utility>

#include "base/command_line.h"
#include "base/functional/bind.h"
#include "base/logging.h"
#include "base/rand_util.h"
#include "base/strings/escape.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "base/version_info/version_info.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "net/base/load_flags.h"
#include "net/http/http_response_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "url/gurl.h"

namespace navigoplus {

namespace {

constexpr base::TimeDelta kDelay = base::Seconds(10);

net::NetworkTrafficAnnotationTag LaunchStatsAnnotation() {
  return net::DefineNetworkTrafficAnnotation("navigoplus_launch_stats", R"(
    semantics {
      sender: "NavigoPlus launch statistics"
      description:
        "When NavigoPlus starts, one anonymous event is sent to VMN's Matomo "
        "(analytics.vmn.net) to count browser launches per version."
      trigger: "Browser startup (about 10 seconds after it)."
      data:
        "Event 'browser started' with the NavigoPlus version and a random "
        "visitor id that is not stored. No browsing data."
      destination: OTHER
      destination_other: "VMN's Matomo analytics server."
    }
    policy {
      cookies_allowed: NO
      setting:
        "Settings > Privacy and security > Data collection > Send anonymous "
        "launch statistics."
      policy_exception_justification: "Not implemented."
    })");
}

std::string Param(const char* key, const std::string& value) {
  return std::string(key) + "=" + base::EscapeQueryParamValue(value, true);
}

void OnSent(std::unique_ptr<network::SimpleURLLoader> loader,
            scoped_refptr<net::HttpResponseHeaders> headers) {
  VLOG(1) << "NavigoPlus launch stats: net error " << loader->NetError()
          << ", HTTP "
          << (headers ? headers->response_code() : 0);
}

void SendLaunchStats() {
  if (!g_browser_process || !g_browser_process->shared_url_loader_factory()) {
    return;
  }
  // The Settings switch lives in the profile; use the last-used profile.
  Profile* profile = ProfileManager::GetLastUsedProfileIfLoaded();
  if (!profile || profile->IsOffTheRecord() ||
      !profile->GetPrefs()->GetBoolean(kLaunchStatsEnabled)) {
    VLOG(1) << "NavigoPlus launch stats: off (no profile or Settings)";
    return;
  }
  const base::CommandLine& cl = *base::CommandLine::ForCurrentProcess();
  GURL url(cl.HasSwitch(kMatomoUrlSwitch)
               ? cl.GetSwitchValueASCII(kMatomoUrlSwitch)
               : std::string(kMatomoUrl));
  if (!url.is_valid() || !url.SchemeIsHTTPOrHTTPS()) {
    return;
  }

  const std::string version(version_info::GetVersionNumber());
  const std::string body = base::JoinString(
      {Param("idsite", kMatomoSiteId), Param("rec", "1"), Param("apiv", "1"),
       Param("send_image", "0"), Param("new_visit", "1"),
       Param("_id", base::ToLowerASCII(base::HexEncode(base::RandBytesAsVector(8)))),
       Param("rand", base::NumberToString(base::RandUint64())),
       Param("url", "app://navigoplus/" + version),
       Param("action_name", "NavigoPlus/browser started"),
       Param("e_c", "NavigoPlus"), Param("e_a", "browser started"),
       Param("e_n", version)},
      "&");

  auto request = std::make_unique<network::ResourceRequest>();
  request->url = url;
  request->method = "POST";
  request->credentials_mode = network::mojom::CredentialsMode::kOmit;
  request->load_flags = net::LOAD_DISABLE_CACHE;
  auto loader = network::SimpleURLLoader::Create(std::move(request),
                                                 LaunchStatsAnnotation());
  loader->AttachStringForUpload(body, "application/x-www-form-urlencoded");
  loader->SetTimeoutDuration(base::Seconds(30));
  network::SimpleURLLoader* raw = loader.get();
  raw->DownloadHeadersOnly(
      g_browser_process->shared_url_loader_factory().get(),
      base::BindOnce(&OnSent, std::move(loader)));
}

}  // namespace

void RegisterLaunchStatsProfilePrefs(PrefRegistrySimple* registry) {
  registry->RegisterBooleanPref(kLaunchStatsEnabled, true);
}

void ScheduleLaunchStats() {
  if (base::CommandLine::ForCurrentProcess()->HasSwitch(kNoLaunchStatsSwitch)) {
    return;
  }
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE, base::BindOnce(&SendLaunchStats), kDelay);
}

}  // namespace navigoplus
