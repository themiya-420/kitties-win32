# Code signing policy

Status: applying for free open-source signing from the SignPath Foundation.

## What will be signed

- Windows release executables (`kitties.exe`) published on GitHub Releases for this repository.
- Only artifacts produced by this repository's GitHub Actions workflow from a tagged release are submitted for signing.

## How it is built

- Source: <https://github.com/themiya-420/kitties-win32>
- Build: `.github/workflows/build.yml` on `windows-latest` using MSVC.
- The private signing key is held by SignPath on an HSM. This repository does not store or export signing keys.

Planned attribution text:

> Free code signing provided by SignPath.io, certificate by SignPath Foundation.

## Roles

- Author: <https://github.com/themiya-420>
- Reviewer: <https://github.com/themiya-420>
- Approver: <https://github.com/themiya-420>

This is a single-maintainer project. Signing requests originate only from CI builds of tagged releases and are approved by the maintainer.

## Distribution

Signed executables will be attached to GitHub Releases. Users should download only from the official Releases page.

## Verification

Users can verify the signature in Windows Explorer by opening `kitties.exe` → **Properties** → **Digital Signatures**.
