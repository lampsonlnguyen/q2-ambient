# Wallpaper Store protocol (v1)

Hosting: public lampsonlnguyen/q2-ambient-wallpapers repository, raw main/catalog.txt and immutable tagged GitHub release assets. No API token, server or per-pack API requests. The repository must be created before the client can fetch it.

Catalog: UTF-8 TSV, first line AMBIENT-PACKS-1; each subsequent non-comment line: id<TAB>title<TAB>version<TAB>count<TAB>bytes<TAB>sha256<TAB>tag. IDs and tags are restricted ASCII tokens. Pack URL is constructed from the fixed repository and tag, asset <id>.zip. Preview URL is raw main/previews/<id>-<version>.rgb565. Limit catalog to 64 KiB, 64 packs and reject malformed rows or duplicate IDs. Cache last verified catalog atomically; do not replace a good cache on failure.

Thumbnails: precompute 94x80 little-endian RGB565 (15,040 bytes each) from a representative wallpaper using center crop and Lanczos downsampling offline. Versioned filenames invalidate stale cache. Load only visible thumbnails, one request at a time; use a placeholder on failure. Detail preview can use a separate 188x160 RGB565 image (60,160 bytes). No PNG decoding or scaling required for the list. Do not fetch while playing on the normal home screen.

Pack: ZIP with flat, uniquely named 375x320 RGB565 wallpapers (240,000 bytes per file), names prefixed by pack ID to avoid collisions. No executable files, symlinks, traversal, nested archives or arbitrary destinations. Limit 24 wallpapers per pack, 8 MiB archive and 6 MiB expanded payload. SHA-256 and exact byte length verified before extraction. Check free space and remaining catalog capacity (currently 128 total wallpapers) before installing. Stage on SD, validate all entries and commit atomically into a pack directory; retain existing pack on failure. Never overwrite user images. Keep installed versions separately; uninstall only the selected pack and refresh picker safely. Adapt scanner to enumerate installed pack directories.

Client: menu entry Wallpaper Store; Browse and Installed tabs; wheel selection, Centre opens details/GET, Return cancels, progress and actionable offline errors. Existing libcurl verified HTTPS, fixed GitHub hosts, bounded redirects, timeouts and cancellable worker. Keep audio running; no network threads or decoding in audio callback. No background refresh outside store. English fallback through existing shared q2-langs mechanism.

References: Carbon-66/Q2-iPodGames catalog.txt and src/store.c for remote catalog and store UX; q2-books ConnectedHttp.hpp for verified HTTPS and cancel lifecycle; q2-emuhub install.go for hash and staged install. Do not inherit untimed TLS verification from iPodGames without separate review.

Acceptance: offline cache, malformed catalog, truncated preview, bad checksum, path traversal, collision, out of space, catalog full, cancellation, interrupted install, pack removal, music continuity and actual Q2 performance.
