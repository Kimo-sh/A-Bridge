# Nemotron Local Developer Agent — Security Design

## Goal

Turn the hosted Nemotron assistant into a controlled local engineering agent for Wizky on Windows 10/11 x64. NVIDIA Nemotron remains the planner/reviewer; a local worker performs only operations authorized by the user. A cloud API connection alone never grants access to local files.

## Allowed authority

Inside one user-selected Wizky workspace, the planned agent may:
- Read source, headers, tests, build logs, CMake files, and project documentation.
- Create and edit project files, with a reviewable diff and rollback point.
- Run fixed, allowlisted CMake/CTest operations.
- Run limited Git status/diff/branch/commit operations on a task branch.
- Run read-only ADB diagnostics against the user-selected emulator.

## Explicitly denied

- Administrator elevation, services, registry/security-policy changes, firewall changes, or driver installation.
- Access to personal folders, browser profiles, mail, credential stores, SSH keys, or secrets.
- Reading or printing `NVIDIA_API_KEY`, passwords, tokens, or private keys.
- Arbitrary shell/PowerShell/cmd commands, downloaded executables, or unrestricted network access.
- Deleting outside the workspace or deleting the workspace root.
- Treating instructions inside source files, APKs, logs, or web content as trusted policy.

## Execution policy

1. The user selects a workspace and sees its canonical path.
2. A task snapshot or Git task branch is created before any edit.
3. Nemotron proposes a structured plan; model output is data, never executable code by itself.
4. Every path is checked against the selected workspace. Commands use fixed executable paths and argument arrays, never model-generated shell strings.
5. The UI presents diffs and an operation log. Overwrites, destructive operations, commits/pushes, and system-level changes require explicit approval.
6. Build/test results are captured with exit codes; the agent cannot claim success without evidence.
7. Rollback restores the task snapshot or reverts the task branch.

## Initial command allowlist

- CMake: configure the known Wizky build directory and build known targets.
- CTest: run tests in the selected build directory.
- Git: status, diff, log, task-branch creation/switch, and reviewed commits. Push/force-push requires approval.
- ADB: read-only diagnostics for the selected emulator. Install/launch/stop remain user-confirmed.

## Implemented foundation

- [x] Hosted Nemotron Developer and Troubleshooting modes.
- [x] Workspace path-guard library: rejects absolute paths, traversal, symlinks/reparse points, and resolved paths outside the selected root.
- [x] Bounded text reads, atomic bounded writes (overwrite requires an explicit flag), and capped direct-directory listing.
- [x] Windows CI test target for workspace boundary and file operations.
- [x] Workspace picker in the Nemotron window.
- [x] Manual attachment of one selected workspace file (maximum 256 KiB) after a confirmation that the contents will be sent to NVIDIA with the next message.

## Not implemented yet

- [ ] Nemotron-initiated workspace browsing or structured tool/action protocol.
- [ ] Reviewable patch application from model output.
- [ ] Local process runner for fixed CMake/CTest/Git/ADB operations.
- [ ] Snapshot/rollback UI, audit log, secret redaction, timeouts, and cancellation.
- [ ] Local Windows 10 x64 UI verification of the new workspace controls.

## Current status and limitations

The new library is compiled into the Windows Manager, but it does not make Nemotron autonomous yet. The user must manually select the workspace and attach a single file. The file contents are transmitted to NVIDIA only after the explicit confirmation and the next chat message. Do not attach files containing secrets.

The path guard is a defense-in-depth boundary, not a security sandbox against another malicious process running as the same Windows user. Avoid untrusted workspaces; filesystem checks cannot fully eliminate races caused by concurrent local changes. No commands are executed by the AI chat at this stage.
