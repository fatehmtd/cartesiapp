# Transport layer

Every CartesiaPP client talks to two small interfaces instead of a networking
library directly:

- `cartesiapp::transport::IHttpTransport` — one method, `send(HttpRequest) -> HttpResponse`.
- `cartesiapp::transport::IWebSocketTransport` — event-driven: register
  `setOnOpen`/`setOnTextMessage`/`setOnBinaryMessage`/`setOnError`/`setOnClose`
  handlers, then call `connect()` (blocks until the handshake completes or throws),
  `sendText`/`sendBinary`, `close()`.

Every client constructor accepts a `shared_ptr` to one of these as an optional
argument. Leave it unset and the client builds a real one; pass your own to
inject a fake for testing or to reuse a connection pool across clients.

## Concrete backends

| Interface | Backend | Platform | TLS |
|---|---|---|---|
| `IHttpTransport` | `CurlHttpTransport` | all | mbedTLS (curl's backend, non-Windows) / Schannel (Windows) |
| `IWebSocketTransport` | `LwsWebSocketTransport` | POSIX (Linux/macOS) | mbedTLS |
| `IWebSocketTransport` | `WinHttpWebSocketTransport` | Windows | Schannel (OS trust store) |

## Client → transport mapping

| Client | Transport |
|---|---|
| `VoicesClient`, `AuthClient`, `TtsRestClient`, `SttRestClient` | `IHttpTransport` |
| `TtsRealtimeClient`, `SttRealtimeClient`, `SttTurnsRealtimeClient` | `IWebSocketTransport` |

## Threading model

`CurlHttpTransport::send()` is a synchronous, blocking call — no background
thread. `LwsWebSocketTransport` spawns one dedicated `std::thread` per
connection running a `lws_service()` poll loop; all `setOnX` handlers fire on
that thread. `sendText`/`sendBinary`/`close`/`isOpen` are safe to call from any
thread — they hand off to the service thread via `lws_cancel_service()`.
`WinHttpWebSocketTransport` similarly runs a dedicated receive thread per
connection. Neither transport auto-reconnects; a dropped connection surfaces
via `setOnClose`/`setOnError` and it's the caller's responsibility to
reconnect.

## TLS trust (the part that's easy to get wrong)

mbedTLS — the TLS backend curl and libwebsockets use on every non-Windows
platform — ships with **no built-in trust anchors**. Without an explicit CA
bundle, every `wss://`/`https://` handshake fails with `X509_V_ERR = 24: CA is
not trusted`, even against a perfectly valid certificate.

CartesiaPP downloads curl's official `cacert.pem` (Mozilla's CA bundle) into
`<build>/certs/cacert.pem` once at CMake configure time (not committed to
source, since the bundle changes over time — delete your build directory to
refresh it) and bakes that path into `CurlHttpTransport`/`LwsWebSocketTransport`'s
default constructor argument via the `CARTESIAPP_DEFAULT_CACERT_PATH` compile
definition — so it works out of the box for local builds and CI without any
extra setup beyond the network access the build already needs to fetch its
other dependencies. Windows doesn't need this: both Schannel (curl) and
WinHTTP use the OS certificate store directly.

If you install the library (`cmake --install`) and run the binary somewhere
the build tree no longer exists, the compiled-in path won't resolve. A copy of
`cacert.pem` is installed to `<prefix>/share/cartesiapp/cacert.pem` for this
case — pass its path explicitly via each client's `ca_file_path` constructor
argument (or your platform's own CA bundle path).

## Using a custom transport

```cpp
auto transport = std::make_shared<cartesiapp::transport::CurlHttpTransport>("/path/to/cacert.pem");
cartesiapp::TtsRestClient tts(apiKey, cartesiapp::api_versions::LATEST, transport);
```
