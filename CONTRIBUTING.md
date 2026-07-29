# Contributing to CartesiaPP

Thank you for your interest in contributing to CartesiaPP! This document provides guidelines for contributing to the project.

## Getting Started

1. Fork the repository
2. Clone your fork locally
3. Create a new branch for your feature/fix
4. Make your changes
5. Test your changes thoroughly
6. Submit a pull request

## Development Setup

### Prerequisites

- CMake 3.16 or higher
- C++17 compatible compiler
- Git

All other dependencies (spdlog, nlohmann-json, mbedTLS, curl, libwebsockets/WinHTTP,
CLI11, cppcodec) are fetched and built from source via CMake FetchContent —
no vcpkg, no Boost, nothing to install manually.

### Building

```bash
git clone https://github.com/fatehmtd/cartesiapp.git
cd cartesiapp
cmake -B build
cmake --build build
```

### Running Tests

```bash
export CARTESIA_API_KEY=sk_car_...
cd build/samples
./tts-bytes/CartesiaPP_Sample_TTS_Bytes
./tts-sse/CartesiaPP_Sample_TTS_SSE
./tts-streaming/CartesiaPP_Sample_TTS_Streaming
./stt-file/CartesiaPP_Sample_STT_File
./stt-streaming/CartesiaPP_Sample_STT_Streaming
./stt-turns-streaming/CartesiaPP_Sample_STT_Turns_Streaming
./access-token/CartesiaPP_Sample_Access_Token
```

## How to Contribute

### Reporting Issues

- Use the GitHub issue tracker
- Provide clear reproduction steps
- Include system information (OS, compiler, CMake version)
- Attach relevant log output

### Feature Requests

- Check existing issues for similar requests
- Describe the use case clearly
- Explain why this feature would benefit users
- Consider implementation complexity

### Code Contributions

#### Areas for Contribution

See [docs/api_coverage.md](docs/api_coverage.md) and the README's "Known limitations" section
for what's out of scope today, including:

- Voice cloning, update, delete, and localization
- Infill, Datasets, API Key management
- Conversational Agents

#### Code Style

- Follow existing code style and conventions
- Use meaningful variable and function names
- Add appropriate comments for complex logic
- Include documentation for public APIs

#### Pull Request Process

1. Ensure your code builds successfully
2. Test your changes with the sample applications
3. Update documentation if needed
4. Ensure your PR has a clear description
5. Link to any related issues

#### Commit Messages

Use clear, descriptive commit messages:

```text
Add voice cloning API support

- Implement POST /voices/clone endpoint
- Add VoiceCloneRequest and VoiceCloneResponse structures
- Update samples to demonstrate voice cloning
- Add error handling for invalid audio formats

Fixes #123
```

## API Implementation Guidelines

### Adding New Endpoints

1. Add request/response structs to the relevant domain client header
   (`voices_client.hpp`, `auth_client.hpp`, `tts_client.hpp`, `stt_client.hpp`)
2. Implement the method in the matching `.cpp`, using `transport::IHttpTransport`
   (REST) or `transport::IWebSocketTransport` (streaming) — see `docs/transport.md`
3. Create or update a sample application under `samples/` to demonstrate usage
4. Update `docs/api_coverage.md` and the README

### WebSocket Features

1. Add any new event/message types to the relevant client's parser
2. Add `setOnX` callback registration methods following the existing naming pattern
3. Test against the real API with a streaming sample

## Testing

- All new features should be demonstrable with sample applications
- Test with real Cartesia API endpoints when possible
- Ensure error handling works correctly
- Test on multiple platforms when feasible

## Documentation

- Update the README for new features
- Add inline code documentation
- Update API coverage matrix
- Include usage examples in samples

## Questions?

Feel free to open an issue for questions about contributing or development setup.
