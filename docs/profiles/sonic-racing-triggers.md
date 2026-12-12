# Sonic racing trigger feedback (development)

This branch develops shared trigger feedback for Sonic & SEGA All-Stars Racing
(2010) and Sonic & All-Stars Racing Transformed. It is not part of the released
bridge and does not yet enable automatic trigger feedback in either game.

## Controller behavior

The candidate maps trigger pressure to light feedback on both sides. RT is
engine-oriented; LT is drift-oriented and intentionally uses the same effect
for braking and reversing. It does not infer engine RPM, a confirmed drift or
turbo charge from a button press.

Supported output paths are SDL trigger motors when advertised by the backend
and device-specific adaptive vibration on direct DualSense/Edge connections.
The adaptive path sends one pulsing effect per trigger, not two competing
resistance and vibration modes. Virtual Steam identities are not sufficient
to establish direct hardware output. Controllers without a qualified trigger
path keep their existing input and main rumble behavior.

The shared implementation lives in `src/core/feedback/`. Input normalization,
LT/RT remapping, intensity configuration, per-device ownership, reconnect
tokens, output bounds and release commands belong there. Executable-specific
race/pause detection and local-player association belong in game profiles.
No audio, graphics or translation behavior is added.

## Activation requirements

Automatic output remains unconnected until both a guarded game-state provider
and an independent feedback lifecycle are validated. Unknown state, menus,
loading, pause, results, loss of focus and disconnected players must release
the effects. A polling-only callback is insufficient: DualSense effects can
persist if the game stops polling input. A serialized bounded update loop,
orderly shutdown and failed-release handling are integration requirements.

Transformed has candidate per-racer and timer fields under investigation;
they are not a supported offset contract. The 2010 game also requires a
verified provider. Neither title is marked gameplay-complete on this branch.

## Build and configuration

`XINPUT_BRIDGE_ARCADE_TRIGGERS=ON` compiles the experimental shared components;
it does not connect them to the running game's input or start a feedback thread.
The option defaults to OFF. Do not treat compiling it as activating a profile.

The candidate settings reader accepts `TriggerFeedback=auto|on|off`,
`LeftTriggerPercent` and `RightTriggerPercent` in the existing general/family/
model and profile/family/model precedence order. These keys do not yet alter
the installed bridge's behavior. `on` must never bypass qualified game context.
Experimental intensity is limited to 0–25%; zero mutes that logical trigger.
Numeric defaults are test candidates, not a physical force or comfort guarantee.

Source compilation, automated tests, actual SDL output, Steam loading and
gameplay validation must be reported separately before enabling the profiles.
