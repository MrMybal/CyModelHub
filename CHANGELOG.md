<!-- SPDX-License-Identifier: GPL-3.0-only -->

# Changelog

## [0.1.4] - 2026-11-28
<!-- cyinstaller: severity=recommended -->

- Packaging correction (2026-11-29): propose the real CyModelHub folder name under the same per-user parent, keep custom destinations available, and document controlled relocation. Application version and binaries are unchanged.

- Refresh CyInstaller from its verified official release and use explicit GitHub/HTTPS/SHA-256 update trust without signing keys.
- Ship Windows x64 offline/web installers and autonomous portable archives.
- Build and test Linux x64 under Ubuntu 24.04 WSL; ship .run, .deb and portable distributions, without a publisher APT repository.
- Keep each portable catalogue and settings in UserData/data, including model paths and annotations after moving the copy, and use its own updater.
- Preserve normal shutdown, startup confirmation, relaunch and rollback through CyInstaller.
- Include MCP access controls, the integrated Windows title bar and refreshed English/French offline documentation.
- Existing internal Ed25519-managed 0.1.3 copies require a manual trusted offline reinstallation; ordinary updates cannot downgrade their trust policy.

## [0.1.3] - 2026-11-26
<!-- cyinstaller: severity=recommended -->

- Install, verify and update CyModelHub with CyInstaller on Windows x64.
- Preserve the model catalogue, application preferences and selected update channel.
- Use the integrated Windows title bar and stop the idle service when quitting from the tray.
- Configure the MCP access profile and HTTP exposure from Settings.
