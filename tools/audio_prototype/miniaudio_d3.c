// WEFTFORGE M7 miniaudio D3 isolated validation
// (WF-M7-BATCH4-REVIEW-001: D3 real-device backend
// validation approved; NOT merged into mainline, not in
// shipping default, Null backend retained).
//
// VM has ALSA/PulseAudio libraries but no /dev/snd:
// real playback is NOT VERIFIED here. This validates
// backend context init, device enumeration, named
// failure paths without hardware, format configs,
// start/stop, and resource-release cycles.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <stdio.h>
#include <string.h>

static ma_uint64 g_frames = 0;
static void cb(ma_device* d, void* out, const void* in, ma_uint32 n) {
  (void)in;
  // Bytes per frame from the actual device config: the
  // format matrix varies format/channels (a fixed 2ch f32
  // memset here corrupted the heap, found 2026-12-12).
  memset(out, 0,
         n * ma_get_bytes_per_frame(d->playback.format,
                                    d->playback.channels));
  g_frames += n;
}

static void probe_backend(ma_backend backend, const char* name) {
  ma_context ctx;
  ma_result r = ma_context_init(&backend, 1, NULL, &ctx);
  printf("backend %s: context_init=%d", name, (int)r);
  if (r != MA_SUCCESS) { printf(" (named failure, no crash)\n"); return; }
  ma_device_info* playback = NULL;
  ma_uint32 playback_count = 0;
  ma_device_info* capture = NULL;
  ma_uint32 capture_count = 0;
  r = ma_context_get_devices(&ctx, &playback, &playback_count,
                             &capture, &capture_count);
  printf(" get_devices=%d playback=%u capture=%u", (int)r,
         playback_count, capture_count);
  for (ma_uint32 i = 0; i < playback_count; ++i)
    printf(" playback[%u]=\"%s\"%s", i, playback[i].name,
           playback[i].isDefault ? " (default)" : "");
  // Attempt default playback device: without hardware
  // this must fail by name, never crash or hang.
  ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
  cfg.playback.format = ma_format_f32;
  cfg.playback.channels = 2;
  cfg.sampleRate = 48000;
  cfg.dataCallback = cb;
  ma_device dev;
  r = ma_device_init(&ctx, &cfg, &dev);
  printf(" default_device_init=%d", (int)r);
  if (r == MA_SUCCESS) {
    printf(" start=%d", (int)ma_device_start(&dev));
    ma_sleep(500);
    printf(" stop=%d frames=%llu", (int)ma_device_stop(&dev),
           (unsigned long long)g_frames);
    ma_device_uninit(&dev);
  }
  printf("\n");
  ma_context_uninit(&ctx);
}

int main(int argc, char** argv) {
  printf("miniaudio version: %s\n", ma_version_string());
  // One backend per process: a backend crash (observed:
  // jack double-free without a jack server, 2026-12-12)
  // must not mask the other backends' results.
  const char* which = argc > 1 ? argv[1] : "all";
  if (strcmp(which, "alsa") == 0) { probe_backend(ma_backend_alsa, "alsa"); return 0; }
  if (strcmp(which, "pulseaudio") == 0) { probe_backend(ma_backend_pulseaudio, "pulseaudio"); return 0; }
  if (strcmp(which, "jack") == 0) { probe_backend(ma_backend_jack, "jack"); return 0; }
  if (strcmp(which, "wasapi") == 0) { probe_backend(ma_backend_wasapi, "wasapi"); return 0; }
  if (strcmp(which, "dsound") == 0) { probe_backend(ma_backend_dsound, "dsound"); return 0; }
  if (strcmp(which, "winmm") == 0) { probe_backend(ma_backend_winmm, "winmm"); return 0; }
  probe_backend(ma_backend_null, "null");

  // Format/channel/rate config matrix on null backend.
  ma_backend null_backend = ma_backend_null;
  ma_context ctx;
  if (ma_context_init(&null_backend, 1, NULL, &ctx) != MA_SUCCESS) {
    printf("FAIL null context\n");
    return 1;
  }
  const ma_format formats[] = {ma_format_f32, ma_format_s16, ma_format_s24};
  const ma_uint32 channels[] = {1, 2, 6};
  const ma_uint32 rates[] = {44100, 48000, 96000};
  int ok = 0, total = 0;
  for (int f = 0; f < 3; ++f)
    for (int c = 0; c < 3; ++c)
      for (int s = 0; s < 3; ++s) {
        ma_device_config cfg =
            ma_device_config_init(ma_device_type_playback);
        cfg.playback.format = formats[f];
        cfg.playback.channels = channels[c];
        cfg.sampleRate = rates[s];
        cfg.dataCallback = cb;
        ma_device dev;
        ++total;
        if (ma_device_init(&ctx, &cfg, &dev) == MA_SUCCESS) {
          if (ma_device_start(&dev) == MA_SUCCESS) {
            ma_sleep(5);
            ma_device_stop(&dev);
            ++ok;
          }
          ma_device_uninit(&dev);
        }
      }
  printf("null format matrix: %d/%d start-stop ok\n", ok, total);

  // Resource-release cycles: repeated context/device
  // init-uninit must stay stable (leak/crash smoke).
  for (int i = 0; i < 50; ++i) {
    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate = 48000;
    cfg.dataCallback = cb;
    ma_device dev;
    if (ma_device_init(&ctx, &cfg, &dev) != MA_SUCCESS) {
      printf("FAIL cycle %d\n", i);
      return 1;
    }
    ma_device_start(&dev);
    ma_sleep(2);
    ma_device_uninit(&dev);
  }
  printf("release cycles: 50 ok\n");
  ma_context_uninit(&ctx);
  printf("D3_PROBE_OK (real device playback NOT VERIFIED: no /dev/snd)\n");
  return 0;
}
