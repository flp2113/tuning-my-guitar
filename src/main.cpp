#include <iostream>
#include <portaudio.h>
#include <vector>
#include <chrono>
#include <thread>
#include <atomic>
#include <cmath>
#include <string>

#include "yin.hpp"

constexpr int SAMPLE_RATE = 44100;
constexpr int FRAMES_PER_BUFFER = 512;
constexpr int MONO_CHANNEL_COUNT = 1;
constexpr int YIN_WINDOW_SIZE = 1024;

struct AudioUserData {
    Yin yin_processor;
    std::vector<float> history_buffer;
    std::atomic<float> shared_pitch;

    AudioUserData()
        : yin_processor(YIN_WINDOW_SIZE, SAMPLE_RATE),
          history_buffer(YIN_WINDOW_SIZE, 0.0f),
          shared_pitch(-1.0f) {}
};

struct NoteResult {
    std::string note_name;
    int octave;
    float cents_offset;
};

NoteResult frequency_to_note(float frequency) {
    static const std::vector<std::string> notes {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};

    if (frequency <= 0.0f) {
        return NoteResult{"-", 0, 0.0f};
    }

    float semitones_from_a4 = 12 * log2(frequency / 440);
    int nearest_semitone = (int)round(semitones_from_a4);
    float cents = 100 * (semitones_from_a4 - nearest_semitone);

    int note_index = ((nearest_semitone % 12) + 12) % 12;
    int octave = 4 + (int)std::floor((nearest_semitone + 9) / 12.0);

    return NoteResult{notes[note_index], octave, cents};
}

void print_tuner(const NoteResult& r) {
    if (r.note_name == "-") {
        std::cout << "\r[ ... listening ... ]                              " << std::flush;
        return;
    }

    const int width = 21;
    int pos = width / 2 + (int)(r.cents_offset / 50.0f * (width / 2));
    pos = std::clamp(pos, 0, width - 1);

    std::string bar(width, '-');
    bar[width / 2] = '|';
    bar[pos] = '#';

    const char* color = (std::abs(r.cents_offset) < 5) ? "\033[32m" : "\033[31m";

    std::cout << "\r" << color << r.note_name << r.octave
               << "  [" << bar << "]  "
               << (r.cents_offset >= 0 ? "+" : "") << (int)r.cents_offset << " cents"
               << "\033[0m   " << std::flush;
}

static void pae(PaError err) {
    if (err != paNoError) {
        std::cerr << "PortAudio error: " << Pa_GetErrorText(err) << "\n";
        exit(EXIT_FAILURE);
    }
}

static int stream_callback(
    const void* input_buffer,
    void* output_buffer,
    unsigned long frames_per_buffer,
    const PaStreamCallbackTimeInfo* time_info,
    PaStreamCallbackFlags status_flags,
    void* user_data
) {
    (void) output_buffer;
    (void) time_info;
    (void) status_flags;

    const float* in = (const float*)input_buffer;
    if (in == nullptr || user_data == nullptr) return paContinue;

    AudioUserData* ctx = static_cast<AudioUserData*>(user_data);

    int shift_amount = YIN_WINDOW_SIZE - frames_per_buffer;
    std::copy(ctx->history_buffer.begin() + frames_per_buffer, ctx->history_buffer.end(), ctx->history_buffer.begin());
    std::copy(in, in + frames_per_buffer, ctx->history_buffer.begin() + shift_amount);

    float current_pitch = ctx->yin_processor.get_pitch(ctx->history_buffer.data());
    ctx->shared_pitch.store(current_pitch);

    return paContinue;
}

int main(void)
{
    pae(Pa_Initialize());

    int input_device = Pa_GetDefaultInputDevice();
    if (input_device == paNoDevice) {
        std::cerr << "No default input device found\n";
        exit(EXIT_FAILURE);
    }

    AudioUserData data_context;

    PaStreamParameters input_parameters = {};
    input_parameters.channelCount = MONO_CHANNEL_COUNT;
    input_parameters.device = input_device;
    input_parameters.hostApiSpecificStreamInfo = nullptr;
    input_parameters.sampleFormat = paFloat32;
    input_parameters.suggestedLatency = Pa_GetDeviceInfo(input_device)->defaultLowInputLatency;

    PaStream* stream = nullptr;
    pae(Pa_OpenStream(
        &stream,
        &input_parameters,
        nullptr,
        SAMPLE_RATE,
        FRAMES_PER_BUFFER,
        paNoFlag,
        stream_callback,
        &data_context
    ));

    pae(Pa_StartStream(stream));
    std::cout << "Listening... play a note (Ctrl+C to stop)\n\n";

    while (true) {
        float pitch = data_context.shared_pitch.load();
        NoteResult result = frequency_to_note(pitch);
        print_tuner(result);
        std::this_thread::sleep_for(std::chrono::milliseconds(66));
    }

    pae(Pa_StopStream(stream));
    pae(Pa_CloseStream(stream));
    pae(Pa_Terminate());

    return EXIT_SUCCESS;
}