# Ad blocker module

Reserved for the optional built-in ad-blocking module and its filter-list resources.

Network filtering must be implemented through a narrow browser-core capability exposed by each rendering adapter. Do not rely solely on cosmetic page scripts, and do not let filter rules disable TLS validation or bypass browser security boundaries.

The first release should use a documented, conservative rule format and a controlled list-update mechanism. Third-party filter lists need source attribution and licence review.
