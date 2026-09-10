#include "pool_config.h"

namespace {
constexpr uint8_t DEFAULT_FENCER_COUNT = 5;
constexpr uint8_t DEFAULT_PISTE_COUNT = 1;
}

bool isPoolConfigValid(const PoolConfig &config) {
    if (config.poolId[0] == '\0') return false;
    if (config.fencerCount < MIN_POOL_FENCERS || config.fencerCount > MAX_POOL_FENCERS) return false;
    if (config.pisteCount == 0 || config.pisteCount > MAX_POOL_PISTES) return false;
    if (config.pisteCount > config.fencerCount / 2) return false;

    for (uint8_t index = 0; index < config.pisteCount; ++index) {
        if (config.pisteIds[index] == 0 || config.pisteIds[index] > 200) return false;
        for (uint8_t other = 0; other < index; ++other) {
            if (config.pisteIds[index] == config.pisteIds[other]) return false;
        }
    }
    return true;
}

bool setPoolPistes(PoolConfig &config, const uint16_t *pisteIds, uint8_t pisteCount) {
    if (pisteIds == nullptr || pisteCount == 0 || pisteCount > MAX_POOL_PISTES) return false;
    if (pisteCount > config.fencerCount / 2) return false;

    PoolConfig candidate = config;
    candidate.pisteCount = pisteCount;
    for (uint8_t index = 0; index < MAX_POOL_PISTES; ++index) {
        candidate.pisteIds[index] = index < pisteCount ? pisteIds[index] : 0;
    }
    if (!isPoolConfigValid(candidate)) return false;

    config = candidate;
    return true;
}

void loadPoolConfig(Preferences &preferences, PoolConfig &config) {
    String storedPoolId = preferences.getString("pool_id", "P1");
    storedPoolId.toCharArray(config.poolId, sizeof(config.poolId));
    config.fencerCount = preferences.getUChar("pool_fencers", DEFAULT_FENCER_COUNT);
    config.pisteCount = preferences.getUChar("pool_pistes", DEFAULT_PISTE_COUNT);

    for (uint8_t index = 0; index < MAX_POOL_PISTES; ++index) {
        String key = "pool_p" + String(index);
        config.pisteIds[index] = preferences.getUShort(key.c_str(), index == 0 ? 1 : 0);
    }

    if (!isPoolConfigValid(config)) {
        config = PoolConfig{};
    }
}

void savePoolConfig(Preferences &preferences, const PoolConfig &config) {
    if (!isPoolConfigValid(config)) return;

    preferences.putString("pool_id", config.poolId);
    preferences.putUChar("pool_fencers", config.fencerCount);
    preferences.putUChar("pool_pistes", config.pisteCount);
    for (uint8_t index = 0; index < MAX_POOL_PISTES; ++index) {
        String key = "pool_p" + String(index);
        preferences.putUShort(key.c_str(), config.pisteIds[index]);
    }
}
