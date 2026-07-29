# Cartesia API coverage

Last synced with the Cartesia API docs on 2026-07-28, against `Cartesia-Version: 2026-03-01`.

## Text-to-Speech

| Endpoint | Client | Notes |
|---|---|---|
| `POST /tts/bytes` | `TtsRestClient::bytes` | |
| `POST /tts/sse` | `TtsRestClient::sse` | parses `chunk`/`timestamps`/`phoneme_timestamps`/`done`/`error` events incrementally |
| `wss:///tts/websocket` | `TtsRealtimeClient` | generation, context continuation, flush, cancel |

Request fields covered: `model_id` (`sonic-3.5`/`sonic-3`/`sonic-latest`/older pinned versions),
`transcript`, `voice` (id mode), `language`, `output_format` (container/encoding/sample_rate/bit_rate),
`generation_config` (volume/speed/emotion), `pronunciation_dict_id`, deprecated `speed` string,
`context_id`, `continue`, `max_buffer_delay_ms`, `flush`, `add_timestamps`,
`add_phoneme_timestamps`, `use_normalized_timestamps`.

Not covered (out of scope for this library — see README "Known limitations"):
voice `embedded` mode (raw embedding vectors instead of a voice ID), multi-speaker synthesis.

## Speech-to-Text

| Endpoint | Client | Notes |
|---|---|---|
| `POST /stt` | `SttRestClient::transcribeFile` / `transcribeBytes` | |
| `wss:///stt/websocket` (manual finalize) | `SttRealtimeClient` | |
| `wss:///stt/turns/websocket` (auto turn detection) | `SttTurnsRealtimeClient` | |

Request fields covered: `model` (`ink-whisper`/`ink-2`), `language`, `encoding`, `sample_rate`,
`timestamp_granularities[]` (batch); `min_volume`, `max_silence_duration_secs`, `keyterm`
(realtime); `turn_start_threshold`, `turn_eager_end_threshold`, `turn_end_threshold`,
`turn_end_timeout_ms` + mid-session `config` updates (turns).

Not covered: speaker diarization, confidence scores (not present in Cartesia's STT response
schema as of this sync — re-check if that changes).

## Voices

| Endpoint | Client | Notes |
|---|---|---|
| `GET /voices` | `VoicesClient::list` / `listTyped` | pagination, `q`, `is_owner`, `gender`, `language`, `expand[]` |
| `GET /voices/{id}` | `VoicesClient::get` / `getTyped` | |
| `POST /voices/clone` | not implemented | out of scope |
| `PATCH/POST /voices/{id}` (update) | not implemented | out of scope |
| `DELETE /voices/{id}` | not implemented | out of scope |
| `POST /voices/{id}/localize` | not implemented | out of scope |

## Auth

| Endpoint | Client | Notes |
|---|---|---|
| `POST /access-token` | `AuthClient::createAccessToken` / `createAccessTokenTyped` | `grants.tts`/`stt`/`agent`, `expires_in` |

## Out of scope

These are separate Cartesia API families this library doesn't target (a TTS/STT client, not a
full platform SDK): Infill (`/infill/bytes`), Datasets, API Key management, Conversational Agents.

## Error handling

REST responses with HTTP status ≥ 400, and WebSocket `{"type": "error", ...}` messages parsed by
each streaming client's error callback, both map onto the same shape: `status_code`, `error_code`,
`title`, `message`, `doc_url`, `request_id`. REST failures throw `cartesiapp::CartesiaApiException`
(a `std::runtime_error` carrying a structured `ApiErrorDetail`); streaming failures are delivered to
`setOnError` instead, since they arrive asynchronously off the transport's receive thread.
