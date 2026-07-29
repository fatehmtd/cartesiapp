#pragma once

#include "websocket_transport.hpp"

#include <memory>
#include <string>

namespace cartesiapp::transport {

struct LwsWebSocketTransportImpl;

/// libwebsockets-backed WebSocket transport (Linux / macOS).
class LwsWebSocketTransport final : public IWebSocketTransport {
public:
    /* caFilePath: CA bundle (PEM) consulted for the TLS handshake. mbedTLS (our TLS
       backend everywhere except Windows) ships with no built-in trust anchors, so
       this must be set explicitly to verify a wss:// handshake; leave empty to use
       lws's own default (which may fail TLS verification with no CA info available).
       Defaults to the cacert.pem vendored with this library. */
    explicit LwsWebSocketTransport(std::string caFilePath = defaultCaFilePath());
    ~LwsWebSocketTransport() override;

    void setOnOpen(OpenHandler handler) override;
    void setOnTextMessage(TextMessageHandler handler) override;
    void setOnBinaryMessage(BinaryMessageHandler handler) override;
    void setOnError(ErrorHandler handler) override;
    void setOnClose(CloseHandler handler) override;

    /// @throws std::runtime_error on DNS, TLS, or LWS protocol errors.
    void connect(const WebSocketConnectOptions& options) override;

    void sendText(const std::string& message) override;
    void sendBinary(const std::vector<std::uint8_t>& payload) override;
    void close() override;
    bool isOpen() const override;

    /// Path to the cacert.pem vendored with this library, baked in at build time.
    static std::string defaultCaFilePath();

private:
    std::unique_ptr<LwsWebSocketTransportImpl> _impl;
};

} // namespace cartesiapp::transport
