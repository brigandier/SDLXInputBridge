# A Way Out (Steam)

[Brazilian Portuguese](a-way-out.pt-BR.md) · [Compatibility list](../game-compatibility.md)

## Requirements

Steam build **13095794**, `AWayOut.exe`, Windows x64, XInput 1.3,
**ordinal-only** DLL with the `a-way-out` profile included.
The integration checks the executable layout before activating.

## Controller features

| Area | Behavior added by the profile |
| --- | --- |
| Gameplay prompts | Uses the game's PlayStation symbols for controllers identified as PlayStation by SDL. |
| Controls screen | Selects the game's PlayStation controller diagram and corresponding button symbols. |
| Shared menus and confirmation dialogs | Follow the family of bridge slot one. A PlayStation primary pad keeps PlayStation prompts; an Xbox primary pad uses Xbox prompts. |
| Local co-op | Resolves prompts and player-card diagrams for each player's controller, allowing PlayStation and Xbox artwork together. |

PS3, PS4 and PS5 controller families use the game's existing PS4 artwork.
The profile selects built-in game resources and needs no separate texture pack.

## Setup and player order

Install the matching DLL as described in the [README](../../README.md#get-started).
No profile-specific INI option is required. Shared menus follow the bridge's
first slot, not whichever controller most recently pressed a button. Player
slots follow the bridge's connection and discovery order; pressing Guide does
not change that order. In co-op, each player's assigned controller determines
that player's prompts.

If SDL can see only a virtual Xbox device, the profile may lack the physical
PlayStation identity needed to select those symbols. Controller detection and
slot assignment must remain available through the active input route.

For source builds, use `.\Build.ps1 -Profile a-way-out`. See the
[build guide](../build.md) and [shared settings](../configuration.md).
