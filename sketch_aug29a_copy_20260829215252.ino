#include "web_page.h"
#include "bout_info.h"
#include "device_config.h"
#include "pool_config.h"
#include "DisplayBoutProtocol.h"
#include "MatrixUartFrame.h"
#include "ESP32-HUB75-MatrixPanel-I2S-DMA.h"
#include "ESP32-VirtualMatrixPanel-I2S-DMA.h"
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <FS.h>
#include <SD_MMC.h>
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <Update.h>
#include <Preferences.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <FS.h>
#include <SD_MMC.h>
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include <new>
#include "esp_heap_caps.h"

#define PANEL_CHAIN 1
#define PANEL_VIRTUAL_ROWS 1
#define PANEL_VIRTUAL_COLS 1
#define PANEL_RES_X 128
#define PANEL_RES_Y 64

// ====================== AUDIO PINS ======================
#define SDA_PIN 47
#define SCL_PIN 48
#define AMP_EN  11

#define I2S_MCLK 12
#define I2S_BCLK 43
#define I2S_WS   38
#define I2S_DOUT 21

#define AUDIO_SAMPLE_RATE 48000
#define ES8311_I2C_ADDR   0x18
// ========================================================

// ================= ESP32-S3 HUB75 DEFAULT PINS =================
#define R1_PIN 4
#define G1_PIN 5
#define B1_PIN 6
#define R2_PIN 7
#define G2_PIN 15
#define B2_PIN 16

#define A_PIN  18
#define B_PIN  8
#define C_PIN  3
#define D_PIN  42
#define E_PIN  9 

#define LAT_PIN 40
#define OE_PIN  2
#define CLK_PIN 41
// ===============================================================

MatrixPanel_I2S_DMA *dma_hardware = nullptr;
VirtualMatrixPanel *dma_display = nullptr;
static i2s_chan_handle_t tx_chan = NULL;

static TaskHandle_t audioTaskHandle = NULL;
HardwareSerial WiredSerial(1);
static volatile bool shouldBuzzerBeOn = false;
static volatile bool otaInProgress = false;
static volatile bool otaRebootPending = false;
static unsigned long otaRebootAt = 0;
static uint8_t matrixBrightness = 255;

struct VoiceClip {
    const char *name;
    const char *path;
    int16_t *samples;
    size_t sampleCount; // total mono 16-bit samples at 16kHz
    uint32_t sampleRate;
    uint16_t channels;
};

static VoiceClip voiceClips[] = {
    {"engarde", "/voice/engarde.wav", nullptr, 0, 16000, 1},
    {"prets",   "/voice/prets.wav",   nullptr, 0, 16000, 1},
    {"allez",   "/voice/allez.wav",   nullptr, 0, 16000, 1},
    {"halte",   "/voice/halte.wav",   nullptr, 0, 16000, 1}
};
static constexpr size_t VOICE_CLIP_COUNT = sizeof(voiceClips) / sizeof(voiceClips[0]);
static volatile int activeVoiceIdx = -1;
static volatile size_t activeVoicePos = 0;
static volatile bool voiceSeqActive = false;
static uint8_t voiceSeqStep = 0;
static unsigned long voiceSeqNextMs = 0;
static File voiceUploadFile;
static String voiceUploadTargetPath;
static bool voiceUploadOk = false;
static volatile uint32_t playToneFreq = 1000;

enum MessageType_t { EVENT, HEARTBEAT, PAIRING_REQUEST };
typedef struct struct_message {
    MessageType_t type;
    uint32_t event;
    int piste_ID;
    long messagenumber;
} struct_message;

#define MAIN_TYPE_MASK          0xFF000000
#define EVENT_LIGHTS            0x00000000
#define EVENT_TIMER             0x01000000
#define EVENT_ROUND             0x02000000
#define EVENT_WEAPON            0x04000000
#define EVENT_UI_INPUT          0x06000000
#define EVENT_SCORE_LEFT        0x07000000
#define EVENT_SCORE_RIGHT       0x08000000
#define EVENT_PRIO              0x09000000
#define EVENT_YELLOW_CARD_LEFT  0x0A000000
#define EVENT_YELLOW_CARD_RIGHT 0x0B000000
#define EVENT_RED_CARD_LEFT     0x0C000000
#define EVENT_RED_CARD_RIGHT    0x0D000000
#define EVENT_P_CARD            0x12000000
#define EVENT_UW2F_TIMER        0x13000000
#define EVENT_TIMER_STATE       0x10000000
#define EVENT_OVERTIME_RESULT   0x23000000
#define EVENT_STATE_CHANGED     0x40000000
#define EVENT_MATRIX_STUDENT_COUNTER 0x50000000
#define MATRIX_STUDENT_COUNTER_MODE_MASK 0x00800000
#define MATRIX_AUTO_EPEE_SCORE_MODE_MASK 0x00400000
#define MATRIX_STUDENT_COUNTER_SIDE_MASK 0x000003FF

#define EVENT_WS2812_AUTOREF_MODE          0x08060003
#define EVENT_WS2812_ENGARDE_PRETS_ALLEZ   0x08060000
#define EVENT_WS2812_WARNING               0x08060001
#define EVENT_MATRIX_ALLEZ                  0x080A0000

#define WEAPON_MASK_FOIL        0x00000001
#define WEAPON_MASK_EPEE        0x00000002
#define WEAPON_MASK_SABRE       0x00000004
#define WEAPON_MASK_UNKNOWN     0x00000008

#define UI_INPUT_BUZZ           0x00000018
#define UI_INPUT_AUTOREF        0x0000001F
#define EVENT_TOGGLE_BUZZER     0x14000000

Preferences preferences;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
DeviceConfig deviceConfig;
PoolConfig poolConfig;

int target_piste_ID = 1;

bool isSequenceActive = false;
unsigned long sequenceStartTime = 0;
bool sequenceBuzzerSounded = false;
unsigned long allezUntilMs = 0;

// ================= BOUT & FENCER SCHEDULE =================
const Bout boutSchedule[] = {
    {1, "SMITH", "JOHNSON"},
    {2, "WILLIAMS", "BROWN"},
    {3, "JONES", "GARCIA"},
    {4, "MILLER", "DAVIS"},
    {5, "RODRIGUEZ", "MARTINEZ"}
};
const size_t TOTAL_BOUTS = sizeof(boutSchedule) / sizeof(boutSchedule[0]);
size_t currentBoutIndex = 0;
bool boutFinishedHandled = false;
// ==========================================================

struct PisteState {
    uint8_t leftScore = 0, rightScore = 0;
    uint8_t min = 3, sec = 0, hund = 0, round = 1, totalRounds = 3;
    bool leftLight = false, rightLight = false;
    bool leftWhite = false, rightWhite = false;
    uint8_t leftYellow = 0, rightYellow = 0, leftRed = 0, rightRed = 0;
    uint8_t leftP = 0, rightP = 0;
    uint8_t prioState = 0;
    uint8_t overtimeResult = 0;
    uint8_t overtimeResultBout = 0;
    uint8_t weapon = WEAPON_MASK_EPEE;
    
    uint8_t boutNumber = 1;
    char stageLabel[8] = "POOL";
    char fencerLeft[32] = "SMITH";
    char fencerRight[32] = "JOHNSON";
};
PisteState state;

volatile uint8_t vLeftScore = 0, vRightScore = 0;
volatile uint8_t vMin = 3, vSec = 0, vHund = 0, vRound = 1, vTotalRounds = 3;
volatile bool vLeftLight = false, vRightLight = false;
volatile bool vLeftWhite = false, vRightWhite = false;
volatile uint8_t vLeftYellow = 0, vRightYellow = 0, vLeftRed = 0, vRightRed = 0;
volatile uint8_t vLeftP = 0, vRightP = 0;
volatile uint8_t vPrioState = 0;
volatile uint8_t vOvertimeResult = 0;
volatile uint8_t vOvertimeResultBout = 0;
volatile uint8_t vWeapon = WEAPON_MASK_EPEE;
volatile bool vStudentCounterMode = false;
volatile uint16_t vStudentHitsLeft = 0, vStudentHitsRight = 0;
volatile bool vAutoEpeeScoreMode = false;

volatile bool isClockRunning = false;
volatile bool dataChanged = true;
volatile bool uw2fActive = false;
volatile uint16_t vUw2fSeconds = 0;

uint32_t timerAnchorMs = 180000;
unsigned long timerAnchorAt = 0;
bool timerAnchorRunning = false;
bool timerAnchorInitialized = false;

volatile bool remoteBuzzerTriggered = false;
volatile uint32_t remoteBuzzerFreq = 1000;
volatile uint32_t remoteBuzzerDuration = 0;

uint32_t localNonCombatSeconds = 0;
uint8_t lastTrackedSeconds = 255, lastTrackedMinutes = 255;
unsigned long lastDisplayRefreshTime = 0;
unsigned long lastWsBroadcastTime = 0;
bool isPeerRegistered = false;
long lastEventMessageNumber = -1;
portMUX_TYPE messageFilterMux = portMUX_INITIALIZER_UNLOCKED;
static_assert(sizeof(struct_message) == 16, "Unexpected scoring packet size");
MatrixUartFrameParser uartParser;
char remoteLeftName[32] = {};
char remoteRightName[32] = {};
uint8_t remoteNamesPresent = 0;
uint32_t remoteNamesPiste = 0;
uint32_t remoteNamesReceivedAt = 0;
bool remoteNamesReceived = false;

uint8_t lastSettledPrio = 0;
unsigned long prioAnimStartTime = 0;
const unsigned long PRIO_ANIM_DURATION = 1500;

uint16_t ColorBlack, ColorRed, ColorGreen, ColorWhite, ColorYellow, ColorOrange, ColorCyan, ColorBlue;
static constexpr char POOL_SESSION_PATH[] = "/pool-session.json";
static constexpr char POOL_SESSION_TEMP_PATH[] = "/pool-session.tmp";
static constexpr char POOL_SESSION_BACKUP_PATH[] = "/pool-session.bak";
static constexpr size_t MAX_POOL_SESSION_BYTES = 128 * 1024;
static bool sdCardReady = false;

struct PoolSessionUpload {
    File file;
    size_t expected = 0;
    size_t received = 0;
    int errorCode = 0;
    bool complete = false;
};

