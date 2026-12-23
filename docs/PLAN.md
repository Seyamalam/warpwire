# Warpwire execution plan

## Phase 0 — foundation

- [x] choose architecture and module seams;
- [x] initialize repository;
- [x] document speed and dependency rules;
- [ ] publish public GitHub repository;
- [ ] establish Blood workspace verification loop.

## Phase 1 — protocol tracer bullet

- [ ] encode and decode MTP containers;
- [ ] implement operation/response sequencing over a fake link;
- [ ] implement OpenSession, CloseSession, GetDeviceInfo, GetStorageIDs;
- [ ] implement object handle enumeration and compact object metadata;
- [ ] implement GetObject and SendObject streaming shape;
- [ ] benchmark codec allocation behavior.

## Phase 2 — macOS USB transport

- [ ] compile a direct IOKit shim inside the app binary;
- [ ] enumerate MTP-class USB devices;
- [ ] match Android vendor/product devices that do not expose a clean MTP class;
- [ ] claim interface and discover bulk/control/interrupt endpoints;
- [ ] implement synchronous transfer primitives first, then async completion if profitable;
- [ ] implement reset/cancel/disconnect recovery.

## Phase 3 — thin vertical slice

- [ ] detect attached Android device;
- [ ] open MTP session;
- [ ] read device and storage information;
- [ ] list root objects;
- [ ] download one file;
- [ ] upload one file;
- [ ] verify clean reconnect behavior.

## Phase 4 — native interface

- [ ] connection screen with device identity and state;
- [ ] dual-pane or single-pane browser with keyboard-first navigation;
- [ ] transfer queue with live throughput, ETA, pause/cancel;
- [ ] drag/drop import/export;
- [ ] virtualized large-directory browsing;
- [ ] polished empty/error/offline states.

## Phase 5 — speed work

- [ ] hardware throughput baseline by device and cable;
- [ ] transfer buffer sizing experiments;
- [ ] metadata cache and incremental invalidation;
- [ ] parallel browsing while transfer continues, if device behavior permits;
- [ ] allocation profiling in hot paths;
- [ ] startup and first-frame performance pass.

## Non-goals for the first release

- Windows or Linux support;
- wireless transfer;
- cloud sync;
- `adb` dependency;
- support for every conceivable MTP device before the core Android path is excellent.
