/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/navigoplus/navigoplus_external_settings.h"

#include <utility>
#include <vector>

#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/file_path_watcher.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/string_util.h"
#include "base/task/bind_post_task.h"
#include "base/task/thread_pool.h"
#include "base/threading/sequence_bound.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "brave/browser/search_engines/search_engine_provider_util.h"
#include "brave/components/search_engines/brave_prepopulated_engines.h"
#include "build/build_config.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/search_engines/template_url_service_factory.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_registry.h"
#include "components/prefs/pref_service.h"
#include "components/search_engines/template_url.h"
#include "components/search_engines/template_url_data_util.h"
#include "components/search_engines/template_url_service.h"
#include "url/url_constants.h"

#if BUILDFLAG(IS_WIN)
#include "base/base_paths_win.h"
#endif

namespace navigoplus {

namespace {

constexpr size_t kMaxFileSize = 64 * 1024;
constexpr size_t kMaxURLLength = 2048;
constexpr size_t kMaxTagLength = 64;
constexpr std::string_view kTypeParam = "type=TAG";
constexpr std::string_view kSearchTermsPlaceholder = "{searchTerms}";
constexpr base::TimeDelta kChangeDelay = base::Milliseconds(500);

// Looks `key` up in `dict`, ignoring spaces around the file's key names.
const base::Value* FindKey(const base::DictValue& dict, std::string_view key) {
  for (const auto [name, value] : dict) {
    if (base::TrimWhitespaceASCII(name, base::TRIM_ALL) == key) {
      return &value;
    }
  }
  return nullptr;
}

bool IsAllowedURL(std::string_view url, bool is_search) {
  if (url.size() > kMaxURLLength) {
    return false;
  }
  std::string probe(url);
  if (is_search) {
    if (url.find(kSearchTermsPlaceholder) == std::string_view::npos) {
      return false;
    }
    base::ReplaceSubstringsAfterOffset(&probe, 0, kSearchTermsPlaceholder,
                                       "q");
  }
  const GURL gurl(probe);
  return gurl.is_valid() && gurl.SchemeIs(url::kHttpsScheme) &&
         gurl.port().empty() && !gurl.has_username() &&
         !gurl.has_password() &&
         (gurl.host() == "navigoplus.com" ||
          gurl.host() == "www.navigoplus.com");
}

bool IsValidTag(std::string_view tag) {
  if (tag.empty() || tag.size() > kMaxTagLength) {
    return false;
  }
  for (char c : tag) {
    if (!base::IsAsciiAlphaNumeric(c) && c != '.' && c != '_' && c != '-') {
      return false;
    }
  }
  return true;
}

// navigoplus.com's search page moved from /nt/ to /search/ in 155.1.97.12, and
// partner files written earlier still hold /nt/ URLs: rewrite the path /nt
// (alone or followed by '/', '?' or '#') to /search/. Owner, 2026-12-02.
std::string UpgradeLegacyPath(std::string url) {
  const std::string lower = base::ToLowerASCII(url);
  for (std::string_view host : {"://navigoplus.com", "://www.navigoplus.com"}) {
    const size_t at = lower.find(host);
    if (at == std::string::npos) {
      continue;
    }
    const size_t path = at + host.size();
    if (lower.compare(path, 3, "/nt") != 0) {
      return url;
    }
    const size_t rest = path + 3;
    if (rest == url.size() || url[rest] == '?' || url[rest] == '#') {
      url.replace(path, 3, "/search/");
    } else if (url[rest] == '/') {
      url.replace(path, 4, "/search/");
    }
    return url;
  }
  return url;
}

// Replaces `url` with the file's `key` when it holds an allowed URL.
void ReadURL(const base::DictValue& dict,
             std::string_view key,
             bool is_search,
             std::string& url) {
  const base::Value* value = FindKey(dict, key);
  if (!value || value->is_none()) {
    return;
  }
  if (!value->is_string() || !IsAllowedURL(value->GetString(), is_search)) {
    LOG(WARNING) << "NavigoPlus external settings: ignoring " << key
                 << " (not an https navigoplus.com URL"
                 << (is_search ? " with {searchTerms}" : "") << ")";
    return;
  }
  url = UpgradeLegacyPath(value->GetString());  // legacy /nt/ -> /search/
}

// The file's tag for `key`, or "" when it is missing, empty or invalid.
std::string ReadTag(const base::DictValue& dict, std::string_view key) {
  const base::Value* value = FindKey(dict, key);
  if (!value || value->is_none() ||
      (value->is_string() && value->GetString().empty())) {
    return std::string();
  }
  if (!value->is_string() || !IsValidTag(value->GetString())) {
    LOG(WARNING) << "NavigoPlus external settings: ignoring " << key
                 << " (1-64 letters, digits, '.', '_' or '-')";
    return std::string();
  }
  return value->GetString();
}

// Blocking. nullopt when the file is missing, unreadable or too large.
std::optional<std::string> ReadSettingsFile(const base::FilePath& path) {
  std::string contents;
  if (path.empty() || !base::ReadFileToStringWithMaxSize(path, &contents,
                                                         kMaxFileSize)) {
    return std::nullopt;
  }
  return contents;
}

// Watches the settings file on a blocking-allowed sequence, and hands its
// contents to `on_read` (posted to the UI thread) after each change settles.
class SettingsFileWatcher {
 public:
  using OnRead = base::RepeatingCallback<void(std::optional<std::string>)>;

