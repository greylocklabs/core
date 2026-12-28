# Changelog

What changed in each release of core, for the people working on the apps that use it. Notes collect under Unreleased,
and `scripts/release.sh` dates them.

## 0.16.5 - 2026-12-27

### Fixed

- `greylock_qml_bytecode_only()` also keeps a module off Qt's private API with Qt 6.12, whose qmlcachegen writes code
  that checks even bytecode through it unless told not to.

## 0.16.4 - 2026-12-25

### Added

- `cmake/GreylockQml.cmake`: `greylock_qml_bytecode_only()` compiles a QML module to bytecode alone, and
  `greylock_no_private_qt_api()` adds a test that fails while an executable uses Qt's private API. The C++ that
  qmlcachegen writes otherwise calls that API, which ties a package to the one Qt minor version it was built
  against, so a distribution's Qt update leaves it unable to install or run.

### Changed

- `Greylock.Ui` is compiled to bytecode alone, so it no longer ties the apps to one Qt minor version.

## 0.16.3 - 2026-12-20

### Fixed

- `.qmlls.ini`, which Qt writes into core's folder when an app's build makes its QML language server settings, is
  ignored, so the app no longer sees core as holding untracked content.

## 0.16.2 - 2026-12-20

### Fixed

- toml++ is found for the whole build, so an app's test programs that link `greylock_uiplugin` no longer make Qt
  warn, once for each, that `tomlplusplus::tomlplusplus` does not exist in their folder.

## 0.16.1 - 2026-12-18

### Fixed

- `tooling/commitlint.mjs` lets Dependabot's commits have headers longer than 72 characters, as it already let their
  bodies' lines run long, since it names a group's updates at length.

## 0.16.0 - 2026-12-18

### Added

- `greylock::MonthModel` is the month as whole weeks that both apps kept as their own, and `Greylock.Ui` offers it as
  `MonthModel` with a `DatePicker` that picks a day from it. The app can give the picker the day weeks start on,
  today as it counts it, and `dayNamed` to read a day typed in words.
- `KeyEngine` turns vi mode's keys into actions, as both apps' routers did: single keys, runs of them such as `gg`,
  and the leader key with its timeout, leaving text fields and popups their keys. An app's `KeyRouter` derives from it
  and lists its actions, and `WhichKey` shows the keys that can follow the leader.

## 0.15.0 - 2026-12-18

### Added

- `Greylock.Ui` has the `Themes` singleton, the theme choices each app kept as its own: built-in and user themes,
  customizing, import and export, and a theme just for one run. An app gives it a read and a write for its settings
  with `setStore()`. `ThemeEditor` edits the user's theme with it, and `UpdateDialog` says a newer release is out,
  given the app's name, versions, notes page and upgrade command.
- `ThemeLoader::defaultId()` names the built-in default theme.

## 0.14.0 - 2026-12-18

### Added

- `Greylock.Ui` has the rest of the components the apps drew nearly alike: `CloseButton`, `DangerButton`, `Dropdown`,
  `Logo`, `MenuCard`, `MenuEntry`, `PickerButton`, `PillButton`, `Scrim`, `StickerButton` and `SuggestionPopup`. `Logo`
  takes the app's face as `image`, and `SuggestionPopup` puts an icon before each suggestion that its `iconFor` names.

## 0.13.0 - 2026-12-18

### Added

- `greylock::ui` holds a `Greylock.Ui` QML module. Its `Theme` singleton is the theme the apps each kept as their own:
  it loads a theme by id or path, reloads an edited file, bundles Nunito and Fraunces, and has the colors, shapes, type,
  motion, spacing, text sizes and metrics Jot and Callie share, with `buttonEdge` and `badgeSize`. Beside it are the
  components both apps drew alike: `Badge`, `CheckBox`, `Field`, `FormRow`, `Glyph`, `IconButton`, `KeyCap`,
  `LazyPopup`, `ResizeFrame`, `SoftShadow`, `SwitcherRow`, `Tip`, `Toggle` and `WindowControls`. An app lists
  `Greylock.Ui` under its module's `IMPORTS`, links `greylock_uiplugin`, and moves its own values into an `AppTheme`.
- `greylock_add_translations()` reads `greylock::ui`'s strings into the app's translations as well as core's.

## 0.12.5 - 2026-12-11

### Added

- `tooling/arch-package.sh` builds an app's Arch package, or its Manjaro one, from its release tarball, as both apps'
  release workflows did on their own, and `tooling/arch-missing.sh` opens an issue naming the package a release went
  out without, with a link to the failed build.

