#include <Arduino.h>
#include <esp_timer.h>
#include "drivers/sound.h"
#include "config/board.h"

static constexpr bool enabled() { return PIN_BUZZER >= 0; }

static bool beeping = false;
static uint32_t beepEnd;                    // millis() when it ends

static SoundSource source = nullptr;
static SemaphoreHandle_t sourceLock;        // held while the timer is using `source` and the pin
static esp_timer_handle_t sourceTimer;

static void pinTone(uint16_t hz, uint16_t duty = SOUND_LOUD)
{
  static uint16_t lastHz = 0;
  if (hz == 0)
    duty = 0;
  else if (hz != lastHz)
  {
    ledcWriteTone(PIN_BUZZER, hz);
    lastHz = hz;
  }
  ledcWrite(PIN_BUZZER, duty);
}

static void sourceTick(void *)
{
  xSemaphoreTake(sourceLock, portMAX_DELAY);
  if (source)
  {
    const SoundOut out = source();
    pinTone(out.hz, out.duty);
  }
  xSemaphoreGive(sourceLock);
}

void soundBegin()
{
  if (!enabled())
    return;
  ledcAttach(PIN_BUZZER, 1000, 10);         // 10 bits: duty is of 1024
  pinTone(0);
  sourceLock = xSemaphoreCreateMutex();
  esp_timer_create_args_t args = {};
  args.callback = sourceTick;
  args.name = "sound";
  args.skip_unhandled_events = true;
  esp_timer_create(&args, &sourceTimer);
}

void soundSource(SoundSource s)
{
  if (!enabled() || s == source)
    return;
  beeping = false;
  xSemaphoreTake(sourceLock, portMAX_DELAY);
  const bool wasOn = source;
  source = s;
  pinTone(0);
  xSemaphoreGive(sourceLock);
  if (s && !wasOn)
    esp_timer_start_periodic(sourceTimer, SOUND_TICK_MS * 1000);
  else if (!s)
    esp_timer_stop(sourceTimer);
}

void soundTone(uint16_t hz, uint16_t ms)
{
  if (!enabled() || source)
    return;
  pinTone(hz);
  beeping = true;
  beepEnd = millis() + ms;
}

void soundUpdate()
{
  if (!beeping || (int32_t)(millis() - beepEnd) < 0)
    return;
  pinTone(0);
  beeping = false;
}
