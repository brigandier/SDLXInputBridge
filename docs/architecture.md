# Architecture and scope

SDL XInput Bridge connects a game's XInput interface to SDL controller support.
Its core and profiles serve that purpose.

Controller scope includes every generation of PlayStation, Nintendo, and Xbox,
including older controllers through compatible adapters and modern reissues.
Evaluate support by device, connection, driver, and available SDL inputs, rather
than treating a console generation as a guarantee of compatibility. Preserve
useful support for simpler layouts without promising inputs or feedback that
the hardware does not provide.

## Core and profiles

The core owns shared input mapping, player slots, reconnection, vibration,
controller lighting, configuration, and controller shortcuts such as screenshots
and the Steam overlay. Fixes needed to preserve correct controller polling and
shutdown also belong here, including preserving the game's message queue.

Profiles adapt controller behavior to a game's supported input paths, controller
icons, or contextual feedback. Share reusable solutions through the core or a
shared controller module. Keep executable-specific detection and integration in
the profile, guarded by the supported build and expected data.

## Separate game fixes

Game audio engine fixes, graphics fixes, and translation loading or text patches
belong in separate components. Do not add them to the bridge core or profiles,
or bundle private combined builds into public bridge releases. Sharing an XInput
DLL filename does not make those features part of controller support.

A separate loader or proxy may call the bridge through an explicit, compatible
interface. Each component must retain its own source, artifact, and validation.
Forward only functions whose signatures and export contracts match; private
launcher exports must not be treated as Windows XInput functions merely because
their ordinal numbers overlap.

## Translation package variants

Game-specific packs and a distribution workflow for translation variants are
future work, not part of the standard release offering. Existing private
integrations remain subject to the preservation and migration policy below.

A translation package may need a modified bridge variant when a separate
component cannot meet its loading requirements. Keep that variant specific to
the package, outside the standard bridge build and public bridge releases.
Translation behavior must not become a default core or profile feature.

The responsible specialist maintains its source, patch or revision, build
recipe, dependency versions, and artifact hashes, and compiles the package
variant. Identify the package variant separately from the standard bridge so
its version does not imply compatibility with other installations. Coordinate
installation with the translation package maintainer and validate both
controller support and translation loading before replacing a working build.
Preserve the applicable licenses and source distribution requirements.

## Preserve existing integrations

This policy does not remove existing functionality or change installed files.
Existing non-controller hooks must be separated through a planned migration:

1. Identify their current behavior, configuration, exports, and dependencies.
2. Prepare the separate replacement and a verified recovery path.
3. Validate controller behavior and the external feature independently, then
   validate their coexistence using the affected architecture and XInput ABI.
4. Coordinate the integration before retiring the old path. Preserve user
   settings and keep an already working setup available until the replacement
   is verified.

Do not expand legacy non-controller hooks while that migration is pending.
Report source changes, builds, automated tests, process loading, physical
controller tests, and gameplay results separately.
