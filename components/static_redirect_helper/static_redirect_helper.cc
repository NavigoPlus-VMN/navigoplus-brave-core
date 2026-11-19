// Copyright (c) 2025 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/static_redirect_helper/static_redirect_helper.h"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>

#include "base/no_destructor.h"
#include "brave/components/constants/network_constants.h"
#include "brave/components/geolocation/brave_geolocation_buildflags.h"
#include "brave/components/safebrowsing/buildflags.h"
#include "extensions/common/url_pattern.h"

namespace brave {

namespace {

bool g_safebrowsing_api_endpoint_for_testing_ = false;

std::string_view GetSafeBrowsingEndpoint() {
  if (g_safebrowsing_api_endpoint_for_testing_) {
    return kSafeBrowsingTestingEndpoint;
  }
  return BUILDFLAG(SAFEBROWSING_ENDPOINT);
}

}  // namespace

void SetSafeBrowsingEndpointForTesting(bool testing) {
  g_safebrowsing_api_endpoint_for_testing_ = testing;
}

void StaticRedirectHelper(const GURL& request_url, GURL* new_url) {
  GURL::Replacements replacements;
  static base::NoDestructor<URLPattern> geo_pattern(URLPattern::SCHEME_HTTPS,
                                                    kGeoLocationsPattern);
  static base::NoDestructor<URLPattern> safeBrowsing_pattern(
      URLPattern::SCHEME_HTTPS, kSafeBrowsingPrefix);
  static base::NoDestructor<URLPattern> safebrowsingfilecheck_pattern(
      URLPattern::SCHEME_HTTPS, kSafeBrowsingFileCheckPrefix);
  static base::NoDestructor<URLPattern> safebrowsingcrxlist_pattern(
      URLPattern::SCHEME_HTTPS, kSafeBrowsingCrxListPrefix);

  // NavigoPlus: brave's rules that rewrote Google's component/extension
  // download hosts (the CRLSet URLs, *.gvt1.com, dl.google.com) to
  // redirector.brave.com are removed. That proxy refuses this fork (HTTP 403
  // -- verified against a real CRLSet .crx3 URL that Google itself serves with
  // HTTP 200), so every component download failed even after component update
  // checks were moved to Google's server (see GetUpdateURLHost() in
  // app/brave_main_delegate.cc). Downloads now go straight to Google, as in
  // Chrome. The geolocation, Safe Browsing, autofill and favicon redirects
  // below are untouched.
  static base::NoDestructor<URLPattern> autofill_pattern(
      URLPattern::SCHEME_HTTPS, kAutofillPrefix);
  static base::NoDestructor<URLPattern> favicon_pattern(
      URLPattern::SCHEME_HTTPS, "https://t0.gstatic.com/faviconV2*");

  static base::NoDestructor<URLPattern> widevine_gvt1_pattern(
      URLPattern::SCHEME_HTTP | URLPattern::SCHEME_HTTPS, kWidevineGvt1Prefix);
  static base::NoDestructor<URLPattern> widevine_google_dl_pattern(
      URLPattern::SCHEME_HTTP | URLPattern::SCHEME_HTTPS,
      kWidevineGoogleDlPrefix);

  if (widevine_gvt1_pattern->MatchesURL(request_url) ||
      widevine_google_dl_pattern->MatchesURL(request_url)) {
    return;
  }

  if (geo_pattern->MatchesURL(request_url)) {
    *new_url = GURL(BUILDFLAG(GOOGLEAPIS_URL));
    return;
  }

  auto safebrowsing_endpoint = GetSafeBrowsingEndpoint();
  if (!safebrowsing_endpoint.empty() &&
      safeBrowsing_pattern->MatchesHost(request_url)) {
    replacements.SetHostStr(safebrowsing_endpoint);
    *new_url = request_url.ReplaceComponents(replacements);
    return;
  }

  if (!safebrowsing_endpoint.empty() &&
      safebrowsingfilecheck_pattern->MatchesHost(request_url)) {
    replacements.SetHostStr(kBraveSafeBrowsingSslProxy);
    *new_url = request_url.ReplaceComponents(replacements);
    return;
  }

  if (!safebrowsing_endpoint.empty() &&
      safebrowsingcrxlist_pattern->MatchesHost(request_url)) {
    replacements.SetHostStr(kBraveSafeBrowsing2Proxy);
    *new_url = request_url.ReplaceComponents(replacements);
    return;
  }

  if (autofill_pattern->MatchesURL(request_url)) {
    replacements.SetSchemeStr("https");
    replacements.SetHostStr(kBraveStaticProxy);
    *new_url = request_url.ReplaceComponents(replacements);
    return;
  }

  if (favicon_pattern->MatchesURL(request_url)) {
    replacements.SetHostStr("favicons.proxy.brave.com");
    *new_url = request_url.ReplaceComponents(replacements);
    return;
  }
}

}  // namespace brave
