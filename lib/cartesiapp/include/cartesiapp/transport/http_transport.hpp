#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace cartesiapp::transport {

enum class HttpMethod { Get, Post, Delete };

struct MultipartFile {
    std::string field_name;
    std::string file_path;
    std::string content_type; ///< empty = auto-detect from extension
};

struct MultipartBytes {
    std::string field_name;
    std::string file_name;
    std::string content_type;
    std::vector<std::uint8_t> data;
};

struct MultipartField {
    std::string field_name;
    std::string value;
};

struct HttpRequest {
    HttpMethod  method{HttpMethod::Get};
    std::string url;
    std::map<std::string, std::string> headers;
    std::string content_type;
    std::string body;
    std::vector<MultipartFile>  multipart_files;  ///< mutually exclusive with body
    std::vector<MultipartBytes> multipart_bytes;  ///< in-memory file part, mutually exclusive with body
    std::vector<MultipartField> multipart_fields; ///< plain form fields sent with multipart_files/multipart_bytes
    long timeout_ms{0};

    /* Optional streaming sink: invoked synchronously with each chunk of the response
       body as it arrives over the wire (e.g. for text/event-stream responses), in
       addition to (not instead of) the full body still being accumulated into
       HttpResponse::body once send() returns. */
    std::function<void(const std::uint8_t* data, std::size_t len)> on_data;
};

struct HttpResponse {
    long status_code{0};
    std::map<std::string, std::string> headers;
    std::vector<std::uint8_t> body;
};

/// Synchronous HTTP transport interface. Not required to be thread-safe.
class IHttpTransport {
public:
    virtual ~IHttpTransport() = default;

    /* Throws std::runtime_error on I/O or TLS errors.
       HTTP >= 400 is not thrown — callers check status_code. */
    virtual HttpResponse send(const HttpRequest& request) = 0;
};

} // namespace cartesiapp::transport
