#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <assert.h>


float hann_window(size_t n, size_t N)
{
    return (0.5f - 0.5f * cos(2.0f * M_PI * ((float)n / (float)N)));
}

float tukey_window(size_t n, size_t N, float alpha)
{
    float t = (float)n / (float)(N - 1);
    float half_a = alpha / 2.0f;
    if (t >= 0 && t < half_a) {
        return (0.5f + 0.5f * cos((t - half_a) * ((2.0f * M_PI) / alpha)));
    }
    else if (t <= 1.0f && t > (1.0f - half_a)) {
        return (0.5f + 0.5f * cos((t - 1.0f + half_a) * ((2.0f * M_PI) / alpha)));
    }
    else {
        return 1.0f;
    }
}

void generate_pcm16_sin(int16_t* data, size_t len, uint32_t sample_rate, uint16_t channels, uint32_t duration, float frequency, float amplitude) {
    size_t data_len = sample_rate * channels * sizeof(int16_t) * duration;
    assert((len * 2) == data_len);
    
    static const float PI = acos(-1);
    int16_t scale = ((1 << 16) - 1) * amplitude;
    int16_t sample;
    for (size_t i = 0; i < len; i++) {
        sample = scale * sin(2.0 * PI * frequency * i / sample_rate);
        data[i] = sample;
    }
}
 
void generate_pcm16_notes(int16_t* data, size_t len, uint32_t sample_rate, uint16_t channels, const float notes[][2], size_t notes_len, float amplitude) {
    float total_dur = 0;
    for (size_t i = 0; i < notes_len; i++) {
        total_dur += notes[i][1];
    }
 
    int16_t scale = INT16_MAX * amplitude;

    int note_idx = 0;
    size_t sample_pos = 0;
    size_t note_samples = notes[note_idx][1] * sample_rate;
 
    for (size_t i = 0; i < len; i++) {
        float t = (float)sample_pos / (float)sample_rate;
        float f = notes[note_idx][0];
        float smoothing = tukey_window(sample_pos, note_samples, 0.25f);

        data[i] = scale * sin(2.0 * M_PI * f * t) * smoothing;

        sample_pos++;
        if (sample_pos >= note_samples) {
            note_idx++;
            if (note_idx < notes_len) {
                sample_pos = 0;
                note_samples = notes[note_idx][1] * sample_rate;
            } else {
                break;
            }
        }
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

    const char* FILEPATH = "tetris.wav";
    FILE* audiofp = fopen(FILEPATH, "wb");
    uint32_t fsize = 0;

    const uint8_t WAV_RIFF[] = {0x52, 0x49, 0x46, 0x46};
    const uint8_t WAV_WAVE[] = {0x57, 0x41, 0x56, 0x45};
    const uint8_t WAV_FMT_[] = {0x66, 0x6D, 0x74, 0x20};
    const uint8_t WAV_DATA[] = {0x64, 0x61, 0x74, 0x61};

    uint32_t duration = 3;
    float frequency = 440.0;
    float amplitude = 0.5;
    
    const size_t NOTES_LEN = 41;
    const float NOTES[][2] = {
        {659.25, 0.5}, {493.88, 0.25}, {523.25, 0.25}, {587.33, 0.5},  {523.25, 0.25}, {493.88, 0.25},
        {440.00, 0.5}, {440.00, 0.25}, {523.25, 0.25}, {659.25, 0.5},  {587.33, 0.25}, {523.25, 0.25},
        {493.88, 0.5}, {493.88, 0.25}, {523.25, 0.25}, {587.33, 0.5},  {659.25, 0.5},
        {523.25, 0.5}, {440.00, 0.5},  {440.00, 0.5},  {0, 0.5},
        {0, 0.25},     {587.33, 0.5},  {698.46, 0.25}, {880.00, 0.5},  {783.99, 0.25}, {698.46, 0.25},
        {659.25, 0.75},{523.25, 0.25}, {659.25, 0.5},  {587.33, 0.25}, {523.25, 0.25},
        {493.88, 0.5}, {493.88, 0.25}, {523.25, 0.25}, {587.33, 0.5},  {659.25, 0.5},
        {523.25, 0.5}, {440.00, 0.5},  {440.00, 0.5},  {0, 0.5},
    };
    float total_dur = 0;
    for (int i = 0; i < NOTES_LEN; i++) {
        total_dur += NOTES[i][1];
    }

    size_t data_len = (size_t)(SAMPLES * total_dur * CHANNELS);
    uint32_t data_len_bytes = data_len * sizeof(int16_t);
    int16_t* data = (int16_t*) malloc(data_len_bytes);
    generate_pcm16_notes(data, data_len, SAMPLES, CHANNELS, NOTES, NOTES_LEN, amplitude);
   
    fsize += 36;
    fsize += data_len_bytes;

    // RIFF chunk
    fwrite(WAV_RIFF, sizeof(uint8_t), 4, audiofp);
    fwrite(&fsize, sizeof(uint32_t), 1, audiofp);
    fwrite(WAV_WAVE, sizeof(uint8_t), 4, audiofp);

    // Data format chunk
    fwrite(WAV_FMT_, sizeof(uint8_t), 4, audiofp);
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
