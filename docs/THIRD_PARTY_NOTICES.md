# Third-party components and notices

This file is the starting inventory for release compliance. It is not a blanket relicensing of third-party code and must be updated for every release build and every supported packaging method.

## Project code

Original LightBrowser code is intended to be licensed under **GNU GPL version 3 or (at your option) any later version**, SPDX: `GPL-3.0-or-later`. The complete GPL-3.0 text is in the repository root `LICENSE`.

Third-party projects retain their own copyright and license terms. The GPL notice for LightBrowser does not replace, override, or relicense those components.

## Rendering and toolkit components — current/planned

| Component | Role | Licensing notes | Release status |
|---|---|---|---|
| Qt 6 Widgets / Core | Application UI and framework | Qt modules have module-specific terms. Open-source Qt modules commonly offer LGPLv3 and/or GPL alternatives; some modules are GPL-only. Check the exact module/version documentation and package notices. | Used by current prototype; exact deployed set not yet audited |
| Qt WebEngine | v1 rendering backend | Qt-specific WebEngine code and the embedded Chromium code have separate licensing layers. Qt documents LGPLv3/GPL options for Qt-specific parts and a large third-party Chromium inventory; do not describe the whole bundle as having one license. | Planned/used by current prototype; exact build/package inventory pending |
| Chromium third-party code | Browser engine internals within Qt WebEngine | Many individual licenses (including BSD, MIT, Apache-2.0, LGPL and others). Use the exact Qt WebEngine version's third-party notices and source package; do not infer from a generic Chromium license label. | Inherited through Qt WebEngine |
| WebKit / WebKitGTK | Possible v2 backend | WebKit and its ports contain components under multiple licenses, including LGPL and permissive licenses. Audit the selected port, version, build options, and all shipped dependencies. | Research only; not implemented |
| Gecko / Mozilla platform | Possible v3 backend | Mozilla components commonly use MPL-2.0 and may include other licenses. The integration architecture matters: separate process vs linked/combined code can change the analysis. Audit the exact Gecko distribution and packaging. | Research only; not implemented |

The table is deliberately high-level. It is not a substitute for the per-release Software Bill of Materials (SBOM) and full notices.

## Mandatory release inventory

For every supported OS, architecture, engine, and release package, record:

- exact component name, version, origin, source URL, and commit/release identifier;
- whether the component is linked dynamically, statically, loaded as a plugin, run as a separate process, or merely a system dependency;
- the license expression for the exact shipped files, including dual-license choice where applicable;
- modifications, patches, build flags, optional codecs, patent-related notices, and bundled resources;
- copyright notices, full license texts, attribution files, source availability, and any required written offers;
- the corresponding source for distributed binaries where required, including modifications and scripts/instructions required by the applicable license;
- package contents and a reproducible mapping from each shipped file to its source and license.

Do not ship a binary release if the inventory is incomplete or a license conflict/obligation remains unresolved.

## Build and distribution rules

1. Prefer distribution-provided shared libraries where practical. Do not statically link LGPL libraries unless the release team has deliberately implemented and verified all relinking/source obligations.
2. Do not bundle Qt, Qt WebEngine, Chromium, WebKit, Gecko, codecs, fonts, or other third-party files without collecting their exact notices and license texts.
3. Keep the application source under GPL-3.0-or-later. Do not add a dependency whose terms impose restrictions incompatible with that license or with the rights granted to recipients.
4. A library being open source does not automatically make every version, optional feature, codec, plugin, binary package, or distribution arrangement compatible.
5. For LGPL components, verify the applicable version's requirements for notices, license text, corresponding source, relinking/replacement of the library, and installation information where applicable. Dynamic linking alone is not a complete compliance process.
6. For GPL components, check whether the selected version is GPL-compatible with GPL-3.0-or-later and whether the component is part of a combined work or a separate program.
7. For MPL-2.0 or other file-level/copyleft licenses, preserve file-level notices and evaluate the actual integration boundary. Do not assume that a separate-process architecture automatically resolves every issue.
8. Do not add proprietary codecs, patent-encumbered media support, or optional binary plugins to release builds until their license and patent terms have been reviewed.
9. Keep an About → Legal Notices screen and a shipped `THIRD_PARTY_NOTICES` bundle for binary distributions. Provide a copy of the GPL and all other required license texts.
10. Publish source and build instructions matching each distributed binary. If a license requires corresponding source or an offer, make it available in the exact manner and period required.

## CI/release gates

- [ ] Generate an SBOM for each release artifact (for example SPDX or CycloneDX).
- [ ] Audit Qt module and Qt WebEngine third-party notices for the exact Qt version.
- [ ] Audit OS-specific runtime dependencies and packaged helper processes/resources.
- [ ] Check all licenses with an automated scanner, then manually review ambiguous, dual, custom, and copyleft entries.
- [ ] Confirm source archives, patches, build scripts, and required installation/relinking instructions are published.
- [ ] Confirm the About → Legal Notices screen and included notice files match the artifact.
- [ ] Have unresolved licensing questions reviewed before distribution.

## Current status

The root GPL-3.0 text and project licensing policy are present. This does **not** mean the third-party audit is complete. The current prototype has not yet been approved for binary redistribution. The exact Qt/Qt WebEngine version, Linux package contents, Windows deployment bundle, codecs, and transitive dependencies still need a release-specific audit.

## Upstream references

- [Qt licensing overview](https://doc.qt.io/qt-6/licensing.html)
- [Qt WebEngine licensing](https://doc.qt.io/qt-6/qtwebengine-licensing.html)
- [Qt third-party licenses](https://doc.qt.io/qt-6/licenses-used-in-qt.html)
- [Qt open-source license obligations](https://www.qt.io/development/open-source-lgpl-obligations)
- [GNU GPL version 3](https://www.gnu.org/licenses/gpl-3.0.html)
- [SPDX license list](https://spdx.org/licenses/)
