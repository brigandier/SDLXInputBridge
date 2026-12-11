# Contributing

## Fork and pull request

1. Fork the repository and create a branch for one change from the latest
   upstream branch.
2. Reuse the bridge's existing functions and follow the source layout below.
3. Build and test the affected architecture, XInput version, and profile. See the [build guide](docs/build.md) for the available options.
4. Push your branch to your fork and open a pull request against the upstream
   branch. Describe the problem, how to reproduce it, and what you verified.

## Project language

English is the default language for issues, pull requests, code reviews, and
project documentation.

Keep private inventories, session notes, and local test artifacts
outside the public tree.

## Code guidelines

- Keep changes within the [controller scope and architecture policy](docs/architecture.md).
  Audio engine fixes, graphics fixes, and translation features belong in
  separate components. Profiles adapt controller support; they do not provide
  a general game-patching layer. Preserve existing integrations while moving
  legacy non-controller behavior to a validated separate replacement.
  Translation package variants are maintained and compiled separately by the
  responsible specialist, with their own source, recipe, and artifact identity.
- Put shared input, vibration, and shortcuts in the [core](src/core). Reuse the
  current SDL mappings, player slots, and controller helpers. Route new
  behavior through the normal XInput entry points, such as `ReadPad` and
  `VibratePad` in [bridge.c](src/core/bridge.c). Reuse
  [controller_shortcuts.c](src/core/shortcuts/controller_shortcuts.c) for
  shortcut buttons and `BoostControllerRumble` in [rumble.h](src/core/rumble.h)
  for the shared two-motor gain calculation.
- Put game-specific integrations in a folder under [profiles](src/profiles).
  Expose a small interface to the core, register the optional sources in
  [CMake](CMakeLists.txt), declare its architecture, XInput version, and executable name in the
  [profile definitions](src/profiles/profiles.json), and check the running game
  before activating the profile. Compatible profiles share a DLL, so scope
  behavior to the game's process. Register load-time callbacks through the
  [profile loader](src/profiles/profile_loader.c). For code tied to an
  executable layout, verify the supported build before applying it.
- Preserve DLL names, supported architectures, XInput export names and
  ordinals, and the Windows fallback unless the change explicitly affects
  that contract. Keep input and vibration tied to their player slots across
  disconnects and reconnections.
- Keep the PR focused and follow the existing naming and formatting style.
  Use readable names and direct control flow.
- Report automated tests, Steam loading, and gameplay validation separately.
  For hardware tests, include the controller model, connection, Steam Input
  mode, and the game's build when relevant.
- Keep compatibility notes focused on game-specific controller additions.
  Document complex profiles in `docs/profiles/` and link them from the table;
  keep English and Portuguese pages separate. Put fixed lighting defaults and
  shared options in the configuration guide. List implemented features with
  their requirements and beta limits, not proposed features or private test logs.
- Keep controller drivers, adapters, and layout guidance in the separate
  controller compatibility guide. Describe exact models and input modes rather
  than declaring a whole manufacturer or console generation compatible. Layout
  categories guide users; they do not introduce game-profile allowlists.
