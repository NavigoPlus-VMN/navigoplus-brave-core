// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_news/browser/sync/brave_news_sync_conversions.h"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/json/values_util.h"
#include "base/strings/strcat.h"
#include "base/values.h"
#include "brave/components/brave_news/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "url/gurl.h"

namespace brave_news {

namespace {

constexpr char kChannelKeyPrefix[] = "channel:";
constexpr char kPublisherKeyPrefix[] = "publisher:";
constexpr char kDirectFeedKeyPrefix[] = "direct_feed:";

base::Time TimeFromMicros(int64_t micros) {
  return base::Time::FromDeltaSinceWindowsEpoch(base::Microseconds(micros));
}

int64_t TimeToMicros(base::Time time) {
  return time.ToDeltaSinceWindowsEpoch().InMicroseconds();
}

bool IsTombstone(const base::DictValue& entry) {
  return entry.FindBool(prefs::kBraveNewsKeyDeleted).value_or(false);
}

// Fills in the fields shared by every kind of subscription from the pref
// |entry|.
void SetCommonFields(const base::DictValue& entry,
                     SubscriptionSpecifics& specifics) {
  specifics.set_changed_at_windows_epoch_micros(
      TimeToMicros(base::ValueToTime(entry.Find(prefs::kBraveNewsKeyChangedAt))
                       .value_or(base::Time())));
  if (IsTombstone(entry)) {
    specifics.set_deleted(true);
  }
}

// Returns the pref entry shared by every kind of subscription for |specifics|.
base::DictValue CreateEntry(const SubscriptionSpecifics& specifics) {
  base::DictValue entry;
  entry.Set(prefs::kBraveNewsKeyChangedAt,
            base::TimeToValue(GetSubscriptionChangedAt(specifics)));
  if (specifics.deleted()) {
    entry.Set(prefs::kBraveNewsKeyDeleted, true);
  }
  return entry;
}

std::optional<SubscriptionSpecifics> ChannelFromPrefs(
    const std::string& locale,
    const std::string& channel,
    const base::DictValue& entry) {
  if (!IsTombstone(entry) &&
      !entry.FindBool(prefs::kBraveNewsChannelsKeySubscribed).value_or(false)) {
    return std::nullopt;
  }

  SubscriptionSpecifics specifics;
  SetCommonFields(entry, specifics);
  specifics.mutable_channel()->set_locale(locale);
  specifics.mutable_channel()->set_channel(channel);
  return specifics;
}

std::optional<SubscriptionSpecifics> PublisherFromPrefs(
    const std::string& publisher_id,
    const base::DictValue& entry) {
  SubscriptionSpecifics specifics;
  SetCommonFields(entry, specifics);
  specifics.mutable_publisher()->set_publisher_id(publisher_id);
  if (!specifics.deleted()) {
    auto enabled = entry.FindBool(prefs::kBraveNewsSourcesKeyEnabled);
    if (!enabled) {
      return std::nullopt;
    }
    specifics.mutable_publisher()->set_enabled(*enabled);
  }
  return specifics;
}

std::optional<SubscriptionSpecifics> DirectFeedFromPrefs(
    const std::string& id,
    const base::DictValue& entry) {
  SubscriptionSpecifics specifics;
  SetCommonFields(entry, specifics);
  specifics.mutable_direct_feed()->set_id(id);
  if (specifics.deleted()) {
    // Tombstones only carry the id.
    return specifics;
  }

  const std::string* source =
      entry.FindString(prefs::kBraveNewsDirectFeedsKeySource);
  const std::string* title =
      entry.FindString(prefs::kBraveNewsDirectFeedsKeyTitle);
  if (!source || !title) {
    return std::nullopt;
  }
  specifics.mutable_direct_feed()->set_source_url(GURL(*source).spec());
  specifics.mutable_direct_feed()->set_title(*title);
  return specifics;
}

}  // namespace

bool IsValidSubscription(const SubscriptionSpecifics& specifics) {
  switch (specifics.subscription_case()) {
    case SubscriptionSpecifics::kChannel:
      return !specifics.channel().locale().empty() &&
             !specifics.channel().channel().empty();
    case SubscriptionSpecifics::kPublisher:
      return !specifics.publisher().publisher_id().empty() &&
             (specifics.deleted() || specifics.publisher().has_enabled());
    case SubscriptionSpecifics::kDirectFeed: {
      const auto& direct_feed = specifics.direct_feed();
      if (direct_feed.id().empty()) {
        return false;
      }
      if (specifics.deleted()) {
        // Tombstones must not carry the feed's URL.
        return !direct_feed.has_source_url() && !direct_feed.has_title();
      }
      GURL url(direct_feed.source_url());
      return url.is_valid() && url.SchemeIsHTTPOrHTTPS();
    }
    case SubscriptionSpecifics::SUBSCRIPTION_NOT_SET:
      return false;
  }
  return false;
}

std::string GetSubscriptionStorageKey(const SubscriptionSpecifics& specifics) {
  switch (specifics.subscription_case()) {
    case SubscriptionSpecifics::kChannel:
      // Locales never contain a ':', so this is unambiguous.
      return base::StrCat({kChannelKeyPrefix, specifics.channel().locale(), ":",
                           specifics.channel().channel()});
    case SubscriptionSpecifics::kPublisher:
      return base::StrCat(
          {kPublisherKeyPrefix, specifics.publisher().publisher_id()});
    case SubscriptionSpecifics::kDirectFeed:
      return base::StrCat({kDirectFeedKeyPrefix, specifics.direct_feed().id()});
    case SubscriptionSpecifics::SUBSCRIPTION_NOT_SET:
      break;
  }
  return std::string();
}

base::Time GetSubscriptionChangedAt(const SubscriptionSpecifics& specifics) {
  return TimeFromMicros(specifics.changed_at_windows_epoch_micros());
}

bool AreSubscriptionsEqual(const SubscriptionSpecifics& a,
                           const SubscriptionSpecifics& b) {
  return a.SerializeAsString() == b.SerializeAsString();
}

SubscriptionMap ReadSubscriptionsFromPrefs(const PrefService& prefs) {
  SubscriptionMap result;
  auto add = [&result](std::optional<SubscriptionSpecifics> specifics) {
    if (specifics && IsValidSubscription(*specifics)) {
      std::string key = GetSubscriptionStorageKey(*specifics);
      result.insert_or_assign(std::move(key), std::move(*specifics));
    }
  };

  for (const auto [locale, channels] :
       prefs.GetDict(prefs::kBraveNewsChannels)) {
    if (const auto* channels_dict = channels.GetIfDict()) {
      for (const auto [channel, entry] : *channels_dict) {
        if (const auto* entry_dict = entry.GetIfDict()) {
          add(ChannelFromPrefs(locale, channel, *entry_dict));
        }
      }
    }
  }

  for (const auto [publisher_id, entry] :
       prefs.GetDict(prefs::kBraveNewsSources)) {
    if (const auto* entry_dict = entry.GetIfDict()) {
      add(PublisherFromPrefs(publisher_id, *entry_dict));
    }
  }

  for (const auto [id, entry] : prefs.GetDict(prefs::kBraveNewsDirectFeeds)) {
    if (const auto* entry_dict = entry.GetIfDict()) {
      add(DirectFeedFromPrefs(id, *entry_dict));
    }
  }

  return result;
}

void WriteSubscriptionToPrefs(PrefService& prefs,
                              const SubscriptionSpecifics& specifics) {
  CHECK(IsValidSubscription(specifics));
  base::DictValue entry = CreateEntry(specifics);

  switch (specifics.subscription_case()) {
    case SubscriptionSpecifics::kChannel: {
      if (!specifics.deleted()) {
        entry.Set(prefs::kBraveNewsChannelsKeySubscribed, true);
      }
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsChannels);
      update->EnsureDict(specifics.channel().locale())
          ->Set(specifics.channel().channel(), std::move(entry));
      break;
    }
    case SubscriptionSpecifics::kPublisher: {
      if (!specifics.deleted()) {
        entry.Set(prefs::kBraveNewsSourcesKeyEnabled,
                  specifics.publisher().enabled());
      }
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsSources);
      update->Set(specifics.publisher().publisher_id(), std::move(entry));
      break;
    }
    case SubscriptionSpecifics::kDirectFeed: {
      if (!specifics.deleted()) {
        GURL url(specifics.direct_feed().source_url());
        const std::string& title = specifics.direct_feed().title();
        entry.Set(prefs::kBraveNewsDirectFeedsKeySource, url.spec());
        entry.Set(prefs::kBraveNewsDirectFeedsKeyTitle,
                  title.empty() ? url.spec() : title);
      }
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsDirectFeeds);
      update->Set(specifics.direct_feed().id(), std::move(entry));
      break;
    }
    case SubscriptionSpecifics::SUBSCRIPTION_NOT_SET:
      NOTREACHED();
  }
}

