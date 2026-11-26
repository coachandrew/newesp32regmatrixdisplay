#ifndef DEVICE_CONFIG_H
#define DEVICE_CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

enum class DeviceRole : uint8_t {
    STANDALONE = 0,
    MASTER = 1,
    SLAVE = 2
};

enum class NameSource : uint8_t {
    LOCAL = 0,
    REMOTE = 1
};

struct DeviceConfig {
    DeviceRole role = DeviceRole::STANDALONE;
    uint16_t deviceId = 1;
    uint16_t masterId = 1;
    NameSource nameSource = NameSource::LOCAL;
};

void loadDeviceConfig(Preferences &preferences, DeviceConfig &config);
void saveDeviceConfig(Preferences &preferences, const DeviceConfig &config);
const char *deviceRoleName(DeviceRole role);
DeviceRole deviceRoleFromName(const String &name);

#endif
