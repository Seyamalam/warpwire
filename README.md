# Warpwire

**A wired Android file explorer for macOS built for speed.**

Warpwire is an experimental native Mac app for browsing, pulling, pushing, and organizing files on Android devices over a USB cable. The goal is not another bare MTP wrapper: it is a fast, self-contained transfer engine with a fluid native interface.

## Principles

- **Self-contained runtime** — no `libmtp`, no `libusb`, no Homebrew runtime packages, no shelling out to `adb`, no background service.
- **Own the protocol** — Warpwire implements the MTP initiator protocol itself in Blood.
- **Own the hot path** — transfers use explicit buffers, cancellation, progress accounting, and worker execution designed around the USB transaction shape.
- **Native and smooth** — the interface uses Blood's GPU-native macOS UI rather than a web view.
- **Honest speed** — MTP has device-imposed limits. Warpwire measures real throughput and optimizes what is actually expensive instead of claiming magic.

## Status

Early construction. The native shell opens, scans for an MTP-class USB interface, opens a session, reads device/storage identity and capacity metadata, browses folders, downloads files into `~/Downloads/Warpwire`, and accepts a local path for upload. MTP payloads stream in chunks instead of being buffered whole, transfers report live throughput, and cancellation is cooperative at chunk boundaries. USB scanning and transfers run on a worker task so the UI thread stays responsive, while every operation freshly claims the device so reconnecting and scanning again does not depend on stale USB state. The MTP codec, object metadata parser, transfer-state model, fake-link protocol tests, and direct IOKit USB shim are implemented in this repository.

The current thin-vertical-slice remainder is:

1. validate detection/session/listing against a physical Android phone;
2. validate real download/upload throughput and device quirks;
3. validate cancellation, disconnect, and reconnect behavior on hardware;
4. benchmark allocation behavior and tune transfer chunking.

No Android device is currently connected to this development machine, so hardware validation is pending.

## Architecture

```text
apps/warpwire     native Mac application shell
pkg/core          transfer queue, file model, caching, progress state
pkg/mtp           self-written MTP protocol implementation
pkg/usb           transport interface and fake adapters for tests
pkg/usb_macos     macOS IOKit USB adapter compiled into the app
bench             throughput and latency benchmarks
```

The transport seam is deliberately small: the protocol engine asks a link adapter to perform control, bulk-out, bulk-in, and event reads. The app never sees USB details, and the protocol tests run against deterministic fake adapters.

Read [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for the module design and [`docs/PLAN.md`](docs/PLAN.md) for the execution plan.

## Development

Install Blood 0.0.19 or newer, then:

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood test
blood check
blood lint
```

The project targets macOS on Apple Silicon first. It uses Apple's IOKit through a small native shim compiled directly into the application. That shim is part of this repository; it is not an external runtime dependency.

## Name

A warp wire is the shortest path across a cable: direct, fast, and physical. Warpwire is the opposite of cloud sync — plug in, see everything, move files.

## License

MIT. See [`LICENSE`](LICENSE).