  SettingsFileWatcher(base::FilePath path, OnRead on_read)
      : path_(std::move(path)), on_read_(std::move(on_read)) {
    // The watcher also handles a file (or folder) that doesn't exist yet: it
    // watches the nearest existing parent until it appears.
    if (!watcher_.Watch(path_, base::FilePathWatcher::Type::kNonRecursive,
                        base::BindRepeating(&SettingsFileWatcher::OnChanged,
                                            base::Unretained(this)))) {
      LOG(WARNING) << "NavigoPlus external settings: can't watch "
                   << path_.value() << "; changes apply at the next start";
    }
  }

 private:
  void OnChanged(const base::FilePath& path, bool error) {
    // Writers usually produce several notifications per save (or a
    // write-then-rename); read once they stop.
    timer_.Start(FROM_HERE, kChangeDelay,
                 base::BindOnce(&SettingsFileWatcher::Read,
                                base::Unretained(this)));
  }

  void Read() { on_read_.Run(ReadSettingsFile(path_)); }

  const base::FilePath path_;
  const OnRead on_read_;
  base::FilePathWatcher watcher_;
  base::OneShotTimer timer_;
};

struct State {
  ExternalSettings settings = ResolveExternalSettings(std::nullopt);
  base::SequenceBound<SettingsFileWatcher> watcher;
};

State& GetState() {
  static base::NoDestructor<State> state;
  return *state;
}

void SetSettings(ExternalSettings settings) {
  GetState().settings = std::move(settings);
  // Prepopulated engine data (used for the default search engine, private
  // windows, and every re-merge of the built-in engines) picks this up.
  SetNavigoPlusSearchURLOverride(GetState().settings.search_url);
}

// Profiles already loaded when the file changes: replace the homepage and
// startup-page defaults (a value the user set still wins), and the search URL.
void ApplyToProfile(Profile* profile) {
  PrefRegistry* registry = profile->GetPrefs()->DeprecatedGetPrefRegistry();
  const std::string homepage = GetHomepageURL().spec();
  registry->SetDefaultPrefValue(prefs::kHomePage, base::Value(homepage));
  base::ListValue startup_urls;
  startup_urls.Append(homepage);
  registry->SetDefaultPrefValue(prefs::kURLsToRestoreOnStartup,
                                base::Value(std::move(startup_urls)));
  ApplyExternalSearchURL(profile);
}

void OnFileRead(std::optional<std::string> contents) {
  ExternalSettings settings = ResolveExternalSettings(contents);
  if (settings == GetState().settings) {
    return;
  }
  SetSettings(std::move(settings));
  LOG(WARNING) << "NavigoPlus external settings: applied changes";
  if (!g_browser_process || !g_browser_process->profile_manager()) {
    return;
  }
  for (Profile* profile :
       g_browser_process->profile_manager()->GetLoadedProfiles()) {
    ApplyToProfile(profile);
  }
}

}  // namespace

std::string ApplyTypeTag(std::string_view url, std::string_view tag) {
  std::string out(url);
  size_t pos = 0;
  while ((pos = out.find(kTypeParam, pos)) != std::string::npos) {
    const size_t end = pos + kTypeParam.size();
    const bool starts_param = pos > 0 && (out[pos - 1] == '?' ||
                                          out[pos - 1] == '&');
    const bool ends_param =
        end == out.size() || out[end] == '&' || out[end] == '#';
    if (!starts_param || !ends_param) {
      pos = end;
      continue;
    }
    if (!tag.empty()) {
      // Replace "TAG", keep "type=".
      out.replace(end - 3, 3, tag);
      pos = end - 3 + tag.size();
    } else if (end < out.size() && out[end] == '&') {
      // "?type=TAG&p=1" -> "?p=1", "&type=TAG&p=1" -> "&p=1".
      out.erase(pos, kTypeParam.size() + 1);
    } else {
      // "?p=1&type=TAG" -> "?p=1", "/?type=TAG" -> "/".
      out.erase(pos - 1, kTypeParam.size() + 1);
      pos -= 1;
    }
  }
  return out;
}

ExternalSettings ResolveExternalSettings(
    const std::optional<std::string>& file_contents) {
  std::string search_url = kBuiltInSearchURL;
  std::string homepage_url = kBuiltInHomepageURL;
  std::string new_tab_url = kBuiltInNewTabURL;
  // NavigoPlus's own tracking tags unless the partner file gives one
  // (155.1.97.12; before that a missing tag removed the type= parameter).
  std::string search_tag = kDefaultSearchTag;
  std::string homepage_tag = kDefaultHomepageTag;
  std::string new_tab_tag = kDefaultNewTabTag;
  // A missing, empty or invalid tag in the file keeps the default.
  auto read_tag = [](const base::DictValue& dict, std::string_view key,
                     std::string& tag) {
    if (std::string t = ReadTag(dict, key); !t.empty()) {
      tag = std::move(t);
    }
  };

  if (file_contents) {
    std::string_view json = *file_contents;
    // Windows tools (e.g. PowerShell) often write a UTF-8 byte order mark.
    if (json.starts_with("\xEF\xBB\xBF")) {
      json.remove_prefix(3);
    }
    std::optional<base::DictValue> root = base::JSONReader::ReadDict(
        json, base::JSON_ALLOW_TRAILING_COMMAS | base::JSON_ALLOW_COMMENTS);
    const base::Value* version = root ? FindKey(*root, "schemaVersion")
                                      : nullptr;
    if (!root) {
      LOG(WARNING) << "NavigoPlus external settings: "
                   << GetExternalSettingsFilePath().value()
                   << " is not a JSON object; using built-in values";
    } else if (version && version->GetIfInt() != 1) {
      LOG(WARNING) << "NavigoPlus external settings: unsupported "
                      "schemaVersion; using built-in values";
    } else {
      if (const base::Value* search = FindKey(*root, "search");
          search && search->is_dict()) {
        ReadURL(search->GetDict(), "searchUrl", /*is_search=*/true,
                search_url);
        read_tag(search->GetDict(), "default_search_tag_type", search_tag);
      }
      if (const base::Value* traffic = FindKey(*root, "traffic");
          traffic && traffic->is_dict()) {
        const base::DictValue& dict = traffic->GetDict();
        ReadURL(dict, "homepageUrl", /*is_search=*/false, homepage_url);
        read_tag(dict, "homepage_tag_type", homepage_tag);
        ReadURL(dict, "newTabUrl", /*is_search=*/false, new_tab_url);
        // "newtab_tag_type" is the older spelling; the first one wins.
        std::string t = ReadTag(dict, "newtab_search_tag_type");
        if (t.empty()) {
          t = ReadTag(dict, "newtab_tag_type");
        }
        if (!t.empty()) {
          new_tab_tag = std::move(t);
        }
      }
    }
  }

  return {ApplyTypeTag(search_url, search_tag),
          GURL(ApplyTypeTag(homepage_url, homepage_tag)),
          GURL(ApplyTypeTag(new_tab_url, new_tab_tag))};
}

base::FilePath GetExternalSettingsFilePath() {
  const base::CommandLine& command_line =
      *base::CommandLine::ForCurrentProcess();
  if (command_line.HasSwitch(kExternalSettingsFileSwitch)) {
    return command_line.GetSwitchValuePath(kExternalSettingsFileSwitch);
  }
  base::FilePath path;
#if BUILDFLAG(IS_WIN)
  if (base::PathService::Get(base::DIR_LOCAL_APP_DATA, &path)) {
    path = path.Append(FILE_PATH_LITERAL("NavigoPlus"))
               .Append(FILE_PATH_LITERAL("External"))
               .Append(FILE_PATH_LITERAL("navigoplus_external_settings.json"));
  }
#endif
  return path;
}

const ExternalSettings& GetExternalSettings() {
  return GetState().settings;
}

GURL GetHomepageURL() {
  return GetExternalSettings().homepage_url;
}

GURL GetNewTabURL() {
  return GetExternalSettings().new_tab_url;
}

void StartExternalSettings() {
  const base::FilePath path = GetExternalSettingsFilePath();
  SetSettings(ResolveExternalSettings(ReadSettingsFile(path)));
  if (path.empty()) {
    return;
  }
  GetState().watcher = base::SequenceBound<SettingsFileWatcher>(
      base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::SKIP_ON_SHUTDOWN}),
      path, base::BindPostTaskToCurrentDefault(base::BindRepeating(&OnFileRead)));
}

void ApplyExternalSearchURL(Profile* profile) {
  auto* service = TemplateURLServiceFactory::GetForProfile(profile);
  if (!service || !service->loaded()) {
    return;
  }
  const std::string& search_url = GetExternalSettings().search_url;
  std::vector<TemplateURL*> stale;
  for (TemplateURL* turl : service->GetTemplateURLs()) {
    if (turl->prepopulate_id() ==
            TemplateURLPrepopulateData::PREPOPULATED_ENGINE_ID_YAHOO &&
        turl->type() == TemplateURL::NORMAL && turl->url() != search_url) {
      stale.push_back(turl);
    }
  }
  for (TemplateURL* turl : stale) {
    service->ResetTemplateURL(turl, turl->short_name(), turl->keyword(),
                              search_url);
  }
  if (!stale.empty()) {
    // The private window's search engine is a cached copy.
    brave::UpdateDefaultPrivateSearchProviderData(*profile);
  }
}

}  // namespace navigoplus
