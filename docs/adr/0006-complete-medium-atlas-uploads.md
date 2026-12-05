# Complete medium atlas uploads

Status: implemented under the existing opt-in geometry-streaming setting.

Extend the upload strategy from ADR 0005 only for a complete medium buffer: offset zero, source identity validated, CPU capacity equal to payload size, and the actual bound GPU storage exactly the same size. Use WRITE plus INVALIDATE_BUFFER only after those checks. Every logical byte is replaced, and the driver retains responsibility for previous GPU readers. No UNSYNCHRONIZED writes or persistent mappings.

Qualify this path for payloads from 192000 bytes (2000 Cocos quads) up to, but excluding, 256 KiB. Smaller cases did not show a reliable benefit in exploratory runs and no-change controls. Large full-buffer comparisons did not improve reliably over the existing Rust range path, so keep that path for 256 KiB and above. Partial medium uploads forward before any GL queries.

This narrows the prohibition on whole-buffer invalidation in ADR 0005: partial updates must still preserve all untouched data. A complete overwrite has no untouched logical range. Preserve the existing buffer identity, allocation size and usage hint rather than calling buffer-data reallocation on the success path.

Retain the existing map/unmap failure and owner/context quarantine policy. Validate strategy flags and forwarding/recovery in the CPU contract test; require full VBO and pixel equality against installed Cocos. Treat benchmark controls and the previous implementation as comparators, not only vanilla. Keep game/mod and cross-driver qualification open.
