# Warpwire architecture

Warpwire is designed as deep modules behind small seams. The point is leverage: the app drives a few high-level operations while protocol, transport, cancellation, recovery, and measurement complexity stays inside the modules that own it.

## Module map

| Module | Interface | Implementation hidden behind it |
|---|---|---|
| `warpwire` app shell | open window, browse, start/cancel transfer | view state, rendering, input, progress projection |
| `warpwire.core` | connect, list, pull, push, cancel | transfer queue, cache policy, progress accounting, retry classification |
| `warpwire.mtp` | session operations over a link | MTP transaction layout, datasets, object handles, response decoding, Android quirks |
| `warpwire.usb` | link adapter seam | control/bulk/event transfer contract, fake adapters, test harness |
| `warpwire.usb.macos` | device discovery and link construction | IOKit matching, interface claiming, endpoint discovery, pipe reset, asynchronous completion |

## Speed rules

1. The UI thread never performs USB or file I/O.
2. Directory views are virtualized; rendering cost follows visible rows, not object count.
3. Metadata and payload paths are separate: browsing uses compact object records, transfers stream bytes.
4. Progress is byte-accurate when the device reports size and operation-accurate otherwise.
5. Cancellation is a first-class operation, not a dropped callback.
6. Benchmarks compare against saved baselines before optimizing.

## Dependency rules

The runtime application may link Apple system frameworks. It must not require third-party runtime libraries, package-manager installs, helper processes, network services, or kernel extensions. MTP and USB transport logic live in this repository.

Blood first-party UI packages are compile-time source packages from the language toolchain. They are acceptable because the product is explicitly built in Blood; third-party native transfer dependencies are not.

## Main seams under test

- MTP wire codec: catches malformed transaction encoding/decoding; misses device behavior.
- MTP session over a fake link: catches operation sequencing and response handling without USB hardware.
- USB macOS adapter compile/link checks: catches broken native integration; misses physical-device behavior until hardware is attached.
- Core queue state transitions: catches progress/cancellation regressions; misses actual USB throughput.
- UI headless frame tests where practical: catches interaction state regressions; misses visual polish, which needs screenshots/manual review.

## Hardware validation gate

A vertical slice is not hardware-complete until a physical Android device in File Transfer / MTP mode completes:

- device detection;
- session open and close;
- storage discovery;
- root listing;
- one small download;
- one small upload;
- clean disconnect and reconnect.