static bool initializeSdCard() {
    constexpr int sdClockPin = 1;
    constexpr int sdCommandPin = 44;
    constexpr int sdData0Pin = 17;

    pinMode(sdData0Pin, INPUT_PULLUP);
    if (!SD_MMC.setPins(sdClockPin, sdCommandPin, sdData0Pin)) {
        Serial.println("[SD] Could not configure SD_MMC pins");
        return false;
    }
    if (!SD_MMC.begin("/sdcard", true, false)) {
        Serial.println("[SD] Card mount failed (not formatting)");
        return false;
    }

    const uint8_t cardType = SD_MMC.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("[SD] No card detected");
        SD_MMC.end();
        return false;
    }

    const char *typeName = cardType == CARD_MMC ? "MMC" :
                           cardType == CARD_SD ? "SDSC" :
                           cardType == CARD_SDHC ? "SDHC" : "unknown";
    Serial.printf("[SD] Mounted %s, %llu MB\n", typeName,
                  static_cast<unsigned long long>(SD_MMC.cardSize() / (1024ULL * 1024ULL)));
    return true;
}

bool acceptEventMessageNumber(long messageNumber) {
    bool accept = false;
    portENTER_CRITICAL(&messageFilterMux);

    // The host counter restarts near zero after reboot. Do not accept delayed
    // old packets as a new session, except for an unmistakable low reset value.
    if (lastEventMessageNumber >= 0 &&
        messageNumber <= lastEventMessageNumber &&
        (lastEventMessageNumber - messageNumber) <= 8) {
        accept = false;
    } else if (lastEventMessageNumber > 32 && messageNumber <= 2) {
        lastEventMessageNumber = messageNumber;
        accept = true;
    } else if (lastEventMessageNumber >= 0 &&
               messageNumber < lastEventMessageNumber) {
        accept = false;
    } else {
        lastEventMessageNumber = messageNumber;
        accept = true;
    }

    portEXIT_CRITICAL(&messageFilterMux);
    return accept;
}

void loadBoutInfo(size_t index) {
    if (index >= TOTAL_BOUTS) return;
    currentBoutIndex = index;
    state.boutNumber = boutSchedule[index].boutNumber;
    strncpy(state.fencerLeft, boutSchedule[index].fencerLeft, sizeof(state.fencerLeft) - 1);
    strncpy(state.fencerRight, boutSchedule[index].fencerRight, sizeof(state.fencerRight) - 1);
    state.fencerLeft[sizeof(state.fencerLeft) - 1] = '\0';
    state.fencerRight[sizeof(state.fencerRight) - 1] = '\0';
    dataChanged = true;
}

void advanceToNextBout() {
    if (currentBoutIndex + 1 < TOTAL_BOUTS) {
        loadBoutInfo(currentBoutIndex + 1);
    }
}

void writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(ES8311_I2C_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

void initES8311() {
    writeReg(0x00, 0x1F);
    delay(20);
    writeReg(0x00, 0x00);
    writeReg(0x00, 0x80);
    writeReg(0x01, 0x3F);
    // 48 kHz @ MCLK=12.288 MHz (256 * 48000) matching es8311.cpp coeff_div
    writeReg(0x02, 0x00);
    writeReg(0x03, 0x10);
    writeReg(0x04, 0x10);
    writeReg(0x05, 0x00);
    writeReg(0x06, 0x03);
    writeReg(0x07, 0x00);
    writeReg(0x08, 0xFF);
    writeReg(0x09, 0x0C);
    writeReg(0x0A, 0x0C);
    writeReg(0x0B, 0x00); writeReg(0x0C, 0x00);
    writeReg(0x0D, 0x01); writeReg(0x0E, 0x02);
    writeReg(0x10, 0x1F); writeReg(0x11, 0x7F);
    writeReg(0x12, 0x00); writeReg(0x13, 0x10);
    writeReg(0x14, 0x1A); writeReg(0x15, 0x40);
    writeReg(0x16, 0x24); writeReg(0x17, 0xBF);
    writeReg(0x1B, 0x0A); writeReg(0x1C, 0x6A);
    writeReg(0x32, 0xBF); // 0 dB DAC volume (0xFF was +32 dB clipping)
    writeReg(0x37, 0x08);
    writeReg(0x44, 58);
}

static void freeVoiceClip(VoiceClip &clip) {
    if (clip.samples != nullptr) {
        heap_caps_free(clip.samples);
        clip.samples = nullptr;
    }
    clip.sampleCount = 0;
}

static bool loadVoiceClipFromSd(VoiceClip &clip) {
    freeVoiceClip(clip);
    if (!sdCardReady || !SD_MMC.exists(clip.path)) return false;

    File f = SD_MMC.open(clip.path, FILE_READ);
    if (!f) return false;
    size_t fileSize = f.size();
    if (fileSize < 44) { f.close(); return false; }

    uint8_t hdr[12];
    if (f.read(hdr, 12) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
        f.close();
        return false;
    }

    uint16_t audioFmt = 0, channels = 1, bitsPerSample = 16;
    uint32_t sampleRate = 16000, dataOffset = 0, dataSize = 0;

    while (f.available()) {
        uint8_t ch[8];
        if (f.read(ch, 8) != 8) break;
        uint32_t csz = (uint32_t)ch[4] | ((uint32_t)ch[5] << 8) | ((uint32_t)ch[6] << 16) | ((uint32_t)ch[7] << 24);
        if (memcmp(ch, "fmt ", 4) == 0 && csz >= 16) {
            uint8_t fmt[16];
            if (f.read(fmt, 16) != 16) break;
            audioFmt = (uint16_t)fmt[0] | ((uint16_t)fmt[1] << 8);
            channels = (uint16_t)fmt[2] | ((uint16_t)fmt[3] << 8);
            sampleRate = (uint32_t)fmt[4] | ((uint32_t)fmt[5] << 8) | ((uint32_t)fmt[6] << 16) | ((uint32_t)fmt[7] << 24);
            bitsPerSample = (uint16_t)fmt[14] | ((uint16_t)fmt[15] << 8);
            if (csz > 16) f.seek(f.position() + (csz - 16));
        } else if (memcmp(ch, "data", 4) == 0) {
            dataOffset = f.position();
            dataSize = csz;
            break;
        } else {
            f.seek(f.position() + csz + (csz & 1));
        }
    }

    if (audioFmt != 1 || bitsPerSample != 16 || (channels != 1 && channels != 2) ||
        sampleRate < 8000 || sampleRate > 48000 || dataSize < 2 || dataSize > 2 * 1024 * 1024) {
        f.close();
        Serial.printf("[VOICE] Unsupported WAV %s (fmt=%u ch=%u bits=%u sr=%lu)\n",
                      clip.path, audioFmt, channels, bitsPerSample, (unsigned long)sampleRate);
        return false;
    }

    size_t frameCount = dataSize / (channels * 2);
    int16_t *buf = static_cast<int16_t *>(heap_caps_malloc(frameCount * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (buf == nullptr) {
        buf = static_cast<int16_t *>(malloc(frameCount * sizeof(int16_t)));
    }
    if (buf == nullptr) {
        f.close();
        Serial.printf("[VOICE] OOM loading %s (%u bytes)\n", clip.path, (unsigned)dataSize);
        return false;
    }

    f.seek(dataOffset);
    if (channels == 1) {
        f.read(reinterpret_cast<uint8_t *>(buf), frameCount * 2);
    } else {
        int16_t pair[256];
        size_t outIdx = 0;
        while (outIdx < frameCount) {
            size_t chunk = frameCount - outIdx;
            if (chunk > 128) chunk = 128;
            f.read(reinterpret_cast<uint8_t *>(pair), chunk * 4);
            for (size_t i = 0; i < chunk; ++i) {
                buf[outIdx++] = (int16_t)(((int32_t)pair[i * 2] + (int32_t)pair[i * 2 + 1]) / 2);
            }
        }
    }
    f.close();

    clip.samples = buf;
    clip.sampleCount = frameCount;
    clip.sampleRate = sampleRate;
    clip.channels = 1;
    Serial.printf("[VOICE] Loaded %s (%u samples @ %lu Hz)\n",
                  clip.path, (unsigned)frameCount, (unsigned long)sampleRate);
    return true;
}

static void loadAllVoiceClips() {
    if (!sdCardReady) return;
    if (!SD_MMC.exists("/voice")) {
        SD_MMC.mkdir("/voice");
    }
    for (size_t i = 0; i < VOICE_CLIP_COUNT; ++i) {
        loadVoiceClipFromSd(voiceClips[i]);
    }
}

static int findVoiceClipIndex(const String &name) {
    for (size_t i = 0; i < VOICE_CLIP_COUNT; ++i) {
        if (name.equalsIgnoreCase(voiceClips[i].name)) return (int)i;
    }
    return -1;
}

static bool playVoiceClipByName(const String &name) {
    int idx = findVoiceClipIndex(name);
    if (idx < 0 || voiceClips[idx].samples == nullptr || voiceClips[idx].sampleCount == 0) {
        return false;
    }
    activeVoicePos = 0;
    activeVoiceIdx = idx;
    return true;
}

void audio_render_task(void *pvParameters) {
    static int16_t audio_buf[128 * 2];
    float phase = 0.0f;
    double voiceFracPos = 0.0;
    int lastVoiceIdx = -1;
    bool ampEnabled = false;

    uint32_t voiceStartMs = 0;
    while (true) {
        if (shouldBuzzerBeOn) {
            activeVoiceIdx = -1;
            lastVoiceIdx = -1;
            if (!ampEnabled) {
                digitalWrite(AMP_EN, HIGH);
                ampEnabled = true;
            }
            uint32_t freq = playToneFreq;
            for (size_t i = 0; i < 128; i++) {
                float saw_value = (phase / PI) - 1.0f;
                int16_t s = (int16_t)(saw_value * 12000);
                audio_buf[i * 2]     = s;
                audio_buf[i * 2 + 1] = s;
                phase += 2.0f * PI * (float)freq / (float)AUDIO_SAMPLE_RATE;
                if (phase >= 2.0f * PI) phase -= 2.0f * PI;
            }
            size_t written;
            i2s_channel_write(tx_chan, audio_buf, sizeof(audio_buf), &written, portMAX_DELAY);
            continue;
        }

        int vIdx = activeVoiceIdx;
        if (vIdx >= 0 && vIdx < (int)VOICE_CLIP_COUNT && voiceClips[vIdx].samples != nullptr) {
            if (vIdx != lastVoiceIdx || activeVoicePos == 0) {
                voiceFracPos = 0.0;
                lastVoiceIdx = vIdx;
                activeVoicePos = 1;
                voiceStartMs = millis();
                if (!ampEnabled) {
                    digitalWrite(AMP_EN, HIGH);
                    ampEnabled = true;
                    // Speaker amp needs ~220ms to wake from shutdown before first syllable
                    memset(audio_buf, 0, sizeof(audio_buf));
                    size_t w0;
                    for (int k = 0; k < 85; k++) {
                        i2s_channel_write(tx_chan, audio_buf, sizeof(audio_buf), &w0, portMAX_DELAY);
                    }
                }
            }
            const VoiceClip &clip = voiceClips[vIdx];
            double step = (double)clip.sampleRate / (double)AUDIO_SAMPLE_RATE;
            bool finished = false;
            for (size_t i = 0; i < 128; i++) {
                size_t idx = (size_t)voiceFracPos;
                int16_t s = 0;
                if (idx < clip.sampleCount) {
                    double frac = voiceFracPos - (double)idx;
                    int32_t s0 = clip.samples[idx];
                    int32_t s1 = (idx + 1 < clip.sampleCount) ? clip.samples[idx + 1] : s0;
                    s = (int16_t)(s0 + (int32_t)((s1 - s0) * frac));
                    voiceFracPos += step;
                } else {
                    finished = true;
                }
                audio_buf[i * 2]     = s;
                audio_buf[i * 2 + 1] = s;
            }
            size_t written;
            i2s_channel_write(tx_chan, audio_buf, sizeof(audio_buf), &written, portMAX_DELAY);
            if (finished) {
                memset(audio_buf, 0, sizeof(audio_buf));
                size_t w1;
                for (int k = 0; k < 10; k++) {
                    i2s_channel_write(tx_chan, audio_buf, sizeof(audio_buf), &w1, portMAX_DELAY);
                }
                Serial.printf("[VOICE] Finished %s in %lu ms\n",
                              clip.name, (unsigned long)(millis() - voiceStartMs));
                activeVoiceIdx = -1;
                lastVoiceIdx = -1;
            }
            continue;
        }

        if (ampEnabled) {
            digitalWrite(AMP_EN, LOW);
            ampEnabled = false;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setHardwareBuzzerState(uint32_t freq, bool on) {
    Serial.printf("[AUDIO] %s freq=%lu\n", on ? "ON" : "OFF", (unsigned long)freq);
    if (on) {
        playToneFreq = freq;
        shouldBuzzerBeOn = true;
    } else {
        shouldBuzzerBeOn = false;
    }
}

void triggerManualBuzzer(uint32_t freq, uint32_t duration) {
    remoteBuzzerFreq = freq;
    remoteBuzzerDuration = duration;
    remoteBuzzerTriggered = true;
    setHardwareBuzzerState(freq, true);
}

void setupAudio() {
    pinMode(AMP_EN, OUTPUT);
    digitalWrite(AMP_EN, LOW);

    Wire.begin(SDA_PIN, SCL_PIN);
    initES8311();

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 6;
    chan_cfg.dma_frame_num = 256;
    i2s_new_channel(&chan_cfg, &tx_chan, NULL);

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = (gpio_num_t)I2S_MCLK,
            .bclk = (gpio_num_t)I2S_BCLK,
            .ws   = (gpio_num_t)I2S_WS,
            .dout = (gpio_num_t)I2S_DOUT,
            .din  = GPIO_NUM_NC
        }
    };

    i2s_channel_init_std_mode(tx_chan, &std_cfg);
    i2s_channel_enable(tx_chan);

    xTaskCreatePinnedToCore(audio_render_task, "AudioTask", 4096, NULL, 3, &audioTaskHandle, 0);
}

void broadcastStateWebSocket() {
    if (ws.count() == 0) return;

    String json = "{";
    json += "\"piste\":" + String(target_piste_ID) + ",";
    json += "\"leftScore\":" + String(state.leftScore) + ",";
    json += "\"rightScore\":" + String(state.rightScore) + ",";
    json += "\"min\":" + String(state.min) + ",";
    json += "\"sec\":" + String(state.sec) + ",";
    json += "\"hund\":" + String(state.hund) + ",";
    json += "\"round\":" + String(state.round) + ",";
    json += "\"totalRounds\":" + String(state.totalRounds) + ",";
    json += "\"overtimeResult\":" + String(state.overtimeResult) + ",";
    json += "\"overtimeResultBout\":" + String(state.overtimeResultBout) + ",";
    json += "\"studentCounterMode\":" + String(vStudentCounterMode ? "true" : "false") + ",";
    json += "\"autoEpeeScoreMode\":" + String(vAutoEpeeScoreMode ? "true" : "false") + ",";
    json += "\"leftLight\":" + String(state.leftLight ? "true" : "false") + ",";
    json += "\"rightLight\":" + String(state.rightLight ? "true" : "false") + ",";
    json += "\"leftWhite\":" + String(state.leftWhite ? "true" : "false") + ",";
    json += "\"rightWhite\":" + String(state.rightWhite ? "true" : "false") + ",";
    json += "\"weapon\":\"" + String(state.weapon == WEAPON_MASK_FOIL ? "FOIL" : (state.weapon == WEAPON_MASK_SABRE ? "SABRE" : "EPEE")) + "\",";
    json += "\"bout\":" + String(state.boutNumber) + ",";
    json += "\"fencerLeft\":\"" + String(state.fencerLeft) + "\",";
    json += "\"fencerRight\":\"" + String(state.fencerRight) + "\"";
    json += "}";

    ws.textAll(json);
}

void applyBoutDisplayInfo(uint8_t boutNumber, const String &stageName, const String &leftName, const String &rightName) {
    Serial.printf("[BOUT] %s #%u: %s vs %s\n", stageName.c_str(), boutNumber,
                  leftName.c_str(), rightName.c_str());
    state.boutNumber = boutNumber;
    strncpy(state.stageLabel, stageName.c_str(), sizeof(state.stageLabel) - 1);
    state.stageLabel[sizeof(state.stageLabel) - 1] = '\0';
    strncpy(state.fencerLeft, leftName.c_str(), sizeof(state.fencerLeft) - 1);
    strncpy(state.fencerRight, rightName.c_str(), sizeof(state.fencerRight) - 1);
    state.fencerLeft[sizeof(state.fencerLeft) - 1] = '\0';
    state.fencerRight[sizeof(state.fencerRight) - 1] = '\0';
    dataChanged = true;
}

void connectToFsm() {
    Preferences networkPreferences;
    networkPreferences.begin("fencing", true);
    String password = networkPreferences.getString("fsm_password", "01041967");
    networkPreferences.end();

    char ssid[16];
    snprintf(ssid, sizeof(ssid), "Piste_%03d", target_piste_ID);
    WiFi.disconnect(false, false);
    if (!WiFi.config(IPAddress(192, 168, 4, 254), IPAddress(192, 168, 4, 1),
                     IPAddress(255, 255, 255, 0))) {
        Serial.println("[WIFI] Failed to configure FSM station address");
        return;
    }
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password.c_str());
    Serial.printf("[WIFI] Connecting to FSM %s\n", ssid);
}

bool setTargetPiste(int requestedPiste) {
    if (requestedPiste < 1 || requestedPiste > 200) {
        Serial.printf("[PISTE] Invalid piste ID %d; valid range is 1-200\n",
                      requestedPiste);
        return false;
    }

    target_piste_ID = requestedPiste;
    preferences.begin("fencing", false);
    preferences.putInt("piste_id", target_piste_ID);
    preferences.end();
    startPisteAccessPoint();
    connectToFsm();
    Serial.printf("[PISTE] Piste ID changed to %d and saved\n", target_piste_ID);
    dataChanged = true;
    return true;
}

void startPisteAccessPoint() {
    String ssid = "Fencing_Piste_";
    if (target_piste_ID < 10) ssid += '0';
    ssid += String(target_piste_ID);

    WiFi.softAPdisconnect(true);
    WiFi.softAPConfig(IPAddress(192, 168, 5, 1), IPAddress(192, 168, 5, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP(ssid.c_str(), nullptr, 11);
    Serial.printf("[WIFI] SSID=%s channel=11\n", ssid.c_str());
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        data[len] = 0;
        String message = String((char*)data);
        if (message.startsWith("SET_PISTE:")) {
            int newPiste = message.substring(10).toInt();
            setTargetPiste(newPiste);
        } else if (message.startsWith("SET_BOUT_INFO:")) {
            String payload = message.substring(String("SET_BOUT_INFO:").length());
            int stageSep = payload.indexOf('|');
            int firstSep = payload.indexOf('|', stageSep + 1);
            int secondSep = payload.indexOf('|', firstSep + 1);
            if (stageSep > 0 && firstSep > stageSep && secondSep > firstSep) {
                String stageName = payload.substring(0, stageSep);
                int boutNum = payload.substring(stageSep + 1, firstSep).toInt();
                String leftName = payload.substring(firstSep + 1, secondSep);
                String rightName = payload.substring(secondSep + 1);
                stageName.trim();
                leftName.trim();
                rightName.trim();
                if (stageName.length() == 0) stageName = "POOL";
                if (leftName.length() == 0) leftName = "TBD";
                if (rightName.length() == 0) rightName = "TBD";
                applyBoutDisplayInfo((uint8_t)max(1, boutNum), stageName, leftName, rightName);
            }
        } else if (message == "NEXT_BOUT") {
            advanceToNextBout();
        } else if (message == "BUZZ") {
            Serial.println("[WS] TRIGGER BUZZER button pressed");
            triggerManualBuzzer(1000, 500);
        }
    }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_CONNECT) {
        broadcastStateWebSocket();
    } else if (type == WS_EVT_DATA) {
        handleWebSocketMessage(arg, data, len);
    }
}

#if ESP_IDF_VERSION_MAJOR >= 5
void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *incomingData, int len) {
    const uint8_t * mac_addr = recv_info ? recv_info->src_addr : nullptr;
#else
void OnDataRecv(const uint8_t *mac_addr, const uint8_t *incomingData, int len) {
#endif
    if (len == sizeof(DisplayBout::Message)) {
        DisplayBout::Message displayMessage;
        memcpy(&displayMessage, incomingData, sizeof(displayMessage));
        if (DisplayBout::isValid(displayMessage) &&
            displayMessage.targetPisteId == target_piste_ID) {
            applyBoutDisplayInfo(displayMessage.boutId, String(displayMessage.stage),
                                 String(displayMessage.leftName),
                                 String(displayMessage.rightName));
        }
        return;
    }
    if (len != sizeof(struct_message)) return;
    struct_message msg;
    memcpy(&msg, incomingData, sizeof(msg));

    if (msg.type != EVENT) return;

    if (msg.piste_ID != target_piste_ID) return;
    if (!acceptEventMessageNumber(msg.messagenumber)) return;

    if (!isPeerRegistered && mac_addr != nullptr) {
        esp_now_peer_info_t peerInfo = {};
        memcpy(peerInfo.peer_addr, mac_addr, 6);
        peerInfo.channel = 5;
        if (esp_now_add_peer(&peerInfo) == ESP_OK) isPeerRegistered = true;
    }

    if (msg.event == EVENT_WS2812_ENGARDE_PRETS_ALLEZ || msg.event == EVENT_WS2812_WARNING) {
        vLeftLight = vRightLight = vLeftWhite = vRightWhite = false;
        isClockRunning = false;
        if (!isSequenceActive) {
            isSequenceActive = true;
            sequenceStartTime = millis();
            sequenceBuzzerSounded = false;
        }
        dataChanged = true;
        return;
    }

    if (msg.event == EVENT_MATRIX_ALLEZ) {
        allezUntilMs = millis() + 2500;
        setHardwareBuzzerState(1200, true);
        dataChanged = true;
        return;
    }

    if ((msg.event & MAIN_TYPE_MASK) == EVENT_MATRIX_STUDENT_COUNTER) {
        uint32_t counterData = msg.event & 0x00FFFFFF;
        vStudentCounterMode = (counterData & MATRIX_STUDENT_COUNTER_MODE_MASK) != 0;
        vAutoEpeeScoreMode = (counterData & MATRIX_AUTO_EPEE_SCORE_MODE_MASK) != 0;
        vStudentHitsLeft = counterData & MATRIX_STUDENT_COUNTER_SIDE_MASK;
        vStudentHitsRight = (counterData >> 10) & MATRIX_STUDENT_COUNTER_SIDE_MASK;
        dataChanged = true;
        return;
    }

    uint32_t mainType = msg.event & MAIN_TYPE_MASK;
    uint32_t subData  = msg.event & 0x00FFFFFF;

    if (mainType == EVENT_WEAPON) {
        uint8_t wp = subData & 0x0F;
        if (wp & WEAPON_MASK_EPEE) vWeapon = WEAPON_MASK_EPEE;
        else if (wp & WEAPON_MASK_FOIL) vWeapon = WEAPON_MASK_FOIL;
        else if (wp & WEAPON_MASK_SABRE) vWeapon = WEAPON_MASK_SABRE;
        else if (wp & WEAPON_MASK_UNKNOWN) vWeapon = WEAPON_MASK_UNKNOWN;
        dataChanged = true;
        return;
    }

    if (mainType == EVENT_STATE_CHANGED) {
        uint8_t parsedWeapon = (subData >> 16) & 0x0F;
        if (parsedWeapon & WEAPON_MASK_EPEE) vWeapon = WEAPON_MASK_EPEE;
        else if (parsedWeapon & WEAPON_MASK_FOIL) vWeapon = WEAPON_MASK_FOIL;
        else if (parsedWeapon & WEAPON_MASK_SABRE) vWeapon = WEAPON_MASK_SABRE;
        else if (parsedWeapon & WEAPON_MASK_UNKNOWN) vWeapon = WEAPON_MASK_UNKNOWN;
        dataChanged = true;
    }

    if (msg.event == EVENT_TOGGLE_BUZZER) {
        triggerManualBuzzer(1200, 750);
        return;
    }

    if (mainType == EVENT_UI_INPUT) {
        uint32_t uiCmd = subData & 0x000000FF;
        if (uiCmd == UI_INPUT_BUZZ) {
            triggerManualBuzzer(1000, 500);
            return;
        }
        if (uiCmd == 0x00000003 || subData == 0x00000003) {
            vLeftScore = vRightScore = 0; vMin = 3; vSec = 0; vHund = 0; vRound = 1; vTotalRounds = 3;
            vLeftLight = vRightLight = vLeftWhite = vRightWhite = false;
            vLeftYellow = vRightYellow = vLeftRed = vRightRed = vLeftP = vRightP = 0;
            vPrioState = 0;
            isClockRunning = false; uw2fActive = false; dataChanged = true;
            vUw2fSeconds = 0;
            timerAnchorMs = 180000;
            timerAnchorAt = millis();
            timerAnchorRunning = false;
            timerAnchorInitialized = true;
            isSequenceActive = false;
            boutFinishedHandled = false;
            return;
        }
    }

    if (mainType == EVENT_LIGHTS || mainType == 0x21000000 || mainType == 0x22000000) {
        isSequenceActive = false;
    }

    if (mainType == EVENT_SCORE_LEFT)   vLeftScore = subData & 0xFF;
    if (mainType == EVENT_SCORE_RIGHT)  vRightScore = subData & 0xFF;

    if (mainType == EVENT_ROUND) {
        vRound = subData & 0xFF;
        uint8_t totalBytesParsed = (subData >> 8) & 0xFF;
        if (totalBytesParsed == 1 || totalBytesParsed == 2 || totalBytesParsed == 3 || totalBytesParsed == 9) {
            vTotalRounds = totalBytesParsed;
        } else {
            if (vRound > vTotalRounds) vTotalRounds = (vRound <= 3) ? 3 : 9;
        }
    }

    if (mainType == EVENT_PRIO) vPrioState = subData & 0xFF;
    if (mainType == EVENT_OVERTIME_RESULT) {
        uint8_t result = subData & 0xFF;
        if (result != vOvertimeResult) {
            vOvertimeResultBout = result ? state.boutNumber : 0;
            vOvertimeResult = result;
        }
    }

    if (mainType == 0x21000000 || mainType == 0x22000000) {
        if (subData & 0x01) vLeftLight = true;
        if (subData & 0x04) vLeftWhite = true;
        if (subData & 0x02) vRightLight = true;
        if (subData & 0x08) vRightWhite = true;
    }

    if (mainType == EVENT_LIGHTS) {
        if (subData == 0) {
            vLeftLight = vRightLight = vLeftWhite = vRightWhite = false;
        } else {
            if (subData & 0x80) vLeftLight = true;
            if (subData & 0x04) vRightLight = true;
            if (subData & 0x40) vLeftWhite = true;
            if (subData & 0x08) vRightWhite = true;
        }
    }

    if (mainType == EVENT_YELLOW_CARD_LEFT)  vLeftYellow = subData & 0xFF;
    if (mainType == EVENT_YELLOW_CARD_RIGHT) vRightYellow = subData & 0xFF;
    if (mainType == EVENT_RED_CARD_LEFT)     vLeftRed = subData & 0xFF;
    if (mainType == EVENT_RED_CARD_RIGHT)    vRightRed = subData & 0xFF;

    if (mainType == EVENT_P_CARD) {
        vLeftP = subData & 0xFF;
        vRightP = (subData >> 8) & 0xFF;
    }

    if (mainType == EVENT_UW2F_TIMER) {
        uint8_t uw2fSeconds = (subData >> 8) & 0xFF;
        uint8_t uw2fMinutes = (subData >> 16) & 0xFF;
        vUw2fSeconds = (uint16_t)uw2fMinutes * 60U + uw2fSeconds;
        uw2fActive = vUw2fSeconds > 0;
    }

    if (mainType == EVENT_TIMER_STATE) {
        if (timerAnchorInitialized && timerAnchorRunning) {
            uint32_t elapsedMs = millis() - timerAnchorAt;
            timerAnchorMs = timerAnchorMs > elapsedMs ? timerAnchorMs - elapsedMs : 0;
        }
        isClockRunning = (subData & 0x01) != 0;
                if (!isClockRunning) {
                    timerAnchorRunning = false;
                    timerAnchorAt = millis();
                }
        if (isClockRunning) {
            timerAnchorMs = (uint32_t)vMin * 60000UL +
                            (uint32_t)vSec * 1000UL + (uint32_t)vHund * 10UL;
        }
        timerAnchorRunning = isClockRunning;
        timerAnchorAt = millis();
        timerAnchorInitialized = true;
        dataChanged = true;
        return;
    }

    if (mainType == EVENT_TIMER) {
        uint8_t h = subData & 0xFF;
        uint8_t s = (subData >> 8) & 0xFF;
        uint8_t m = (subData >> 16) & 0x0F;
        // FencingTimer uses 100 as a top-of-second sentinel while setting
        // minutes or seconds. It is not one extra second.
        if (h > 99) h = 0;
        uint32_t receivedMs = (uint32_t)m * 60000UL +
                              (uint32_t)s * 1000UL + (uint32_t)h * 10UL;
        uint32_t projectedMs = timerAnchorRunning
            ? (timerAnchorMs > (millis() - timerAnchorAt)
                   ? timerAnchorMs - (millis() - timerAnchorAt) : 0)
            : timerAnchorMs;
        long timerDifference = (long)receivedMs - (long)projectedMs;
        if (!timerAnchorInitialized || !timerAnchorRunning ||
            timerDifference < -1500L) {
            timerAnchorMs = receivedMs;
            timerAnchorAt = millis();
            timerAnchorInitialized = true;
        }
        timerAnchorRunning = isClockRunning;
        if (timerDifference <= 0L || !timerAnchorRunning) {
            vMin = m; vSec = s; vHund = h;
        }
    }
    dataChanged = true;
}

void processWiredFrames() {
    while (WiredSerial.available()) {
        uint8_t byte = static_cast<uint8_t>(WiredSerial.read());
        if (!uartParser.feed(byte, millis())) continue;
        if (uartParser.length == sizeof(struct_message)) {
            OnDataRecv(nullptr, uartParser.frame, uartParser.length);
        } else if (uartParser.length == sizeof(MatrixNameMessage)) {
            MatrixNameMessage message;
            memcpy(&message, uartParser.frame, sizeof(message));
            if (message.version == 1 && message.pisteId == static_cast<uint32_t>(target_piste_ID) &&
                (message.present & ~7U) == 0) {
                memcpy(remoteLeftName, message.left, sizeof(remoteLeftName));
                memcpy(remoteRightName, message.right, sizeof(remoteRightName));
                remoteLeftName[sizeof(remoteLeftName) - 1] = '\0';
                remoteRightName[sizeof(remoteRightName) - 1] = '\0';
                remoteNamesPresent = message.present & 3U;
                vAutoEpeeScoreMode =
                    (message.present & MATRIX_NAME_AUTO_EPEE_MODE_FLAG) != 0;
                remoteNamesPiste = message.pisteId;
                remoteNamesReceivedAt = millis();
                remoteNamesReceived = true;
                dataChanged = true;
            }
        }
    }
}

void drawSide(bool white, bool colorLight, uint16_t lightColor, uint16_t scoreColor, uint16_t score, uint8_t yellow, uint8_t red, uint8_t pCard, bool isLeft, unsigned long currentMillis, bool studentCounterMode) {
    const int edgeStripWidth = 18;
    const int leftX = 1;
    const int rightX = 128 - 1 - edgeStripWidth;

    if (white) {
        if (isLeft) dma_display->fillRect(leftX, 1, edgeStripWidth, 40, ColorWhite);
        else        dma_display->fillRect(rightX, 1, edgeStripWidth, 40, ColorWhite);
    } else if (colorLight) {
        if (isLeft) dma_display->fillRect(leftX, 1, edgeStripWidth, 40, lightColor);
        else        dma_display->fillRect(rightX, 1, edgeStripWidth, 40, lightColor);
    } else {
        if (pCard > 0) {
            dma_display->setFont(nullptr);
            dma_display->setTextSize(1);
            dma_display->setTextColor(pCard == 1 ? ColorYellow : ColorRed);
            int pX = isLeft ? 3 : 120;
            dma_display->setCursor(pX, 2);
            dma_display->print("P");
        }

        if (state.prioState != 0) {
            dma_display->setFont(nullptr);
            dma_display->setTextSize(1);
            dma_display->setTextColor(ColorGreen);

            bool showThisSide = false;
            if (currentMillis - prioAnimStartTime < PRIO_ANIM_DURATION) {
                bool showLeftThisFrame = ((currentMillis - prioAnimStartTime) / 100) % 2 == 0;
                showThisSide = (isLeft && showLeftThisFrame) || (!isLeft && !showLeftThisFrame);
            } else {
                showThisSide = (isLeft && state.prioState == 1) || (!isLeft && state.prioState == 2);
            }

            if (showThisSide) {
                int priX = isLeft ? 9 : 102;
                dma_display->setCursor(priX, 2);
                dma_display->print("PRI");
            }
        }

        dma_display->setFont(studentCounterMode && score >= 100
                     ? &FreeSansBold9pt7b
                     : &FreeSansBold18pt7b);
        dma_display->setTextSize(1);
        dma_display->setTextColor(scoreColor);

        String scoreStr = String(score);
        int16_t x1, y1;
        uint16_t w, h;
        dma_display->getTextBounds(scoreStr, 0, 0, &x1, &y1, &w, &h);

        int areaLeft  = studentCounterMode ? (isLeft ? 8 : 72) : (isLeft ? 14 : 93);
        int areaWidth = studentCounterMode ? 48 : 21;
        int startX = areaLeft + (areaWidth - w) / 2 - x1;

        if (startX < 0) startX = 0;
        if (startX + w > 127) startX = 127 - w;

        dma_display->setCursor(startX, 41);
        dma_display->print(scoreStr);

        dma_display->setFont(nullptr);
    }
}

void drawLowerBoutInfoScrolling(uint8_t boutNum, const char* stageName, const char* fLeft, const char* fRight) {
    uint16_t dimWhite = dma_display->color565(120, 120, 120);
    dma_display->setFont(nullptr);
    dma_display->setTextSize(1);
    dma_display->setTextColor(dimWhite);
    dma_display->setTextWrap(false);

    // Temporarily disabled for layout check: this black band can visually cover the name/card overlap.
    // dma_display->fillRect(0, 47, 128, 16, ColorBlack);

    String leftName = String(fLeft);
    String rightName = String(fRight);
    if (leftName.length() > 10) {
        size_t offset = (millis() / 400) % (leftName.length() - 10 + 4);
        offset = offset < 2 ? 0 : min(offset - 1, leftName.length() - 10);
        leftName = leftName.substring(offset, offset + 10);
    }
    if (rightName.length() > 10) {
        size_t offset = (millis() / 400) % (rightName.length() - 10 + 4);
        offset = offset < 2 ? 0 : min(offset - 1, rightName.length() - 10);
        rightName = rightName.substring(offset, offset + 10);
    }

    int16_t x1, y1;
    uint16_t leftW, leftH, rightW, rightH;
    dma_display->getTextBounds(leftName.c_str(), 0, 0, &x1, &y1, &leftW, &leftH);
    dma_display->getTextBounds(rightName.c_str(), 0, 0, &x1, &y1, &rightW, &rightH);

    int leftX = 4;
    int rightX = 128 - rightW - 4;

    dma_display->setCursor(leftX, 54);
    dma_display->print(leftName);

    dma_display->setCursor(rightX, 54);
    dma_display->print(rightName);
}

void setup() {
    Serial.begin(115200);
    WiredSerial.begin(115200, SERIAL_8N1, 46, 45);
    Serial.println("[UART] Wired scoring input ready RX=IO46 TX=IO45");
    setupAudio();
    loadBoutInfo(currentBoutIndex);

    HUB75_I2S_CFG::i2s_pins _pins = {
        R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
        A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
        LAT_PIN, OE_PIN, CLK_PIN
    };

    HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN, _pins);

    mxconfig.driver = HUB75_I2S_CFG::SHIFTREG;
    mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_16M;
    mxconfig.min_refresh_rate = 240;
    mxconfig.double_buff = true;
    mxconfig.clkphase = false;

    dma_hardware = new MatrixPanel_I2S_DMA(mxconfig);
    
    if (!dma_hardware->begin()) {
        Serial.println("DMA Allocation Failed! Fallback to single buffer mode...");
        mxconfig.double_buff = false;
        dma_hardware = new MatrixPanel_I2S_DMA(mxconfig);
        dma_hardware->begin();
    }
    
    dma_hardware->setBrightness8(255);
    dma_display = new VirtualMatrixPanel(
            *dma_hardware, PANEL_VIRTUAL_ROWS, PANEL_VIRTUAL_COLS,
            PANEL_RES_X, PANEL_RES_Y, CHAIN_TOP_LEFT_DOWN);
        dma_display->setRotation(2);
    sdCardReady = initializeSdCard();
    loadAllVoiceClips();

    ColorBlack  = dma_display->color565(0, 0, 0);   ColorRed    = dma_display->color565(255, 0, 0);
    ColorGreen  = dma_display->color565(0, 255, 0); ColorWhite  = dma_display->color565(255, 255, 255);
    ColorYellow = dma_display->color565(255, 255, 0);ColorOrange = dma_display->color565(255, 128, 0);
    ColorCyan   = dma_display->color565(0, 255, 255);ColorBlue   = dma_display->color565(0, 0, 255);

    preferences.begin("fencing", false);
    target_piste_ID = preferences.getInt("piste_id", 1);
    int savedBrightness = preferences.getInt("brightness", 255);
    loadDeviceConfig(preferences, deviceConfig);
    loadPoolConfig(preferences, poolConfig);
    preferences.end();
    if (savedBrightness < 20) savedBrightness = 20;
    if (savedBrightness > 255) savedBrightness = 255;
    matrixBrightness = static_cast<uint8_t>(savedBrightness);
    dma_hardware->setBrightness8(matrixBrightness);
    if (target_piste_ID < 1 || target_piste_ID > 200) {
        target_piste_ID = 1;
    }

    Serial.printf("[CONFIG] role=%s device=%u master=%u piste=%d\n",
                  deviceRoleName(deviceConfig.role),
                  deviceConfig.deviceId,
                  deviceConfig.masterId,
                  target_piste_ID);
    Serial.printf("[POOL] id=%s fencers=%u pistes=%u\n",
                  poolConfig.poolId,
                  poolConfig.fencerCount,
                  poolConfig.pisteCount);

    WiFi.mode(WIFI_AP_STA);
    startPisteAccessPoint();
    connectToFsm();

    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html",
                      reinterpret_cast<const uint8_t *>(PAGE_DASHBOARD),
                      sizeof(PAGE_DASHBOARD) - 1);
    });

    server.on("/pool", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html",
                      reinterpret_cast<const uint8_t *>(PAGE_POOL_MATRIX),
                      sizeof(PAGE_POOL_MATRIX) - 1);
    });

    server.on("/master", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html",
                      reinterpret_cast<const uint8_t *>(PAGE_MASTER_CONTROL),
                      sizeof(PAGE_MASTER_CONTROL) - 1);
    });

    server.on("/pool_session", HTTP_GET, [](AsyncWebServerRequest *request) {
        if (!sdCardReady) {
            request->send(503, "text/plain", "SD card is not mounted");
            return;
        }
        if (!SD_MMC.exists(POOL_SESSION_PATH)) {
            request->send(404, "text/plain", "No saved pool session");
            return;
        }
        request->send(SD_MMC, POOL_SESSION_PATH, "application/json");
    });

    server.on(
        "/pool_session", HTTP_POST,
        [](AsyncWebServerRequest *request) {
            auto *upload = static_cast<PoolSessionUpload *>(request->_tempObject);
            request->_tempObject = nullptr;
            if (!upload) {
                request->send(400, "text/plain", "Missing pool session body");
                return;
            }
            if (upload->file)
                upload->file.close();

            if (upload->errorCode || !upload->complete) {
                int status = upload->errorCode ? upload->errorCode : 400;
                SD_MMC.remove(POOL_SESSION_TEMP_PATH);
                delete upload;
                request->send(status, "text/plain", "Pool session save failed");
                return;
            }

            bool hadPrevious = SD_MMC.exists(POOL_SESSION_PATH);
            if (SD_MMC.exists(POOL_SESSION_BACKUP_PATH))
                SD_MMC.remove(POOL_SESSION_BACKUP_PATH);
            if (hadPrevious &&
                !SD_MMC.rename(POOL_SESSION_PATH, POOL_SESSION_BACKUP_PATH)) {
                SD_MMC.remove(POOL_SESSION_TEMP_PATH);
                delete upload;
                request->send(500, "text/plain", "Could not protect previous session");
                return;
            }
            if (!SD_MMC.rename(POOL_SESSION_TEMP_PATH, POOL_SESSION_PATH)) {
                if (hadPrevious)
                    SD_MMC.rename(POOL_SESSION_BACKUP_PATH, POOL_SESSION_PATH);
                SD_MMC.remove(POOL_SESSION_TEMP_PATH);
                delete upload;
                request->send(500, "text/plain", "Could not commit pool session");
                return;
            }
            if (hadPrevious)
                SD_MMC.remove(POOL_SESSION_BACKUP_PATH);
            delete upload;
            request->send(200, "text/plain", "Pool session saved to SD card");
        },
        nullptr,
        [](AsyncWebServerRequest *request, uint8_t *data, size_t len,
           size_t index, size_t total) {
            auto *upload = static_cast<PoolSessionUpload *>(request->_tempObject);
            if (index == 0) {
                if (upload) {
                    if (upload->file)
                        upload->file.close();
                    delete upload;
                    request->_tempObject = nullptr;
                }
                upload = new (std::nothrow) PoolSessionUpload();
                if (!upload)
                    return;
                request->_tempObject = upload;
                request->onDisconnect([request]() {
                    auto *pending = static_cast<PoolSessionUpload *>(request->_tempObject);
                    if (pending) {
                        if (pending->file)
                            pending->file.close();
                        SD_MMC.remove(POOL_SESSION_TEMP_PATH);
                        delete pending;
                        request->_tempObject = nullptr;
                    }
                });
                upload->expected = total;
                if (!sdCardReady)
                    upload->errorCode = 503;
                else if (total == 0 || total > MAX_POOL_SESSION_BYTES)
                    upload->errorCode = 413;
                else {
                    SD_MMC.remove(POOL_SESSION_TEMP_PATH);
                    upload->file = SD_MMC.open(POOL_SESSION_TEMP_PATH, FILE_WRITE);
                    if (!upload->file)
                        upload->errorCode = 500;
                }
            }

            if (!upload || upload->errorCode)
                return;
            if (index != upload->received || upload->received + len > upload->expected) {
                upload->errorCode = 400;
                upload->file.close();
                return;
            }
            if (upload->file.write(data, len) != len) {
                upload->errorCode = 507;
                upload->file.close();
                return;
            }
            upload->received += len;
            if (upload->received == upload->expected) {
                upload->file.flush();
                upload->file.close();
                upload->complete = true;
            }
        });

    // Endpoint providing bout schedule array to front-end UI
    server.on("/get_bouts", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "[";
        for (size_t i = 0; i < TOTAL_BOUTS; i++) {
            json += "{\"id\":" + String(i) + ",";
            json += "\"boutNumber\":" + String(boutSchedule[i].boutNumber) + ",";
            json += "\"fencerLeft\":\"" + String(boutSchedule[i].fencerLeft) + "\",";
            json += "\"fencerRight\":\"" + String(boutSchedule[i].fencerRight) + "\"}";
            if (i < TOTAL_BOUTS - 1) json += ",";
        }
        json += "]";
        request->send(200, "application/json", json);
    });

    // Endpoint processing manual click selections from front-end
    server.on("/select_bout", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("id")) {
            int selectedIndex = request->getParam("id")->value().toInt();
            if (selectedIndex >= 0 && selectedIndex < (int)TOTAL_BOUTS) {
                loadBoutInfo(selectedIndex);
                request->send(200, "text/plain", "OK");
                return;
            }
        }
        request->send(400, "text/plain", "Invalid Bout Index");
    });

    server.on("/set_piste", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("piste")) {
            int requestedPiste = request->getParam("piste")->value().toInt();
            if (setTargetPiste(requestedPiste)) {
                request->send(200, "text/plain",
                              "Piste ID changed to " + String(target_piste_ID));
                return;
            }
        }
        request->send(400, "text/plain", "Invalid piste ID; use 1-200");
    });

    server.on("/brightness", HTTP_GET, [](AsyncWebServerRequest *request){
        int pct = (matrixBrightness * 100 + 127) / 255;
        AsyncWebServerResponse *resp = request->beginResponse(
            200, "application/json",
            String("{\"brightness\":") + matrixBrightness +
                ",\"percent\":" + pct + "}");
        resp->addHeader("Access-Control-Allow-Origin", "*");
        request->send(resp);
    });

    server.on("/set_brightness", HTTP_GET, [](AsyncWebServerRequest *request){
        if (!request->hasParam("value")) {
            AsyncWebServerResponse *resp = request->beginResponse(400, "text/plain", "Missing value");
            resp->addHeader("Access-Control-Allow-Origin", "*");
            request->send(resp);
            return;
        }
        int val = request->getParam("value")->value().toInt();
        if (val < 20) val = 20;
        if (val > 255) val = 255;
        matrixBrightness = static_cast<uint8_t>(val);
        if (dma_hardware != nullptr) {
            dma_hardware->setBrightness8(matrixBrightness);
        }
        bool shouldSave = !request->hasParam("save") ||
                          request->getParam("save")->value() != "0";
        if (shouldSave) {
            preferences.begin("fencing", false);
            preferences.putInt("brightness", matrixBrightness);
            preferences.end();
        }
        int pct = (matrixBrightness * 100 + 127) / 255;
        AsyncWebServerResponse *resp = request->beginResponse(
            200, "application/json",
            String("{\"brightness\":") + matrixBrightness +
                ",\"percent\":" + pct + "}");
        resp->addHeader("Access-Control-Allow-Origin", "*");
        request->send(resp);
    });

    server.on("/device_config", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "{\"role\":\"" + String(deviceRoleName(deviceConfig.role)) +
                      "\",\"nameSource\":\"" + String(deviceConfig.nameSource == NameSource::REMOTE ? "REMOTE" : "LOCAL") +
                      "\",\"deviceId\":" + String(deviceConfig.deviceId) +
                      ",\"masterId\":" + String(deviceConfig.masterId) +
                      ",\"pisteId\":" + String(target_piste_ID) + "}";
        request->send(200, "application/json", json);
    });

    server.on("/fsm_network", HTTP_POST, [](AsyncWebServerRequest *request){
        if (!request->hasParam("password", true)) {
            request->send(400, "text/plain", "Password is required");
            return;
        }
        String password = request->getParam("password", true)->value();
        if (password.length() != 0 && (password.length() < 8 || password.length() > 63)) {
            request->send(400, "text/plain", "Password must be empty or 8-63 characters");
            return;
        }
        Preferences networkPreferences;
        if (!networkPreferences.begin("fencing", false)) {
            request->send(500, "text/plain", "Could not save password");
            return;
        }
        size_t saved = networkPreferences.putString("fsm_password", password);
        bool verified = networkPreferences.isKey("fsm_password") &&
                        networkPreferences.getString("fsm_password", "") == password;
        networkPreferences.end();
        if (saved != password.length() || !verified) {
            request->send(500, "text/plain", "Could not save password");
            return;
        }
        request->send(200, "text/plain", "Saved. Restart the matrix to reconnect.");
    });

    server.on("/set_device_config", HTTP_GET, [](AsyncWebServerRequest *request){
        if (!request->hasParam("role") || !request->hasParam("device") ||
            !request->hasParam("master")) {
            request->send(400, "text/plain", "role, device, and master are required");
            return;
        }

        int deviceId = request->getParam("device")->value().toInt();
        int masterId = request->getParam("master")->value().toInt();
        if (deviceId < 1 || deviceId > 200 || masterId < 1 || masterId > 200) {
            request->send(400, "text/plain", "device and master IDs must be between 1 and 200");
            return;
        }

        NameSource nameSource = deviceConfig.nameSource;
        if (request->hasParam("nameSource")) {
            String requestedSource = request->getParam("nameSource")->value();
            if (requestedSource == "LOCAL") nameSource = NameSource::LOCAL;
            else if (requestedSource == "REMOTE") nameSource = NameSource::REMOTE;
            else {
                request->send(400, "text/plain", "Invalid name source");
                return;
            }
        }
        deviceConfig.role = deviceRoleFromName(request->getParam("role")->value());
        deviceConfig.deviceId = static_cast<uint16_t>(deviceId);
        deviceConfig.masterId = static_cast<uint16_t>(masterId);
        deviceConfig.nameSource = nameSource;

        preferences.begin("fencing", false);
        saveDeviceConfig(preferences, deviceConfig);
        preferences.end();

        Serial.printf("[CONFIG] saved role=%s device=%u master=%u; restart required\n",
                      deviceRoleName(deviceConfig.role),
                      deviceConfig.deviceId,
                      deviceConfig.masterId);
        request->send(200, "text/plain", "Device configuration saved; restart required");
    });

    server.on("/pool_config", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "{\"poolId\":\"" + String(poolConfig.poolId) +
                      "\",\"fencerCount\":" + String(poolConfig.fencerCount) +
                      ",\"pisteCount\":" + String(poolConfig.pisteCount) +
                      ",\"pisteIds\":[";
        for (uint8_t index = 0; index < poolConfig.pisteCount; ++index) {
            if (index > 0) json += ",";
            json += String(poolConfig.pisteIds[index]);
        }
        json += "]}";
        request->send(200, "application/json", json);
    });

    server.on("/fencers", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "[";
        for (uint8_t fencerId = 1; fencerId <= poolConfig.fencerCount; ++fencerId) {
            preferences.begin("fencing", true);
            String name = preferences.getString((String("fencer_") + fencerId).c_str(),
                                                String("Fencer ") + fencerId);
            preferences.end();
            name.replace("\\", "\\\\");
            name.replace("\"", "\\\"");
            if (fencerId > 1) json += ",";
            json += "{\"id\":" + String(fencerId) +
                    ",\"name\":\"" + name + "\"}";
        }
        json += "]";
        request->send(200, "application/json", json);
    });

    server.on("/set_fencer", HTTP_GET, [](AsyncWebServerRequest *request){
        if (!request->hasParam("id") || !request->hasParam("name")) {
            request->send(400, "text/plain", "id and name are required");
            return;
        }

        int fencerId = request->getParam("id")->value().toInt();
        String name = request->getParam("name")->value();
        name.trim();
        if (fencerId < 1 || fencerId > poolConfig.fencerCount) {
            request->send(400, "text/plain", "invalid fencer ID");
            return;
        }
        if (name.length() == 0 || name.length() > 31) {
            request->send(400, "text/plain", "name must contain 1 to 31 characters");
            return;
        }

        preferences.begin("fencing", false);
        preferences.putString((String("fencer_") + fencerId).c_str(), name);
        preferences.end();
        request->send(200, "text/plain", "Fencer name saved");
    });

    server.on("/set_pool_config", HTTP_GET, [](AsyncWebServerRequest *request){
        if (!request->hasParam("pool") || !request->hasParam("fencers") ||
            !request->hasParam("pistes")) {
            request->send(400, "text/plain", "pool, fencers, and pistes are required");
            return;
        }

        int fencerCount = request->getParam("fencers")->value().toInt();
        String pisteList = request->getParam("pistes")->value();
        if (fencerCount < MIN_POOL_FENCERS || fencerCount > MAX_POOL_FENCERS) {
            request->send(400, "text/plain", "fencers must be between 3 and 32");
            return;
        }

        uint16_t requestedPistes[MAX_POOL_PISTES] = {};
        uint8_t requestedCount = 0;
        int start = 0;
        while (start <= pisteList.length() && requestedCount < MAX_POOL_PISTES) {
            int separator = pisteList.indexOf(',', start);
            if (separator < 0) separator = pisteList.length();
            int pisteId = pisteList.substring(start, separator).toInt();
            if (pisteId < 1 || pisteId > 200) {
                request->send(400, "text/plain", "piste IDs must be between 1 and 200");
                return;
            }
            requestedPistes[requestedCount++] = static_cast<uint16_t>(pisteId);
            start = separator + 1;
            if (separator == pisteList.length()) break;
        }

        if (requestedCount == 0 || requestedCount > fencerCount / 2) {
            request->send(400, "text/plain", "too many pistes for this number of fencers");
            return;
        }

        PoolConfig candidate = poolConfig;
        String poolId = request->getParam("pool")->value();
        poolId.trim();
        if (poolId.length() == 0 || poolId.length() >= sizeof(candidate.poolId)) {
            request->send(400, "text/plain", "pool ID must contain 1 to 7 characters");
            return;
        }
        poolId.toCharArray(candidate.poolId, sizeof(candidate.poolId));
        candidate.fencerCount = static_cast<uint8_t>(fencerCount);
        if (!setPoolPistes(candidate, requestedPistes, requestedCount)) {
            request->send(400, "text/plain", "invalid or duplicate piste selection");
            return;
        }

        poolConfig = candidate;
        preferences.begin("fencing", false);
        savePoolConfig(preferences, poolConfig);
        preferences.end();
        request->send(200, "text/plain", "Pool configuration saved");
    });

    server.on("/voice_status", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "{\"sdReady\":";
        json += (sdCardReady ? "true" : "false");
        json += ",\"psramFree\":" + String(ESP.getFreePsram());
        json += ",\"clips\":[";
        for (size_t i = 0; i < VOICE_CLIP_COUNT; ++i) {
            if (i > 0) json += ",";
            json += "{\"name\":\"";
            json += voiceClips[i].name;
            json += "\",\"loaded\":";
            json += (voiceClips[i].samples != nullptr ? "true" : "false");
            json += ",\"samples\":" + String((unsigned long)voiceClips[i].sampleCount);
            json += ",\"rate\":" + String((unsigned long)voiceClips[i].sampleRate) + "}";
        }
        json += "]}";
        AsyncWebServerResponse *resp = request->beginResponse(200, "application/json", json);
        resp->addHeader("Access-Control-Allow-Origin", "*");
        request->send(resp);
    });

    server.on("/voice_play", HTTP_GET, [](AsyncWebServerRequest *request){
        String clip = request->hasParam("clip") ? request->getParam("clip")->value() : "";
        if (clip.equalsIgnoreCase("sequence")) {
            if (!playVoiceClipByName("engarde")) {
                request->send(404, "text/plain", "Missing /voice/engarde.wav on SD card");
                return;
            }
            voiceSeqActive = true;
            voiceSeqStep = 1;
            voiceSeqNextMs = millis() + 1700;
            request->send(200, "text/plain", "Playing En garde -> Prets -> Allez sequence");
            return;
        }
        if (playVoiceClipByName(clip)) {
            voiceSeqActive = false;
            request->send(200, "text/plain", "Playing " + clip);
        } else {
            request->send(404, "text/plain", "Clip not loaded on SD card: " + clip);
        }
    });

    server.on(
        "/voice_upload", HTTP_POST,
        [](AsyncWebServerRequest *request) {
            if (voiceUploadOk) {
                loadAllVoiceClips();
                request->send(200, "text/plain", "Voice clip saved and loaded");
            } else {
                request->send(500, "text/plain", "Voice upload failed");
            }
        },
        [](AsyncWebServerRequest *request, String filename, size_t index,
           uint8_t *data, size_t len, bool final) {
            if (index == 0) {
                voiceUploadOk = false;
                if (!sdCardReady) return;
                if (!SD_MMC.exists("/voice")) SD_MMC.mkdir("/voice");
                String targetName = request->hasParam("name")
                    ? request->getParam("name")->value()
                    : filename;
                int slash = targetName.lastIndexOf('/');
                if (slash >= 0) targetName = targetName.substring(slash + 1);
                targetName.toLowerCase();
                if (!targetName.endsWith(".wav")) targetName += ".wav";
                if (findVoiceClipIndex(targetName.substring(0, targetName.length() - 4)) < 0) {
                    return;
                }
                voiceUploadTargetPath = "/voice/" + targetName;
                if (SD_MMC.exists(voiceUploadTargetPath)) SD_MMC.remove(voiceUploadTargetPath);
                voiceUploadFile = SD_MMC.open(voiceUploadTargetPath, FILE_WRITE);
            }
            if (len > 0 && voiceUploadFile) {
                voiceUploadFile.write(data, len);
            }
            if (final && voiceUploadFile) {
                voiceUploadFile.close();
                voiceUploadOk = true;
            }
        });

    server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request) {
        String html =
            "<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width,initial-scale=1'>"
            "<title>Matrix OTA Update</title>"
            "<style>body{font-family:sans-serif;max-width:460px;margin:40px auto;padding:16px;background:#111;color:#eee}"
            "h2{margin-top:0}input,button{width:100%;padding:10px;margin:8px 0;box-sizing:border-box}"
            "button{background:#1e88e5;color:#fff;border:0;border-radius:4px;font-size:16px;cursor:pointer}"
            "#bar{width:0%;height:12px;background:#4caf50;border-radius:4px;transition:width .1s}"
            ".wrap{background:#333;border-radius:4px;overflow:hidden;margin:10px 0}"
            ".meta{color:#aaa;font-size:13px;margin-bottom:16px}</style></head><body>"
            "<h2>S3 Matrix Firmware Update</h2>"
            "<div class='meta'>Build: " __DATE__ " " __TIME__ " | Free OTA slot: " +
            String(ESP.getFreeSketchSpace() / 1024) + " KB</div>"
            "<form id='f'><input type='file' id='fw' name='firmware' accept='.bin' required>"
            "<button type='submit'>Upload &amp; Flash</button></form>"
            "<div class='wrap'><div id='bar'></div></div><div id='st'></div>"
            "<script>f.onsubmit=function(e){e.preventDefault();var file=fw.files[0];if(!file)return;"
            "var fd=new FormData();fd.append('firmware',file);var x=new XMLHttpRequest();"
            "x.open('POST','/update',true);"
            "x.upload.onprogress=function(ev){if(ev.lengthComputable){var p=Math.round(ev.loaded*100/ev.total);"
            "bar.style.width=p+'%';st.textContent='Uploading: '+p+'%';}};"
            "x.onload=function(){st.textContent=x.responseText||'Done';};"
            "x.onerror=function(){st.textContent='Upload failed';};"
            "st.textContent='Starting upload...';x.send(fd);};</script></body></html>";
        request->send(200, "text/html", html);
    });

    server.on(
        "/update", HTTP_POST,
        [](AsyncWebServerRequest *request) {
            bool ok = !Update.hasError();
            AsyncWebServerResponse *response = request->beginResponse(
                ok ? 200 : 500, "text/plain",
                ok ? "OTA OK - Rebooting..." : Update.errorString());
            response->addHeader("Connection", "close");
            request->send(response);
            if (ok) {
                otaRebootAt = millis() + 500;
                otaRebootPending = true;
            } else {
                otaInProgress = false;
            }
        },
        [](AsyncWebServerRequest *request, String filename, size_t index,
           uint8_t *data, size_t len, bool final) {
            if (index == 0) {
                otaInProgress = true;
                Serial.printf("[OTA] Start: %s\n", filename.c_str());
                if (dma_display != nullptr) {
                    dma_display->fillScreen(ColorBlack);
                    dma_display->flipDMABuffer();
                    dma_display->fillScreen(ColorBlack);
                    dma_display->setFont(nullptr);
                    dma_display->setTextSize(1);
                    dma_display->setTextColor(ColorCyan);
                    dma_display->setCursor(18, 28);
                    dma_display->print("OTA UPDATING...");
                    dma_display->flipDMABuffer();
                }
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                    Update.printError(Serial);
                }
            }
            if (len > 0 && !Update.hasError()) {
                if (Update.write(data, len) != len) {
                    Update.printError(Serial);
                }
            }
            if (final) {
                if (Update.end(true)) {
                    Serial.printf("[OTA] Success: %u bytes\n", index + len);
                } else {
                    Update.printError(Serial);
                }
            }
        });

    server.begin();

    if (esp_now_init() == ESP_OK) {
        esp_now_register_recv_cb(OnDataRecv);
    }
}