void RemoveSubscriptionFromPrefs(PrefService& prefs,
                                 const SubscriptionSpecifics& specifics) {
  switch (specifics.subscription_case()) {
    case SubscriptionSpecifics::kChannel: {
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsChannels);
      if (auto* channels = update->FindDict(specifics.channel().locale())) {
        channels->Remove(specifics.channel().channel());
      }
      break;
    }
    case SubscriptionSpecifics::kPublisher: {
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsSources);
      update->Remove(specifics.publisher().publisher_id());
      break;
    }
    case SubscriptionSpecifics::kDirectFeed: {
      ScopedDictPrefUpdate update(&prefs, prefs::kBraveNewsDirectFeeds);
      update->Remove(specifics.direct_feed().id());
      break;
    }
    case SubscriptionSpecifics::SUBSCRIPTION_NOT_SET:
      break;
  }
}

void DeduplicateDirectFeeds(PrefService& prefs) {
  const SubscriptionMap subscriptions = ReadSubscriptionsFromPrefs(prefs);
  std::map<GURL, std::vector<const SubscriptionSpecifics*>> feeds_by_url;
  for (const auto& [key, specifics] : subscriptions) {
    if (specifics.has_direct_feed() && !specifics.deleted()) {
      feeds_by_url[GURL(specifics.direct_feed().source_url())].push_back(
          &specifics);
    }
  }

  for (const auto& [url, feeds] : feeds_by_url) {
    if (feeds.size() < 2) {
      continue;
    }
    const SubscriptionSpecifics* winner = *std::ranges::min_element(
        feeds, {}, [](const auto* feed) { return feed->direct_feed().id(); });
    const SubscriptionSpecifics* newest = *std::ranges::max_element(
        feeds, {},
        [](const auto* feed) { return GetSubscriptionChangedAt(*feed); });

    for (const auto* feed : feeds) {
      if (feed != winner) {
        RemoveSubscriptionFromPrefs(prefs, *feed);
      }
    }
    if (GetSubscriptionChangedAt(*newest) > GetSubscriptionChangedAt(*winner)) {
      SubscriptionSpecifics merged = *newest;
      merged.mutable_direct_feed()->set_id(winner->direct_feed().id());
      WriteSubscriptionToPrefs(prefs, merged);
    }
  }
}

}  // namespace brave_news
