# Active AdBlock integration

This directory is reserved for the optional active AdBlock integration. Its responsibility is to consume validated filter data from `extensions/passive/adblock/` and connect it to the browser-core filtering capability exposed by rendering adapters.

Do not execute filter-list contents as code. Do not rely solely on cosmetic page scripts, and do not allow rules to disable TLS validation or bypass browser security boundaries.

Third-party filter lists require source attribution and licence review.
