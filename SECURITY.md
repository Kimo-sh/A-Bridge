# Security Policy

## Scope

A-Bridge currently provides static APK inspection only. It does not run APKs, execute DEX, or load native libraries.

## Reporting a vulnerability

Please do not publish exploit details in a public issue. Use GitHub's private vulnerability reporting feature if it is enabled for this repository. Include:
- Affected commit or release.
- Windows version and host architecture.
- Reproduction steps and a minimized non-sensitive test file where possible.
- Expected and observed behavior.

## Parser safety

All APK input is untrusted. Reports involving crashes, hangs, memory corruption, out-of-bounds reads, integer overflow, archive bombs, or parser differential behavior are security-relevant.

Do not test with APKs on systems you do not own or have permission to assess.
