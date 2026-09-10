#ifndef POOL_CONFIG_H
#define POOL_CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

constexpr uint8_t MAX_POOL_PISTES = 5;
constexpr uint8_t MIN_POOL_FENCERS = 3;
constexpr uint8_t MAX_POOL_FENCERS = 32;

struct PoolConfig {
    char poolId[8] = "P1";
    uint8_t fencerCount = 5;
    uint8_t pisteCount = 1;
    uint16_t pisteIds[MAX_POOL_PISTES] = {1, 0, 0, 0, 0};
};

void loadPoolConfig(Preferences &preferences, PoolConfig &config);
void savePoolConfig(Preferences &preferences, const PoolConfig &config);
bool setPoolPistes(PoolConfig &config, const uint16_t *pisteIds, uint8_t pisteCount);
bool isPoolConfigValid(const PoolConfig &config);

#endif
