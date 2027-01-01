# Passive add-on data

This directory contains data-only packages consumed by browser features, for example filter lists, domain lists, dictionaries, and other resource collections.

Packages here must not contain executable JavaScript, native binaries, startup hooks, or extension entry points. The browser validates package metadata, paths, size, and provenance before use. Data-only packages are not automatically trusted.

The ordinary JavaScript extension manager must never scan or execute this directory.
