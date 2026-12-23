This is a Blood workspace (`workspace.blood` lists member packages).
Run `blood guide` for syntax/laws, `blood guide std` for typed stdlib signatures, and `blood guide list` for all topics.
Run `blood check` and `blood test` after edits (both auto-sync disk). Run `blood lint` and a relevant `blood build` before finishing a feature.

Warpwire product rules:
- Runtime binary must stay self-contained: no libmtp, libusb, Homebrew, shell-out helpers, or network services.
- Apple system frameworks are allowed; everything protocol-level is implemented in this repository.
- Speed is a product requirement: never block the UI thread on USB or file I/O; use large transfers, caching, virtual lists, and explicit cancellation.
- Keep the module seams documented in `docs/ARCHITECTURE.md` honest.