## 0.12.4 - 2026-12-01

### Added

- An app's `upgrade` command updates it on Manjaro too, with the release's `<app>-manjaro-*.pkg.tar.zst`, built against
  Manjaro's libraries, which lag Arch's. Arch's package is never taken there.

## 0.12.3 - 2026-12-01

### Fixed

- An app's `upgrade` command updates it on Arch, and on systems kept as current as Arch whose os-release names it in
  `ID_LIKE`, as CachyOS and EndeavourOS do, with pacman and the release's `.pkg.tar.zst`. It used to say Arch was not
  one the app ships packages for. Manjaro, which holds Arch's packages back, is still refused, as the install script
  refuses it.

## 0.12.2 - 2026-11-29

### Changed

- The Android UI library compiles against Android API 37.1, which Compose 1.13 needs. An app taking this core
  compiles against 37.1 too, as Compose's AAR metadata check asks every module to.

## 0.12.1 - 2026-11-29

### Added

- An app's Arch PKGBUILD, at `packaging/arch/<app>/PKGBUILD`, is part of its version: `release.sh` sets its
  `pkgver` and starts `pkgrel` at 1, and `check-version.sh` checks it agrees with the rest.

### Changed

- `check-version.sh` fails an app whose PKGBUILD names another version than its release, so `make check`
  and `release.sh` stop there. Before taking this core, an app with a PKGBUILD sets its `pkgver` to its
  current version.

### Fixed

- The tray menu works under waybar, whose menus send clicks as `EventGroup`: `TrayMenu` serves it and
  `AboutToShowGroup`.

## 0.12.0 - 2026-11-14

### Added

- `greylock::cli` holds the command-line helpers both apps carried: `Paint` and `Palette` for colored
  output, `UpdateHint` for the line about a newer release, and `Upgrade` for `upgrade` and `downgrade`.
  Their messages name the app from `greylock::identity`, which gains `command()` and `name()`, and
  `Upgrade::setInstallCommand()` gives the installer line. `Upgrade` sends a Flatpak to Flathub to update.
- The tests' `FakeHttpServer` is the apps' fuller one, with per-request handlers.
- `greylock::logfile` keeps an app's log in `$XDG_STATE_HOME/<app>/logs` as well as the terminal, and
  `setDebug()` turns on the debug messages of the categories named after the app's command.
- `greylock::problemreport` sends a "Report a problem" to the shared report service, or opens it as an issue,
  in the app's repository; `greylock::issues` fits a report into a new GitHub issue's address. The service
  can be overridden with `<ENV>_REPORT_SERVICE`, for tests.
- `greylock::ui`, a library apart from `greylock::core` for apps drawn in Qt Quick, built where Qt Quick is
  installed, starts with `greylock::LiveQml`: an app's QML served from its source folder and reloaded on
  every save, for a development build.

## 0.11.1 - 2026-11-12

### Fixed

- The `translations_current` test skips where lupdate cannot read QML, as in the KDE Flatpak SDK,
  rather than failing, and shows how a stale file differs where `diff` is installed.

## 0.11.0 - 2026-11-12

### Added

- `greylock_add_translations()` and `greylock::installTranslations()` keep an app's strings, core's own
  among them, in `translations/<app>_<language>.ts`, compiled in and installed at startup, with a
  `translations_current` test for stale files and a `make translations` target. An app that has its own
  `qt_add_translations` call and installer switches to these; until it does, core's strings stay out of its
  files.

### Fixed

- `format.sh check` fails on a QML file whose JavaScript qmlformat cannot lay out, which `fix` used
  to mangle without a word, and `fix` leaves such a file alone. An app whose check now fails names
  the file; rewrite the JavaScript it points at, such as an arrow function returning an object
  literal inside a chained call, as a plain loop.

## 0.10.3 - 2026-11-06

### Changed

- The Compose library builds with the Android Gradle plugin 9.5.0, which an app that includes it
  needs too, and asks for androidx Lifecycle 2.11.0, as the plugin's lint cannot run the checks the
  Compose BOM's Lifecycle brings.

## 0.10.2 - 2026-11-01

### Fixed

- The Compose library builds where the Java running Gradle has no compiler, as with many Linux
  distributions' Java packages: it asks for JDK 21, which Gradle downloads when it is not installed.

## 0.10.1 - 2026-11-01

### Changed

- The Compose library builds with the Android Gradle plugin 9.4.1 and Compose BOM 2026.09.00. An app
  that includes it needs the same plugin version, or Gradle cannot resolve `org.greylocklabs:ui`.

