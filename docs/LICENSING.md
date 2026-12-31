# Licensing policy

## License of original LightBrowser code

Original LightBrowser source code is licensed under the **GNU General Public License, version 3 or (at your option) any later version**.

- SPDX identifier: `GPL-3.0-or-later`
- The complete, unmodified GPL version 3 text is in the repository root: [LICENSE](../LICENSE).
- Source files should carry an SPDX license identifier where practical.
- This project license applies to original LightBrowser code only. It does not relicense third-party code.

## Rendering engines and framework dependencies

LightBrowser is an application that uses independently developed rendering engines and frameworks. The fact that an engine is used through a wrapper, adapter, shared library, plugin, or separate process does not remove its copyright or license obligations.

Every engine and dependency must be reviewed at the exact version and for the exact build/distribution method. In particular:

- **Qt 6** is not distributed under one universal license. The applicable terms depend on the Qt module and version. The open-source Qt offering includes LGPL and GPL components; some modules are GPL-only.
- **Qt WebEngine** includes Qt-developed integration code and Chromium-derived code. Qt's own licensing documentation describes separate licensing layers and a large third-party license inventory. Never label the entire Qt WebEngine stack simply "LGPL" or "GPL" without the exact version's notices.
- **WebKit/WebKitGTK** must be audited for the selected port, version, build options, and all bundled dependencies before it is offered as an engine.
- **Gecko** must be audited for the selected desktop distribution, version, integration boundary, and included components. Mozilla's MPL licensing and any other bundled licenses must be preserved and evaluated; a separate process is an architectural fact, not a blanket legal exemption.

The intended GPL-3.0-or-later license for LightBrowser does not mean that every dependency must itself be GPL-3.0-or-later. LGPL and permissive components can often be used in a GPL application when their conditions are met. Conversely, an incompatible license, an unfulfilled LGPL condition, or an incompatible distribution-store rule can prevent lawful distribution. Compatibility must be established, not assumed.

## Distribution obligations

Before distributing any binary package, the project must:

1. Generate and review a version-specific third-party inventory/SBOM for every OS, architecture, engine, and package format.
2. Record exact versions, origins, license expressions, modifications, build options, linking/loading model, and every shipped runtime file.
3. Include all required copyright notices, attribution files, and full license texts.
4. Provide corresponding source, modifications, build scripts, source offers, and installation/relinking information wherever the applicable license requires them.
5. For LGPL components, verify the requirements for replaceable/relinkable libraries and any necessary installation information. Dynamic linking is generally preferable but does not, by itself, prove compliance.
6. Review optional codecs, media libraries, fonts, plugins, and platform-specific runtime components separately.
7. Provide an in-application **About → Legal Notices** screen and a complete third-party notices bundle with binary releases.
8. Keep the published source and build instructions aligned with the exact binaries being distributed.

No binary release may be marked ready while a licensing conflict or required notice/source obligation remains unresolved.

## Current release status

The root GPL-3.0 license text and this project policy are now present. **The third-party audit is not complete, and the current prototype is not yet approved for binary redistribution.** The exact Qt/Qt WebEngine versions, platform runtime contents, optional codecs, and transitive dependencies must still be audited.

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the initial component inventory, release checklist, and upstream references.

This document records project policy and engineering requirements; it is not legal advice. Where a specific combination or distribution method is unclear, obtain a qualified licensing review before release.
