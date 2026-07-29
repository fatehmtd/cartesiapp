#pragma once

#include "http_transport.hpp"

namespace cartesiapp::transport {

/// Stateless libcurl-backed HTTP transport. Thread-safe with separate instances.
class CurlHttpTransport final : public IHttpTransport {
public:
    /* caFilePath: CA bundle (PEM) consulted for the TLS handshake. mbedTLS (our TLS
       backend everywhere except Windows) ships with no built-in trust anchors, so on
       platforms where the OS trust store isn't visible to it this must be set
       explicitly; leave empty to use curl's own default (which may fail TLS
       verification with no CA info available). Defaults to the cacert.pem vendored
       with this library — see CARTESIAPP_DEFAULT_CACERT_PATH. */
    explicit CurlHttpTransport(std::string caFilePath = defaultCaFilePath());

    /// @copydoc IHttpTransport::send
    HttpResponse send(const HttpRequest& request) override;

    /// Path to the cacert.pem vendored with this library, baked in at build time.
    static std::string defaultCaFilePath();

private:
    std::string _caFilePath;
};

} // namespace cartesiapp::transport
