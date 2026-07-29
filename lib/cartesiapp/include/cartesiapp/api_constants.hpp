#pragma once

namespace cartesiapp {

/// Cartesia-Version header values this library has been validated against.
namespace api_versions {
constexpr const char* VERSION_2024_06_10 = "2024-06-10";
constexpr const char* VERSION_2024_11_13 = "2024-11-13";
constexpr const char* VERSION_2025_04_16 = "2025-04-16";
constexpr const char* VERSION_2026_03_01 = "2026-03-01";
constexpr const char* LATEST = VERSION_2026_03_01;
} // namespace api_versions

/// Sample rates accepted by both TTS and STT audio formats.
namespace sample_rate {
constexpr int SR_8000  = 8000;
constexpr int SR_16000 = 16000;
constexpr int SR_22050 = 22050;
constexpr int SR_24000 = 24000;
constexpr int SR_44100 = 44100;
constexpr int SR_48000 = 48000;
} // namespace sample_rate

/// How a voice is specified in a TTS request.
namespace voice_mode {
constexpr const char* ID = "id";
constexpr const char* EMBEDDED = "embedded";
} // namespace voice_mode

namespace voices {

namespace gender {
constexpr const char* MASCULINE = "masculine";
constexpr const char* FEMININE = "feminine";
constexpr const char* GENDER_NEUTRAL = "gender_neutral";
} // namespace gender

namespace access_type {
constexpr const char* PRIVATE = "private";
constexpr const char* PUBLIC = "public";
} // namespace access_type

} // namespace voices

namespace tts {

namespace models {
constexpr const char* SONIC_3_5 = "sonic-3.5";
constexpr const char* SONIC_LATEST = "sonic-latest";
constexpr const char* SONIC_3 = "sonic-3";
// older/pinned versions
constexpr const char* SONIC_3_2025_10_27 = "sonic-3-2025-10-27";
constexpr const char* SONIC_2 = "sonic-2";
} // namespace models

namespace container {
constexpr const char* RAW = "raw";
constexpr const char* WAV = "wav";
constexpr const char* MP3 = "mp3";
} // namespace container

namespace encoding {
constexpr const char* PCM_F32LE = "pcm_f32le";
constexpr const char* PCM_S16LE = "pcm_s16le";
constexpr const char* PCM_MULAW = "pcm_mulaw";
constexpr const char* PCM_ALAW = "pcm_alaw";
} // namespace encoding

/// Deprecated coarse speed setting; prefer GenerationConfig::speed.
namespace speed {
constexpr const char* SLOW = "slow";
constexpr const char* NORMAL = "normal";
constexpr const char* FAST = "fast";
} // namespace speed

namespace emotion {
constexpr const char* NEUTRAL = "neutral";
constexpr const char* HAPPY = "happy";
constexpr const char* EXCITED = "excited";
constexpr const char* ENTHUSIASTIC = "enthusiastic";
constexpr const char* ELATED = "elated";
constexpr const char* EUPHORIC = "euphoric";
constexpr const char* TRIUMPHANT = "triumphant";
constexpr const char* AMAZED = "amazed";
constexpr const char* SURPRISED = "surprised";
constexpr const char* FLIRTATIOUS = "flirtatious";
constexpr const char* CURIOUS = "curious";
constexpr const char* CONTENT = "content";
constexpr const char* PEACEFUL = "peaceful";
constexpr const char* SERENE = "serene";
constexpr const char* CALM = "calm";
constexpr const char* GRATEFUL = "grateful";
constexpr const char* AFFECTIONATE = "affectionate";
constexpr const char* TRUST = "trust";
constexpr const char* SYMPATHETIC = "sympathetic";
constexpr const char* ANTICIPATION = "anticipation";
constexpr const char* MYSTERIOUS = "mysterious";
constexpr const char* ANGRY = "angry";
constexpr const char* MAD = "mad";
constexpr const char* OUTRAGED = "outraged";
constexpr const char* FRUSTRATED = "frustrated";
constexpr const char* AGITATED = "agitated";
constexpr const char* THREATENED = "threatened";
constexpr const char* DISGUSTED = "disgusted";
constexpr const char* CONTEMPT = "contempt";
constexpr const char* ENVIOUS = "envious";
constexpr const char* SARCASTIC = "sarcastic";
constexpr const char* IRONIC = "ironic";
constexpr const char* SAD = "sad";
constexpr const char* DEJECTED = "dejected";
constexpr const char* MELANCHOLIC = "melancholic";
constexpr const char* DISAPPOINTED = "disappointed";
constexpr const char* HURT = "hurt";
constexpr const char* GUILTY = "guilty";
constexpr const char* BORED = "bored";
constexpr const char* TIRED = "tired";
constexpr const char* REJECTED = "rejected";
constexpr const char* NOSTALGIC = "nostalgic";
constexpr const char* WISTFUL = "wistful";
constexpr const char* APOLOGETIC = "apologetic";
constexpr const char* HESITANT = "hesitant";
constexpr const char* INSECURE = "insecure";
constexpr const char* CONFUSED = "confused";
constexpr const char* RESIGNED = "resigned";
constexpr const char* ANXIOUS = "anxious";
constexpr const char* PANICKED = "panicked";
constexpr const char* ALARMED = "alarmed";
constexpr const char* SCARED = "scared";
constexpr const char* PROUD = "proud";
constexpr const char* CONFIDENT = "confident";
constexpr const char* DISTANT = "distant";
constexpr const char* SKEPTICAL = "skeptical";
constexpr const char* CONTEMPLATIVE = "contemplative";
constexpr const char* DETERMINED = "determined";
} // namespace emotion

} // namespace tts

namespace stt {

namespace models {
constexpr const char* INK_WHISPER = "ink-whisper"; ///< batch + realtime
constexpr const char* INK_2 = "ink-2";              ///< realtime + turns only
} // namespace models

namespace encoding {
constexpr const char* PCM_S16LE = "pcm_s16le";
constexpr const char* PCM_S32LE = "pcm_s32le";
constexpr const char* PCM_F16LE = "pcm_f16le";
constexpr const char* PCM_F32LE = "pcm_f32le";
constexpr const char* PCM_MULAW = "pcm_mulaw";
constexpr const char* PCM_ALAW = "pcm_alaw";
} // namespace encoding

namespace timestamp_granularity {
constexpr const char* WORD = "word";
} // namespace timestamp_granularity

} // namespace stt

} // namespace cartesiapp
