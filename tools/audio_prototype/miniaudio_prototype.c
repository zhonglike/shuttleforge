// WEFTFORGE M7 audio backend evaluation D2 prototype
// (WF-M7-BATCH3-REVIEW-001: miniaudio approved into
// dependency evaluation D1-D6 only; NOT merged into the
// mainline, Null backend retained, not in shipping
// default path).
//
// Isolated prototype: exercises the pinned miniaudio
// 0.11.26 single header with the null backend (no audio
// device required) + WAV decode from memory. Build via
// build_prototype.sh, which downloads the pinned header
// and verifies its SHA-256 before compiling.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ma_uint64 g_frames_rendered = 0;

static void data_callback(ma_device* device, void* output, const void* input,
                          ma_uint32 frame_count) {
  (void)device;
  (void)input;
  memset(output, 0, frame_count * 2 * sizeof(float));
  g_frames_rendered += frame_count;
}

int main(void) {
  printf("miniaudio version: %s\n", ma_version_string());

  // Null-backend device: proves device/config/callback
  // path without hardware (real device playback remains
  // NOT VERIFIED).
  ma_backend backends[] = {ma_backend_null};
  ma_context context;
  if (ma_context_init(backends, 1, NULL, &context) != MA_SUCCESS) {
    printf("FAIL context init\n");
    return 1;
  }
  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format = ma_format_f32;
  config.playback.channels = 2;
  config.sampleRate = 48000;
  config.dataCallback = data_callback;
  ma_device device;
  if (ma_device_init(&context, &config, &device) != MA_SUCCESS) {
    printf("FAIL device init\n");
    ma_context_uninit(&context);
    return 1;
  }
  if (ma_device_start(&device) != MA_SUCCESS) {
    printf("FAIL device start\n");
    ma_device_uninit(&device);
    ma_context_uninit(&context);
    return 1;
  }
  ma_sleep(120);
  ma_device_uninit(&device);
  ma_context_uninit(&context);
  printf("null-backend frames rendered: %llu\n",
         (unsigned long long)g_frames_rendered);
  if (g_frames_rendered == 0) {
    printf("FAIL no frames rendered\n");
    return 1;
  }

  // WAV decode from memory: synthesize 0.1 s 440 Hz s16
  // mono WAV in memory, decode via ma_decoder.
  const int sample_rate = 48000;
  const int frames = 4800;
  const int data_bytes = frames * 2;
  unsigned char* wav = (unsigned char*)malloc(44 + data_bytes);
  memcpy(wav, "RIFF", 4);
  *(ma_uint32*)(wav + 4) = 36 + data_bytes;
  memcpy(wav + 8, "WAVEfmt ", 8);
  *(ma_uint32*)(wav + 16) = 16;
  *(ma_uint16*)(wav + 20) = 1;  // PCM
  *(ma_uint16*)(wav + 22) = 1;  // mono
  *(ma_uint32*)(wav + 24) = sample_rate;
  *(ma_uint32*)(wav + 28) = sample_rate * 2;
  *(ma_uint16*)(wav + 32) = 2;
  *(ma_uint16*)(wav + 34) = 16;
  memcpy(wav + 36, "data", 4);
  *(ma_uint32*)(wav + 40) = data_bytes;
  for (int i = 0; i < frames; ++i) {
    double t = (double)i / sample_rate;
    short sample = (short)(sin(2 * 3.14159265358979 * 440 * t) * 16000);
    memcpy(wav + 44 + i * 2, &sample, 2);
  }
  ma_decoder_config decoder_config =
      ma_decoder_config_init(ma_format_f32, 1, 48000);
  ma_decoder decoder;
  if (ma_decoder_init_memory(wav, 44 + data_bytes, &decoder_config,
                             &decoder) !=
      MA_SUCCESS) {
    printf("FAIL decoder init\n");
    free(wav);
    return 1;
  }
  float pcm[4800];
  ma_uint64 read = 0;
  ma_result result = ma_decoder_read_pcm_frames(&decoder, pcm, 4800, &read);
  printf("decoder: channels=%u sampleRate=%u frames_read=%llu peak=%.3f\n",
         decoder.outputChannels, decoder.outputSampleRate,
         (unsigned long long)read, fabs(pcm[27]));
  ma_decoder_uninit(&decoder);
  free(wav);
  if (result != MA_SUCCESS || read != 4800) {
    printf("FAIL decode\n");
    return 1;
  }
  printf("PROTOTYPE_OK\n");
  return 0;
}
