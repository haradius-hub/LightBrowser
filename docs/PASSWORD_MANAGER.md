# Light Password — password manager proposal

## Product direction

Light Password is a proposed first-party LightBrowser feature, with a possible active-extension UI/integration layer. It should support local-only use and optional synchronization with a user-selected Vaultwarden/Bitwarden-compatible server.

The local vault is available without a network connection. Remote synchronization is opt-in and can be disabled completely. The local vault remains usable offline; once remote sync is enabled, changes on multiple devices require explicit conflict handling rather than assuming local data can always overwrite remote data safely.

## Important security boundary

A password manager is not an ordinary extension with broad access to page forms and a generic network permission. It handles high-value secrets and must use a trusted browser-core credential service (a narrowly scoped broker) for secret operations.

- The active extension may request a fill operation for the current origin, but must never receive unrestricted access to every saved password.
- The browser core validates the current top-level origin, frame context, and user gesture/approval before filling.
- Autofill should be disabled on suspicious cross-origin frames and should never submit a form automatically.
- The user must be able to review, edit, copy, fill, and delete credentials through trusted browser UI.
- Passwords, master keys, session tokens, and decrypted vault contents must not be written to logs, crash reports, telemetry, or ordinary extension storage.
- The extension must not be able to read cookies or bypass TLS/certificate checks.

## Local vault

- Store the vault encrypted at rest using well-reviewed authenticated encryption and a key hierarchy derived from a user-held master secret.
- Never store the master password in plaintext.
- Use platform secure storage where available (Windows DPAPI/Credential Manager and Linux Secret Service/libsecret); provide a documented fallback with a clear security explanation.
- Lock the vault automatically after a configurable idle period and when the browser exits, with explicit user controls.
- Protect backups and exports; plaintext export requires deliberate confirmation.
- Keep local vault access functional offline.

The cryptographic design, KDF parameters, key rotation, recovery and backup behavior must be reviewed before implementation. Do not invent a custom cryptographic protocol.

## Optional remote synchronization

- Default: disabled.
- Modes when enabled: `manual`, `onStart`, and `auto`.
- `manual`: synchronize only after the user explicitly selects Synchronize.
- `onStart`: synchronize after browser startup only when the vault is unlocked and the user has enabled this mode.
- `auto`: synchronize in the background only while configured, unlocked and connected; provide visible status and a way to pause it.
- Restrict network access to the exact configured server origin. Do not use a generic unrestricted `network-outbound` permission.
- Verify TLS normally; certificate errors must not be bypassed.
- Store server tokens in the platform secure store, not in the plain configuration file.
- Never transmit the master password or local vault key to the server.
- Treat server-side data as untrusted input and validate it before merging.
- Define conflict resolution, deletion/tombstone propagation, versioning, retry behavior and recovery before enabling multi-device sync.
- Do not claim Bitwarden compatibility until the supported protocol/API version, authentication, encryption model and Vaultwarden interoperability have been tested.

Example non-secret configuration:

```json
{
  "storage": {
    "local": true,
    "remote": {
      "enabled": false,
      "serverUrl": "",
      "syncMode": "manual"
    }
  }
}
```

The server URL and sync mode are configuration, not credentials. Authentication tokens and encryption secrets belong in the secure credential store.

## Manifest direction

A future active integration may declare a dedicated, narrow permission such as `credential-fill` and a user-configured server capability. Avoid broad permissions such as `form-fill`, `local-storage`, or unrestricted `network-outbound` until their exact semantics are specified. The core credential broker should mediate all access to secrets.

## Roadmap status

This is a proposal, not an implemented or audited feature. It must not be included in a stable release until threat modelling, cryptographic review, origin/frame protections, secure storage and sync interoperability tests are complete.

## Synchronization provider architecture

The browser core will own the vault and synchronization lifecycle. Remote backends are adapters behind a provider contract; they do not own the master password or vault encryption key.

The first interface contract is `src/core/SyncProvider.h`. It defines provider identity, configuration state, manual/on-start/automatic modes, cancellation, progress and completion signals. This is an architectural interface only: no Vaultwarden/Bitwarden provider or vault implementation exists yet.

Planned provider separation:

- `LocalOnly`: no network provider; local vault remains fully usable.
- `Vaultwarden`: optional self-hosted backend, subject to protocol and security interoperability tests.
- `Bitwarden`: only if a separately supported official-compatible API path is verified.

The sync coordinator will enforce the configured server origin, TLS validation, unlock state, conflict handling and user-selected sync mode. Providers receive only the minimum encrypted/synchronization data required by their protocol.
