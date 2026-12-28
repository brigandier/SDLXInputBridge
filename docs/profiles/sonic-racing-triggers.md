# Sonic racing trigger feedback (development)

These shared components support experimental Sonic racing trigger integrations.
They are available in development source. The public 1.0.2 binaries predate them.
The [All-Stars 2010 beta profile](sonic-all-stars-racing.md) connects qualified
game state and event cues. Transformed contextual trigger activation remains
under investigation.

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

Automatic trigger output requires a guarded game-state provider and an
independent feedback lifecycle. Unknown state, menus, loading, pause, results,
loss of focus and disconnected players release the effects. The All-Stars 2010
source profile supplies its timer and game-state checks; broader gameplay
coverage remains beta.

Transformed has candidate per-racer and timer fields under investigation.
Its contextual trigger activation requires a validated provider.

## Build and configuration

`XINPUT_BRIDGE_ARCADE_TRIGGERS=ON` compiles the experimental shared components;
it does not connect them to the running game's input or start a feedback thread.
The option defaults to OFF. Do not treat compiling it as activating a profile.

The candidate settings reader accepts `TriggerFeedback=auto|on|off`,
`LeftTriggerPercent` and `RightTriggerPercent` in the existing general/family/
model and profile/family/model precedence order. A context-enabled profile is
required to apply them. `on` still requires qualified game context.
Experimental intensity is limited to 0–25%; zero mutes that logical trigger.
Numeric defaults are test candidates, not a physical force or comfort guarantee.

Source compilation, automated tests, actual SDL output, Steam loading and
gameplay validation must be reported separately before enabling the profiles.