void runCentralAudioEngine() {
    static enum { STATE_SILENT, STATE_HIT_TONE, STATE_TIMEOUT_LOCK, STATE_GAME_END, STATE_REMOTE_BEEP } soundState = STATE_SILENT;
    static unsigned long stateTimer = 0;
    static bool lastFrameLightsActive = false;

    noInterrupts();
    bool currentLightsActive = vLeftLight || vRightLight || vLeftWhite || vRightWhite;
    bool matchEnded = (vMin == 0 && vSec == 0 && vHund == 0 && isClockRunning);
    bool rTrigger = remoteBuzzerTriggered;
    uint32_t rFreq = remoteBuzzerFreq;
    uint32_t rDur = remoteBuzzerDuration;
    if (rTrigger) remoteBuzzerTriggered = false;
    interrupts();

    switch (soundState) {
        case STATE_SILENT:
            if (matchEnded) {
                triggerManualBuzzer(424, 2000);
                stateTimer = millis();
                soundState = STATE_GAME_END;
            }
            else if (currentLightsActive && !lastFrameLightsActive) {
                Serial.println("[AUDIO] HIT LIGHT TRIGGER");
                triggerManualBuzzer(1000, 2000);
                stateTimer = millis();
                soundState = STATE_HIT_TONE;
            }
            else if (rTrigger) {
                triggerManualBuzzer(rFreq, rDur);
                stateTimer = millis() + rDur;
                soundState = STATE_REMOTE_BEEP;
            }
            break;

        case STATE_HIT_TONE:
            if (millis() - stateTimer >= 2000) {
                setHardwareBuzzerState(1000, false);
                soundState = STATE_TIMEOUT_LOCK;
            }
            if (!currentLightsActive) {
                setHardwareBuzzerState(1000, false);
                soundState = STATE_SILENT;
            }
            break;

        case STATE_TIMEOUT_LOCK:
            if (!currentLightsActive) {
                soundState = STATE_SILENT;
            }
            break;

        case STATE_GAME_END:
            if (millis() - stateTimer >= 2000) {
                setHardwareBuzzerState(850, false);
                soundState = STATE_TIMEOUT_LOCK;
            }
            break;

        case STATE_REMOTE_BEEP:
            if (millis() >= stateTimer) {
                setHardwareBuzzerState(1000, false);
                soundState = STATE_SILENT;
            }
            break;
    }

    lastFrameLightsActive = currentLightsActive;
}

