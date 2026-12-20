# Guest Runtime Control Contract

## Purpose

This document defines the first host-to-guest boundary for Wizky. It is a contract for a future backend, not a claim that an Android guest currently exists.

## Current implementation

The code currently contains:
- `IGuestRuntimeBackend`: a narrow C++ interface for querying, starting, stopping, installing, and launching.
- `UnavailableGuestRuntimeBackend`: a fail-closed implementation used until a real isolated guest backend is selected.
- `wizky --runtime-info` and `wizky --runtime-info --json`: report backend state without attempting execution.

The unavailable backend always rejects start/stop/install/launch with an explicit error. It never reports fake success and never executes APK content.

## Required future transport

A real backend must communicate across a process or VM boundary. Do not load guest runtime libraries or APK native code into the Wizky inspector process.

Proposed logical operations:
- `query_status`: backend identity, guest state, image identity and health.
- `start_guest`: start a verified guest image with a restricted configuration.
- `stop_guest`: request graceful shutdown, then enforce a bounded timeout.
- `install_apk`: transfer an APK into guest staging, verify its digest, then invoke guest package management.
- `launch_app`: accept a validated package identifier and return a guest process/session identifier.
- `collect_logs`: return bounded, structured diagnostic output.

## Security requirements

- Guest image provenance, version, checksum and licensing notices must be recorded.
- Shared host folders are disabled by default.
- No host administrator token is passed to the guest.
- Guest network access is disabled or restricted by default in the first prototype.
- All RPC messages have size limits, timeouts, explicit versioning and structured errors.
- APK inspection remains separate from APK execution.
- A failed operation must never be represented as success.

## State model

`unavailable -> stopped -> starting -> running -> stopping -> stopped`

Any backend failure may transition to `failed`. The current placeholder remains `unavailable`.

## Acceptance gate

A backend is not considered integrated until automated tests demonstrate guest boot, ADB/control-channel connection, install, launch, log collection, graceful stop and cleanup on Windows x64.
