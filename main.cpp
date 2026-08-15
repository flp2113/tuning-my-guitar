#include <iostream>
#include <cstring>
#include <portaudio.h>

constexpr int MAIN_DEVICE_INDEX = 0;
constexpr int SAMPLE_RATE = 44100;
constexpr int FRAMES_PER_BUFFER = 512;
constexpr int DEFAULT_CHANNEL_COUNT = 2;

static void pae(PaError err);
static int stream_callback(
    const void* input_buffer,
    void* output_buffer,
    unsigned long frames_per_buffer,
    const PaStreamCallbackTimeInfo* time_info,
    PaStreamCallbackFlags status_flags,
    void* user_data
);

int main(void)
{
    pae(Pa_Initialize());
    
    int num_devices = Pa_GetDeviceCount();
    printf("Number of devices available: %d\n", num_devices);

    const PaDeviceInfo* device_info = nullptr;
    for (int i = 0; i < num_devices; i++) {
        device_info = Pa_GetDeviceInfo(i);
        printf("Device %d:\n", i);
        printf("    Name: %s\n", device_info->name);     
        printf("    DefaultSamepleRate: %lf\n", device_info->defaultSampleRate);
        printf("    MaxInputChannels: %d\n", device_info->maxInputChannels);
        printf("    MaxOutputChannels: %d\n", device_info->maxOutputChannels);  
    }

    PaStreamParameters input_parameters;
    memset(&input_parameters, 0, sizeof(input_parameters));
    input_parameters.channelCount = DEFAULT_CHANNEL_COUNT;
    input_parameters.device = MAIN_DEVICE_INDEX;
    input_parameters.hostApiSpecificStreamInfo = nullptr;
    input_parameters.sampleFormat = paFloat32;
    input_parameters.suggestedLatency = Pa_GetDeviceInfo(MAIN_DEVICE_INDEX)->defaultLowInputLatency;

    PaStreamParameters output_parameters;
    memset(&output_parameters, 0, sizeof(output_parameters));
    output_parameters.channelCount = DEFAULT_CHANNEL_COUNT;
    output_parameters.device = MAIN_DEVICE_INDEX;
    output_parameters.hostApiSpecificStreamInfo = nullptr;
    output_parameters.sampleFormat = paFloat32;
    output_parameters.suggestedLatency = Pa_GetDeviceInfo(MAIN_DEVICE_INDEX)->defaultLowInputLatency;

    PaStream* stream = nullptr;
    pae(Pa_OpenStream(
        &stream,
        &input_parameters,
        &output_parameters,
        SAMPLE_RATE,
        FRAMES_PER_BUFFER,
        paNoFlag,
        stream_callback,
        nullptr
    ));

    pae(Pa_StartStream(stream));

    pae(Pa_StopStream(stream));
    pae(Pa_CloseStream(stream));
    pae(Pa_Terminate());

    return EXIT_SUCCESS;
}

static void pae(PaError err) {
    if (err != paNoError) {
        printf("PortAudio error: %s\n", Pa_GetErrorText(err));
        exit(EXIT_FAILURE);
    }
};

static int stream_callback(
    const void* input_buffer, 
    void* output_buffer, 
    unsigned long frames_per_buffer,
    const PaStreamCallbackTimeInfo* time_info,
    PaStreamCallbackFlags status_flags,
    void* user_data
) {
    return 0;
}
