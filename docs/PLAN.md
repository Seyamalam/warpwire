# Warpwire execution plan

## Phase 0 — foundation

- [x] choose architecture and module seams;
- [x] initialize repository;
- [x] document speed and dependency rules;
- [x] publish public GitHub repository;
- [x] establish Blood workspace verification loop.

## Phase 1 — protocol tracer bullet

- [x] encode and decode MTP containers;
- [x] implement operation/response sequencing over a fake link;
- [x] implement OpenSession, CloseSession, GetStorageIDs;
- [x] implement GetDeviceInfo decoding;
- [x] implement object handle enumeration and compact object metadata;
- [x] implement GetObject and SendObject streaming shape;
- [ ] benchmark codec allocation behavior.

## Phase 2 — macOS USB transport

- [x] compile a direct IOKit shim inside the app binary;
- [x] enumerate MTP-class USB devices;
- [ ] match Android vendor/product devices that do not expose a clean MTP class;
- [x] claim interface and discover bulk endpoints;
- [ ] discover and use the interrupt/event endpoint;
- [x] implement synchronous transfer primitives first;
- [x] move USB work onto a worker completion model so the UI thread never waits;
- [x] implement cooperative transfer cancellation and fresh-claim reconnect recovery;
- [ ] implement USB reset/stall recovery and hotplug-aware disconnect handling.

## Phase 3 — thin vertical slice

- [x] detect attached Android device class/interface;
- [x] open MTP session;
- [x] read storage identifiers;
- [x] read device identity and storage descriptions;
- [x] list root objects;
- [x] implement one-file download;
- [x] implement one-file upload;
- [ ] verify clean reconnect behavior.

## Phase 4 — native interface

- [x] connection screen with device state;
- [ ] device identity and storage detail screen;
- [ ] dual-pane or single-pane browser with keyboard-first navigation;
- [ ] transfer queue with ETA, pause, and multiple queued items;
- [x] live throughput display and cooperative cancel for the active transfer;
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
