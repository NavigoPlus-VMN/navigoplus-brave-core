# NavigoPlus browser source code

NavigoPlus is a web browser by Visicom Media (VMN), based on the open-source projects Brave and
Chromium. This repository holds the source code of the brave-core component of each NavigoPlus
version, as required by the Mozilla Public License 2.0. NavigoPlus is not affiliated with or
endorsed by Brave Software.

## Versions

Each version has a tag that contains exactly the files the version was built from (one commit per
version; the `Source-Tree` line of each commit message repeats its tree hash).

| Version | Tag | Released | Brave base | Chromium |
|---|---|---|---|---|
| 158.1.100.2 | [v158.1.100.2](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v158.1.100.2) | 2026-12-10 | v1.100.62 | 158.0.8127.108 |
| 158.1.100.1 | [v158.1.100.1](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v158.1.100.1) | 2026-12-07 | v1.100.62 | 158.0.8127.108 |
| 158.1.100.0 | [v158.1.100.0](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v158.1.100.0) | 2026-12-06 | v1.100.62 | 158.0.8127.108 |
| 155.1.97.12 | [v155.1.97.12](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.12) | 2026-12-03 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.11 | [v155.1.97.11](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.11) | 2026-11-28 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.10 | [v155.1.97.10](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.10) | 2026-11-26 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.9 | [v155.1.97.9](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.9) | 2026-11-26 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.8 | [v155.1.97.8](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.8) | 2026-11-22 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.7 | [v155.1.97.7](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.7) | 2026-11-20 | v1.97.59 | 155.0.8059.85 |
| 155.1.97.5 | [v155.1.97.5](https://github.com/NavigoPlus-VMN/navigoplus-brave-core/tree/v155.1.97.5) | 2026-11-19 | v1.97.59 | 155.0.8059.85 |

What NavigoPlus changed, compared with Brave:
https://github.com/NavigoPlus-VMN/navigoplus-brave-core/compare/v1.100.62...v158.1.100.2

The branches are `navigoplus-<Chromium major>` (one per Chromium version). This `main` branch only
holds this file and the licence.

## Licence

The files in this repository are under the Mozilla Public License 2.0 ([LICENSE](LICENSE),
https://mozilla.org/MPL/2.0/) unless a file says otherwise. The licences of the third-party
components are listed in the browser at `navigoplus://credits`. The MPL does not grant rights to
the NavigoPlus name or logo.

## Building

1. Follow Brave's build instructions (https://github.com/brave/brave-browser/wiki) for
   brave-browser `v1.100.62`, which uses Chromium 158.0.8127.108.
2. Replace `src/brave` with this repository at the version's tag.
3. Build settings used by NavigoPlus (`out/Release/args.gn`): `enable_updater=true`,
   `chrome_pgo_phase=2`, and placeholder values for `brave_services_key` and `service_key_*`
   (Brave's service keys are not part of NavigoPlus).
4. If Windows Defender quarantines Chromium's updater test data during the sync, remove the
   `third_party/updater/*` test-data entries from Chromium's `DEPS` (they aren't needed to build).

## Contact

Source requests and licence questions: contact@navigoplus.com. This repository publishes released source only;
issues and pull requests are not accepted.
