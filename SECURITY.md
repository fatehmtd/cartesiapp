# Security Policy

## Supported Versions

| Version | Supported          |
| ------- | ------------------ |
| 0.1.x   | :white_check_mark: |

## Reporting a Vulnerability

If you discover a security vulnerability in CartesiaPP, please report it responsibly:

### Private Disclosure

For security issues, please **do not** create a public GitHub issue. Instead:

1. Email the maintainer directly at [security contact email]
2. Include "CartesiaPP Security" in the subject line
3. Provide a detailed description of the vulnerability
4. Include steps to reproduce if applicable
5. Suggest a fix if you have one

### What to Include

When reporting a security issue, please include:

- Description of the vulnerability
- Steps to reproduce the issue
- Potential impact assessment
- Any suggested mitigations
- Your contact information for follow-up

### Response Timeline

- **Initial Response**: Within 48 hours
- **Assessment**: Within 1 week
- **Fix Development**: Depends on severity
- **Disclosure**: After fix is available

### Responsible Disclosure

We follow responsible disclosure practices:

1. We will acknowledge receipt of your report
2. We will assess the vulnerability and its impact
3. We will develop and test a fix
4. We will coordinate the release of the fix
5. We will publicly acknowledge your contribution (if desired)

## Security Best Practices

When using CartesiaPP:

### API Keys

- Store API keys securely using environment variables
- Never commit API keys to version control
- Rotate API keys regularly
- Use least-privilege access when possible

### Network Security

- Use HTTPS/WSS for all API communications (default behavior)
- Validate SSL certificates (configurable in library)
- Consider network timeouts and rate limiting

### Input Validation

- Validate audio file inputs before processing
- Sanitize user inputs for transcriptions
- Be cautious with file paths and user-provided filenames

### Data Handling

- Be aware of data retention policies with Cartesia API
- Consider local data encryption for sensitive audio
- Follow your organization's data handling policies

## Known Security Considerations

### Dependencies

CartesiaPP relies on several third-party libraries, all fetched and built from source via
CMake FetchContent by default (or reused from a system install if present):

- **libcurl**: REST/HTTP communication
- **libwebsockets** (POSIX) / **WinHTTP** (Windows): WebSocket communication
- **mbedTLS**: TLS/SSL encryption on non-Windows platforms (Windows uses the OS's own
  Schannel/WinHTTP TLS stack instead)
- **nlohmann/json**: JSON parsing
- **spdlog**: Logging

Keep these dependencies updated to receive security patches — bump the pinned `GIT_TAG`
values in the top-level `CMakeLists.txt`.

### TLS certificate verification

Certificate verification is **on** by default on every platform. mbedTLS (the non-Windows
TLS backend) ships with no built-in trust anchors, so CartesiaPP downloads curl's official
`cacert.pem` bundle into the build tree at CMake configure time and uses it by default —
see `docs/transport.md` for details and how to supply your own CA bundle if you relocate the
installed binary away from the build tree.

### Logging

- Be careful about logging sensitive data
- Configure log levels appropriately for production
- Ensure log files are protected with proper permissions

## Updates

This security policy may be updated as the project evolves. Check back regularly for changes.
