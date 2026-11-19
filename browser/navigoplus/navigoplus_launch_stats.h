// Copyright (c) 2026 Visicom Media Inc. All rights reserved.
//
// NavigoPlus launch statistics (user request 2026-11-11): when the browser
// starts, send one anonymous "browser started" event to VMN's Matomo
// (analytics.vmn.net, site 68): category "NavigoPlus", action
// "browser started", name = the version. No persistent id: each event is its
// own visit with a random visitor id. Sent about 10 s after startup, so it
// never slows startup.
//
// Off switches:
//   - Settings > Privacy > Data collection: "Send anonymous launch statistics"
//     (profile pref kLaunchStatsEnabled, on by default; read from the last-used
//     profile when the event is due).
//   - --navigoplus-no-launch-stats (the regression suite always passes it,
//     except in the test that checks the event).
//   - --navigoplus-matomo-url=<url> sends to another tracker URL (tests).
#ifndef BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_LAUNCH_STATS_H_
#define BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_LAUNCH_STATS_H_

class PrefRegistrySimple;

namespace navigoplus {

inline constexpr char kLaunchStatsEnabled[] = "navigoplus.launch_stats_enabled";
inline constexpr char kNoLaunchStatsSwitch[] = "navigoplus-no-launch-stats";
inline constexpr char kMatomoUrlSwitch[] = "navigoplus-matomo-url";
inline constexpr char kMatomoUrl[] = "https://analytics.vmn.net/matomo.php";
inline constexpr char kMatomoSiteId[] = "68";

// Profile prefs (called from brave::RegisterProfilePrefs).
void RegisterLaunchStatsProfilePrefs(PrefRegistrySimple* registry);

// Called once from ChromeBrowserMainParts::PostBrowserStart.
void ScheduleLaunchStats();

}  // namespace navigoplus

#endif  // BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_LAUNCH_STATS_H_