void loop() {
    unsigned long currentMillis = millis();

    if (otaRebootPending && currentMillis >= otaRebootAt) {
        Serial.println("[OTA] Rebooting...");
        delay(50);
        ESP.restart();
    }

    if (otaInProgress) {
        delay(10);
        return;
    }

    if (voiceSeqActive && currentMillis >= voiceSeqNextMs) {
        if (voiceSeqStep == 1) {
            playVoiceClipByName("prets");
            voiceSeqStep = 2;
            voiceSeqNextMs = currentMillis + 1100 + (esp_random() % 900); // human 0.8-1.7s pause after "Prets"
        } else if (voiceSeqStep == 2) {
            playVoiceClipByName("allez");
            allezUntilMs = currentMillis + 2000;
            voiceSeqActive = false;
        }
    }

    processWiredFrames();

    ws.cleanupClients();
    runCentralAudioEngine();

    if (currentMillis - lastWsBroadcastTime >= 100) {
        lastWsBroadcastTime = currentMillis;
        broadcastStateWebSocket();
    }

    if (currentMillis - lastDisplayRefreshTime >= 40) {
        lastDisplayRefreshTime = currentMillis;
        bool localRunning = false;
        bool localUw2fActive = false;
        uint16_t matrixUw2fSeconds = 0;
        bool studentCounterMode = false;
        uint16_t studentHitsLeft = 0;
        uint16_t studentHitsRight = 0;
        bool autoEpeeScoreMode = false;

        static uint8_t lastLeftP = 0;
        static uint8_t lastRightP = 0;

        dma_display->flipDMABuffer();
        dma_display->fillScreen(ColorBlack);

        if (dataChanged) {
            noInterrupts();
            state.leftScore = vLeftScore; state.rightScore = vRightScore;
            state.min = vMin; state.sec = vSec; state.hund = vHund;
            state.round = vRound; state.totalRounds = vTotalRounds;
            state.leftLight = vLeftLight; state.rightLight = vRightLight;
            state.leftWhite = vLeftWhite; state.rightWhite = vRightWhite;
            state.leftYellow = vLeftYellow; state.rightYellow = vRightYellow;
            state.leftRed = vLeftRed; state.rightRed = vRightRed;
            state.leftP = vLeftP; state.rightP = vRightP;
            state.weapon = vWeapon;

            if (vPrioState != lastSettledPrio) {
                if (vPrioState != 0) prioAnimStartTime = currentMillis;
                lastSettledPrio = vPrioState;
            }

            state.prioState = vPrioState;
            state.overtimeResult = vOvertimeResult;
            state.overtimeResultBout = vOvertimeResultBout;
            localRunning = isClockRunning;
            localUw2fActive = uw2fActive;
            dataChanged = false;
            interrupts();

            // Advance bout automatically at 00:00 end of match
            if (state.min == 0 && state.sec == 0 && state.hund == 0) {
                if (!boutFinishedHandled) {
                    advanceToNextBout();
                    boutFinishedHandled = true;
                }
            } else {
                boutFinishedHandled = false;
            }

            int currentTotalSec = (state.min * 60) + state.sec;
            int lastTotalSec = (lastTrackedMinutes * 60) + lastTrackedSeconds;

            if (currentTotalSec != lastTotalSec) {
                if (localRunning && localUw2fActive) {
                    int diff = lastTotalSec - currentTotalSec;
                    if (diff > 0 && diff <= 10) localNonCombatSeconds += diff;
                } else if (!localUw2fActive) {
                    localNonCombatSeconds = 0;
                }
                lastTrackedMinutes = state.min; lastTrackedSeconds = state.sec;
            }

            if (state.leftLight || state.rightLight || state.leftWhite || state.rightWhite ||
                (state.min == 3 && state.sec == 0) || !localUw2fActive ||
                state.leftP != lastLeftP || state.rightP != lastRightP) {
                localNonCombatSeconds = 0;
            }
            lastLeftP = state.leftP; lastRightP = state.rightP;
        }

        noInterrupts();
        matrixUw2fSeconds = vUw2fSeconds;
        bool matrixUw2fActive = uw2fActive;
        interrupts();

        if (timerAnchorInitialized) {
            uint32_t elapsedMs = currentMillis - timerAnchorAt;
            uint32_t displayMs = timerAnchorRunning
                ? (timerAnchorMs > elapsedMs ? timerAnchorMs - elapsedMs : 0)
                : timerAnchorMs;
            state.min = displayMs / 60000UL;
            state.sec = (displayMs % 60000UL) / 1000UL;
            state.hund = (displayMs % 1000UL) / 10UL;
        }

        noInterrupts();
        studentCounterMode = vStudentCounterMode;
        autoEpeeScoreMode = vAutoEpeeScoreMode;
        studentHitsLeft = vStudentHitsLeft;
        studentHitsRight = vStudentHitsRight;
        interrupts();

        drawSide(state.leftWhite, state.leftLight, ColorRed, ColorRed,
                 studentCounterMode ? studentHitsLeft : state.leftScore,
                 state.leftYellow, state.leftRed, state.leftP, true,
                 currentMillis, studentCounterMode);
        drawSide(state.rightWhite, state.rightLight, ColorGreen, ColorGreen,
                 studentCounterMode ? studentHitsRight : state.rightScore,
                 state.rightYellow, state.rightRed, state.rightP, false,
                 currentMillis, studentCounterMode);

        int currentTotalSec = (state.min * 60) + state.sec;
        bool blinkState = (currentMillis % 1000) < 500;

        dma_display->setFont(nullptr);
        dma_display->setTextSize(1);
        dma_display->setTextColor(ColorWhite);

        if (studentCounterMode) {
            dma_display->setCursor(56, 3);
            dma_display->print("HITS");
        } else if (autoEpeeScoreMode) {
            dma_display->setCursor(40, 3);
            dma_display->print("AUTO EPEE");
        } else if (state.weapon == WEAPON_MASK_FOIL) {
            dma_display->setCursor(53, 3);
            dma_display->print("FOIL");
        } else if (state.weapon == WEAPON_MASK_SABRE) {
            dma_display->setCursor(51, 3);
            dma_display->print("SABR");
        } else if (state.weapon == WEAPON_MASK_EPEE) {
            dma_display->setCursor(53, 3);
            dma_display->print("EPEE");
        }

        dma_display->setFont(&FreeSans9pt7b);
        dma_display->setTextSize(1);
        dma_display->setTextColor(ColorOrange);
        const int minCursorX = (state.min >= 10) ? 36 : 46;
        dma_display->setCursor(minCursorX, 33);
        dma_display->printf("%d", state.min);
        if (blinkState) {
            dma_display->fillRect(58, 24, 2, 2, ColorOrange);
            dma_display->fillRect(58, 29, 2, 2, ColorOrange);
        }
        dma_display->setCursor(61, 33);
        dma_display->printf("%02d", state.sec);
        dma_display->setFont(nullptr);
        dma_display->setTextSize(1);

        String pisteLabel = "P" + String(target_piste_ID);
        int16_t pisteX1, pisteY1;
        uint16_t pisteWidth, pisteHeight;
        dma_display->setTextColor(ColorWhite);
        dma_display->getTextBounds(pisteLabel, 0, 0, &pisteX1, &pisteY1,
                       &pisteWidth, &pisteHeight);
        dma_display->setCursor((128 - pisteWidth) / 2 - pisteX1 + 2, 37);
        dma_display->print(pisteLabel);

        dma_display->setTextColor(ColorCyan);
        dma_display->setCursor(56, 12);
        if (state.round == 255) {
            dma_display->print("OT");
        } else {
            dma_display->printf("%d/%d", state.round, state.totalRounds);
        }

        if (state.leftYellow > 0) dma_display->fillRect(28, 45, 3, 5, ColorYellow);
        if (state.leftRed > 0)    dma_display->fillRect(32, 45, 3, 5, ColorRed);
        if (state.rightRed > 0)   dma_display->fillRect(94, 45, 3, 5, ColorRed);
        if (state.rightYellow > 0)dma_display->fillRect(98, 45, 3, 5, ColorYellow);

        if (matrixUw2fActive) {
            dma_display->setFont(nullptr);
            dma_display->setTextSize(1);

            if (matrixUw2fSeconds >= 51) {
                if (blinkState) {
                    dma_display->setTextColor(ColorRed);
                    dma_display->setCursor(57, 46);
                    dma_display->printf("U%02d", matrixUw2fSeconds);
                }
            }
            else if (matrixUw2fSeconds >= 10) {
                uint32_t milestone = (matrixUw2fSeconds / 10) * 10;
                dma_display->setTextColor(ColorBlue);
                dma_display->setCursor(57, 46);
                dma_display->printf("U%02d", milestone);
            }
            else {
                dma_display->setTextColor(ColorBlue);
                dma_display->setCursor(54, 46);
                dma_display->print("UW2F");
            }
        }
        else {
            dma_display->setFont(nullptr);
            dma_display->setTextSize(1);
            dma_display->setTextColor(ColorWhite);
        }

        if (allezUntilMs > currentMillis) {
            dma_display->fillRect(8, 0, 38, 9, ColorBlack);
            dma_display->fillRect(82, 0, 38, 9, ColorBlack);
            dma_display->fillRect(8, 43, 38, 9, ColorBlack);
            dma_display->fillRect(82, 43, 38, 9, ColorBlack);
            dma_display->setFont(nullptr);
            dma_display->setTextSize(1);
            dma_display->setTextColor(ColorGreen);
            dma_display->setCursor(10, 0);
            dma_display->print("ALLEZ!");
            dma_display->setCursor(84, 0);
            dma_display->print("ALLEZ!");
            dma_display->setCursor(10, 44);
            dma_display->print("ALLEZ!");
            dma_display->setCursor(84, 44);
            dma_display->print("ALLEZ!");
        } else if (allezUntilMs != 0) {
            setHardwareBuzzerState(1000, false);
            allezUntilMs = 0;
        } else if (isSequenceActive) {
            unsigned long elapsed = currentMillis - sequenceStartTime;
            dma_display->fillRect(15, 0, 34, 18, ColorBlack);

            if (elapsed < 800) {
                dma_display->setTextColor(ColorYellow);
                dma_display->setCursor(10, 0);
                dma_display->print("En Garde");
            }
            else if (elapsed < 1600) {
                dma_display->setTextColor(ColorBlue);
                dma_display->setCursor(16, 0);
                dma_display->print("Prets?");
            }
            else if (elapsed < 2500) {
                dma_display->setTextColor(ColorGreen);
                dma_display->setCursor(19, 0);
                dma_display->print("ALLEZ!");

                if (!sequenceBuzzerSounded) {
                    setHardwareBuzzerState(1200, true);
                    sequenceBuzzerSounded = true;
                }
            }
            else {
                setHardwareBuzzerState(1000, false);
                isSequenceActive = false;
            }
        }

        const bool remoteLink = remoteNamesReceived && remoteNamesPiste == static_cast<uint32_t>(target_piste_ID) &&
                                millis() - remoteNamesReceivedAt < 4000;
        const char *leftName = state.fencerLeft;
        const char *rightName = state.fencerRight;
        if (deviceConfig.nameSource == NameSource::REMOTE) {
            leftName = remoteLink ? ((remoteNamesPresent & 1) && remoteLeftName[0] ? remoteLeftName : "WAITING") : "NO LINK";
            rightName = remoteLink ? ((remoteNamesPresent & 2) && remoteRightName[0] ? remoteRightName : "WAITING") : "NO LINK";
        }
        drawLowerBoutInfoScrolling(state.boutNumber, state.stageLabel, leftName, rightName);
        dma_display->drawFastHLine(0, PANEL_RES_Y - 1, PANEL_RES_X, ColorBlack);
    }
}