## 0.10.0 - 2026-10-27

### Added

- The desktop session pieces Callie had, for any app that keeps running in the background: a tray
  entry whose menu the app gives, desktop notifications, one copy per session, and starting at
  login, also in a Flatpak. Core now needs Qt D-Bus.

## 0.9.1 - 2026-10-27

### Changed

- An app's release tarball leaves out `android/`, which only the Android apps build, from their core submodule.

## 0.9.0 - 2026-10-27

### Added

- `android/`, the Compose library the Android apps share, as `org.greylocklabs:ui`: every built-in theme as Kotlin,
  generated from `themes/`, `GreylockTheme`, and the shared components, moved from Woodshed. An app includes it with
  `includeBuild("core/android")`.
- `fonts/`, with Nunito and Fraunces and their licenses.

### Changed

- Callie Light's pink is deeper, with near-white text on it, so text on the accent is readable at any size.

## 0.8.1 - 2026-10-27

### Changed

- `common.mk` builds and tests with half the cores at the lowest CPU and disk priority, so the desktop stays usable
  during `make check` and `make release`. `JOBS=n` sets the number of jobs.

## 0.8.0 - 2026-10-27

### Added

- `greylock::desktop::useDesktopFileDialogs()`, for an app to call before it makes its application:
  file and folder dialogs come from the desktop's file chooser portal, as KDE's or GNOME's own
  dialog with their places and bookmarks, rather than Qt's. A platform theme the user set, or a
  Flatpak, is left as it is.

## 0.7.0 - 2026-10-26

### Added

- `tooling/release.sh` and `check-version.sh` release Android apps too, which keep their version in `VERSION`, kept
  within Play's version code. `RELEASE_SCOPE` gives the release commit a scope, for an app whose commits need one.
- `tooling/release.mk`, the `release` and `release-dry` targets, which `common.mk` includes and an app without it can
  include alone.

### Changed

- A release whose push is refused undoes its commit and tag, so it can be run again, and leaves any notes written up
  during it under `## Unreleased`.

## 0.6.0 - 2026-10-25

### Added

- Release checks from Callie and Jot: `greylock::ReleaseNotes`, `greylock::releases`, `greylock::PackageSystem` and
  `greylock::UpdateCheck`. They read the changelog at `:/<dir>/CHANGELOG.md`, log as `<dir>.update`, and honor
  `<env>_NO_UPDATE_CHECK`.
- `GREYLOCK_APP_REPO`, which an app now has to set, and `GREYLOCK_APP_UBUNTU_DEBS`, for an app that builds debs for
  Ubuntu apart from Debian's.

### Changed

- `greylock::core` links Qt Network.

## 0.5.0 - 2026-10-20

### Added

- `greylock::App`, the app core is built for, from `GREYLOCK_APP_ID`, `_NAME`, `_DIR`, `_ENV` and `_DEVEL`, which an
  app sets before `add_subdirectory(core)`. Core on its own is built for a made-up Demo app.
- `greylock::identity`, from Callie and Jot, which gives a development build its own id, folders and name, and tells
  when the app runs in a Flatpak (`<env>_FLATPAK` overrides it).
- `greylock::ThemeLibrary`, the user's own theme files, from Callie and Jot.

## 0.4.0 - 2026-10-20

### Added

- `greylock::core`, a static Qt 6 library an app adds with `add_subdirectory(core)` and links. It holds the theme
  engine from Callie and Jot, as `greylock::color`, `greylock::base16`, `greylock::ThemeSpec` and
  `greylock::ThemeLoader`, and compiles the built-in themes in at `:/greylock/themes/`.

### Changed

- `tooling/format.sh` works in a repository with C++ and no QML, or the other way round.

## 0.3.0 - 2026-10-20

### Added

- `tooling/common.mk`, the everyday make targets every app shares, which an app's `Makefile` includes after setting
  its own values. It adds a `logs` target that follows the app's log files. The app provides the `dev` and `ci`
  CMake presets, the `format:md` and `format:md:check` npm scripts, and a CLI with `logs --follow`, as the top of
  `common.mk` lists.

## 0.2.0 - 2026-10-19

### Added

- The built-in themes, in `themes/`, from Callie and Jot.
- `tooling/source-tarball.sh`, which writes an app's release tarball with core's themes included at `core/`.

## 0.1.0 - 2026-10-19

### Added

- The release, version check and release notes scripts, `format.sh`, the commit rules and hook, and the format and
  lint configs, from Callie and Jot. The scripts run from the app's root and read the maintainer from
  `packaging/debian/control`.
