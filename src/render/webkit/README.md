# WebKit rendering backend

Planned backend slot for the WebKit adapter.

This directory is intentionally documentation-only until a supported integration is selected and tested. The Linux feasibility study should begin with WebKitGTK and document its GTK/Qt integration boundary. Windows support must be assessed separately; do not imply that Linux WebKit support automatically provides Windows support.

The adapter must implement the common browser-facing interfaces and must not leak WebKit-specific types into `src/core` or `src/ui`.
