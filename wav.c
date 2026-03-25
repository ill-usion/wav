#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>


void generate_pcm16_sin(int16_t* data, size_t len, uint32_t sample_rate, uint16_t channels, uint32_t duration, float frequency, float amplitude) {
    size_t data_len = sample_rate * channels * sizeof(uint16_t) * duration;
    assert((len * 2) == data_len);
    
    static const float PI = acos(-1);
    int16_t scale = ((1 << 16) - 1) * amplitude;
    int16_t sample;
    for (size_t i = 0; i < len; i++) {
        sample = scale * sin(2.0 * PI * frequency * i / sample_rate);
        data[i] = sample;
    }
}

int main(int argc, char** argv) {
    const uint16_t AUDIO_FMT = 1;
    const uint16_t CHANNELS = 1;
    const uint32_t SAMPLES = 44100;
    const uint16_t DEPTH = 16;
    const uint32_t AVG_BYTES_PER_SEC = CHANNELS * SAMPLES * (DEPTH / 8);
    const uint32_t BLOCK_ALIGN = (DEPTH / 8) * CHANNELS;
    const uint16_t BITS_PER_SAMPLE = DEPTH;

    const char* FILEPATH = "sample.wav";
    FILE* audiofp = fopen(FILEPATH, "w");
    uint32_t fsize = 0;

    const uint8_t WAV_RIFF[] = {0x52, 0x49, 0x46, 0x46};
    const uint8_t WAV_WAVE[] = {0x57, 0x41, 0x56, 0x45};
    const uint8_t WAV_FMT_[] = {0x66, 0x6D, 0x74, 0x20};
    const uint8_t WAV_DATA[] = {0x64, 0x61, 0x74, 0x61};

    uint32_t duration = 3;
    float frequency = 440.0;
    float amplitude = 0.5;

    size_t data_len = SAMPLES * duration * CHANNELS;
    uint32_t data_len_bytes = SAMPLES * duration * CHANNELS * sizeof(uint16_t);
    int16_t* data = (int16_t*) malloc(data_len * sizeof(int16_t));
    generate_pcm16_sin(data, data_len, SAMPLES, CHANNELS, duration, frequency, amplitude);
    
    // RIFF chunk
    fsize += 4; // File format ID
    fsize += 4; // Format block ID
    
    // Data format chunk
    fsize += 4; // Block size
    fsize += 2; // Audio format
    fsize += 2; // Channels
    fsize += 4; // Sample rate (frequency)
    fsize += 4; // Byte per second
    fsize += 2; // Byte per block
    fsize += 2; // Bits per sample (bit depth)
    
    // Sampled data chunk
    fsize += 4; // Data block id
    fsize += 4; // Sampled data size
    fsize += data_len_bytes;
    // RIFF chunk
    fwrite(WAV_RIFF, sizeof(uint8_t), 4, audiofp);
    fwrite(&fsize, sizeof(uint32_t), 1, audiofp);
    fwrite(WAV_WAVE, sizeof(uint8_t), 4, audiofp);

    // Data format chunk
    fwrite(&WAV_FMT_, sizeof(uint8_t), 4, audiofp);
    const uint32_t DATA_FMT_CHUNK_LEN = 16;
    fwrite(&DATA_FMT_CHUNK_LEN, sizeof(uint32_t), 1, audiofp); // Constant block size
    fwrite(&AUDIO_FMT, sizeof(uint16_t), 1, audiofp);
    fwrite(&CHANNELS, sizeof(uint16_t), 1, audiofp);
    fwrite(&SAMPLES, sizeof(uint32_t), 1, audiofp);
    fwrite(&AVG_BYTES_PER_SEC, sizeof(uint32_t), 1, audiofp);
    fwrite(&BLOCK_ALIGN, sizeof(uint16_t), 1, audiofp);
    fwrite(&DEPTH, sizeof(uint16_t), 1, audiofp);
    
    // Sampled data chunk
    fwrite(WAV_DATA, sizeof(uint8_t), 4, audiofp);
    fwrite(&data_len_bytes, sizeof(uint32_t), 1, audiofp);
    fwrite(data, sizeof(uint16_t), data_len, audiofp);

    fclose(audiofp);
    free(data);
    return 0;
}
