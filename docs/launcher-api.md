# Launcher controller API

This optional API lets a launcher read controllers through SDL XInput Bridge.
The launcher checks the interface contract instead of requiring one DLL hash.
Replace a DLL only while the launcher and game are closed, using the correct
architecture, XInput version and export mode for the game. A release without
this optional interface cannot provide launcher controller navigation.

The interface is currently built with the x86 XInput 1.3 targets that include
the Sonic 4 launcher integration, starting with release 1.0.2.

## Versioned entry points

Resolve these names with `GetProcAddress`; do not use ordinal fallbacks:

```c
DWORD WINAPI SDLXInputBridgeGetLauncherAbiVersion(void);
DWORD WINAPI SDLXInputBridgeReadController(void);
```

The query returns `0x00010000`: major version 1 in the high word and minor
version 0 in the low word. It does not initialize SDL or access controllers.
Accept major 1 with any minor version. Minor versions preserve both signatures
and the complete report contract below; incompatible changes require another
major version. If a query is present but incompatible, do not try the legacy
reader.

The reader returns a packed unsigned 32-bit report, not a pointer:

| Field | Meaning |
| --- | --- |
| High word | 0: disconnected; 1: Xbox; 2: PlayStation; 3: Nintendo; 4: connected, unknown family |
| Low word | Held XInput button bits; left-stick directions are also mapped to D-pad bits beyond a threshold of 18000 |

It selects the first connected bridge slot. It does not report the last active
controller, raw analog axes, triggers, device identity, timestamps or button
edges. Family classification is best effort through SDL type and vendor
information; a virtual device may hide its physical controller's identity.
The launcher calculates press edges and repetition, requires neutral input
on activation, respects focus and gives manual prompt preferences priority.
Reading can initialize SDL, open devices and set controller lighting. Do not
call the reader merely to check compatibility.

## Legacy compatibility

Existing x86 builds export `DWORD WINAPI Sonic4ReadController(void)` by name.
That historical function has the same V1 report contract and remains available
for existing consumers. `Sonic4PadStreamW` also retains its existing pipe ABI.

When the version query is absent, a launcher may accept the historical named
reader only after checking the DLL's PE32 x86 architecture and version-resource
identity: `ProductName` equals `SDL XInput Bridge` and `CompanyName` equals
`MANAWALUA (MWL)`. Read the version resource's language translations; do not
assume one language table. Ignore the string's terminating NUL, without broad
name normalization. A matching identity is a compatibility convention, not
proof of authenticity or a way to infer arbitrary function signatures.

For either path, require the named function to resolve to an executable section
in the loaded bridge module itself. Reject forwarded functions and missing or
incompatible interfaces with a clear diagnostic. Keep keyboard navigation and
manual preferences usable. Do not relax checks on game executables, prompt
resources or patch inputs when replacing the bridge hash check.

## Lifetime and updates

Use one polling worker (approximately 25 ms). Stop and join it before handing
control to the game or destroying launcher state. Retain the loaded module
until process exit: this API does not provide a backend shutdown or support
hot unloading. Do not terminate the worker forcibly.

Keep hashes for downloads, package verification, backups and test receipts.
They must not become a runtime allowlist of compatible bridge revisions.
The private export ordinals 1001/1002 are reserved for the versioned query and
reader; consumers still resolve by name. Release 1.0.2 places the two historical Sonic 4 entry points at private
ordinals 1003/1004. Named callers retain their existing interface. Earlier QA
builds used 101/102 for these helpers, which overlap with Windows XInput.
