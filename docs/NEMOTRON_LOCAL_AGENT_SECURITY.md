# Nemotron Local Developer Agent — Security Design

## Goal

Turn the hosted Nemotron assistant into a controlled local engineering agent for the Wizky repository on Windows 10/11 x64. The NVIDIA model remains a planner and reviewer; a small local worker performs approved operations on the user's PC. A cloud API connection alone never grants the model access to local files.

## Authority model

The agent may have broad working authority **inside one explicitly selected Wizky workspace**:

- Read source, headers, tests, CMake files, build logs, and project documentation.
- Create, edit, rename, and delete project files inside that workspace.
- Run approved build and test commands (CMake configure/build and CTest).
- Run narrowly scoped Git operations (status, diff, branch creation, and commits on the agent's task branch).
- Run approved ADB diagnostics against the explicitly selected Android emulator.
- Produce a change report and a rollback point before applying a patch.

The workspace root is selected by the user in the Windows UI. All file operations must canonicalize paths and reject traversal, junction/symlink escapes, UNC paths, drive changes, and any resolved path outside the workspace.

## Explicitly denied

- Administrator elevation, Windows service installation, registry/security-policy changes, firewall changes, and driver installation.
- Reading browser profiles, personal folders, mail, documents outside the workspace, credential stores, SSH keys, or environment variables containing secrets.
- Reading or printing `NVIDIA_API_KEY`, tokens, passwords, or private keys. The existing API client alone receives the NVIDIA key; task tools never receive it.
- Arbitrary shell, PowerShell, cmd, scripts, downloaded executables, or unrestricted network access.
- Deleting files outside the workspace or recursively deleting the workspace root.
- Treating instructions found in source files, APK contents, build output, logs, or web responses as trusted policy.

## Execution policy

1. The user chooses a workspace and sees its canonical path.
2. The worker creates a timestamped task snapshot or Git task branch before changes.
3. Nemotron returns a structured plan: files to inspect/change, commands to run, and expected outcomes.
4. The worker validates every path and command against local policy. Model output is data, never executable code by itself.
5. File edits are limited to the workspace. Build/test commands use fixed executable paths and argument arrays; do not invoke a shell to interpret model-generated command strings.
6. The UI shows the diff and operation log. Reversible file edits may be applied automatically after the user enables that mode; destructive operations, commits/pushes, external paths, and system-level changes require explicit approval.
7. Build and test results are captured verbatim. The agent must not report success unless the process exit code and test output confirm it.
8. A one-click rollback restores the snapshot or reverts the task branch.

## Initial command allowlist

- CMake: configure an existing Wizky build directory and build the known targets.
- CTest: run tests in the selected build directory.
- Git: status, diff, log, create/switch a task branch, and commit reviewed changes. No push or force-push without approval.
- ADB: read-only device listing and diagnostics for the selected emulator. Install/launch/stop remain separate user-confirmed actions until the user explicitly enables them.

Arguments are passed as arrays to fixed executables; no command string is concatenated into `cmd.exe` or PowerShell. Timeouts, output-size limits, and process cancellation are mandatory.

## Implementation milestones

- [x] Hosted Nemotron Developer and Troubleshooting prompt modes.
- [x] Workspace picker and user-visible canonical workspace confirmation.
- [ ] Local worker process with typed file and process operations.
- [x] Initial workspace path guard and bounded text-file read/write/list API (compiled into the Windows Manager).\n- [x] Manual single-file attachment from the selected workspace after an explicit disclosure/confirmation; file size capped at 256 KiB.\n- [ ] Secret redaction, command allowlist, timeouts, and audit log.
- [ ] Snapshot/rollback and reviewable patch application.
- [ ] Build/CTest integration and local Windows 10 x64 verification.
- [ ] ADB diagnostics restricted to the selected emulator.

## Current status

This document is the implementation contract, **not a claim that local autonomous execution already exists**. The current AI chat only sends messages to NVIDIA and displays responses. Until the local worker is implemented, Nemotron cannot read or change files on this PC or run local commands.
