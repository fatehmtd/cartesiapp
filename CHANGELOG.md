# Changelog

All notable changes to CartesiaPP will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Changed — dependency stack and architecture rewrite

- Replaced Boost.Beast/vcpkg with libcurl + libwebsockets (POSIX) / WinHTTP
  (Windows) + mbedTLS, all fetched and built from source via CMake
  FetchContent (a `find_package`-first, fetch-as-fallback policy, so a
  system-installed copy is reused when present). No more vcpkg, no more
  Boost, no manually-installed system packages required. Matches the
  dependency/architecture style of the sibling deepgrampp and SonioxPP
  C++ SDKs.
- Introduced a small transport abstraction (`transport::IHttpTransport`,
  `transport::IWebSocketTransport`) that every client accepts as an optional
  injectable dependency — see `docs/transport.md`.
- Replaced the single monolithic `Cartesia` facade class and the separate
  `TTSWebsocketClient`/`STTWebsocketClient` streaming classes with
  independently-constructed, domain-specific clients: `VoicesClient`,
  `AuthClient`, `TtsRestClient`, `TtsRealtimeClient`, `SttRestClient`,
  `SttRealtimeClient`, `SttTurnsRealtimeClient`.
- Errors now throw `cartesiapp::CartesiaApiException` (REST, HTTP >= 400)
  carrying a structured `ApiErrorDetail`, or are delivered to each streaming
  client's `setOnError` callback (WebSocket `type: "error"` messages),
  instead of ad hoc response structs.
- Fixed a latent TLS bug in the ported pattern: mbedTLS ships with no
  built-in trust anchors, so `wss://`/`https://` handshakes would fail
  verification with no CA bundle configured. Now downloads curl's official
  `cacert.pem` at CMake configure time and wires it as the default CA path
  for both transports.

### Added

- `POST /tts/sse` support (`TtsRestClient::sse`) — incremental server-sent
  event parsing via a new streaming callback on `IHttpTransport`, not just a
  fully-buffered response.
- `wss:///stt/turns/websocket` support (`SttTurnsRealtimeClient`) — Cartesia's
  auto turn-detection STT endpoint.
- `POST /access-token` support (`AuthClient`) — short-lived access tokens for
  client-side (browser/mobile) auth instead of embedding a long-lived API key.
- Missing STT realtime parameters: `max_silence_duration_secs`, `keyterm`.
- Updated model/version enums: `sonic-3.5` (new default), `sonic-latest`,
  `ink-2`; `Cartesia-Version` default bumped to `2026-03-01`.
- `Voice` response fields brought current: `tagline`, `locales`, `country`,
  `access` (type/visibility), `is_pro`, `preview_file_url`.
- Samples restructured to one directory + CMake target per client
  (`samples/<name>/{CMakeLists.txt,main.cpp}`), using CLI11 for argument
  parsing; added `tts-sse`, `stt-turns-streaming`, and `access-token` samples.
- `docs/transport.md` and `docs/api_coverage.md`.

### Removed

- `vcpkg.json`, Boost.Beast dependency, the `impl/cartesiapp_boost_impl.hpp`
  Boost.Asio networking layer.
- The unused/dead `request::stt::StreamingRequest` struct.

### Fixed

- TTS/STT WebSocket clients previously sent nonstandard `api_key`/`api_version`
  query parameters (silently working only because the shared transport also
  set `X-API-Key`/`Cartesia-Version` headers); now send the documented
  `cartesia_version` query parameter and `X-API-Key` header.

## [0.1.0] - 2025-11-16

### Initial Release

- Initial project structure
- Basic TTS and STT functionality
- Sample applications demonstrating library usage
- Documentation and build system
