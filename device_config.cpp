#include "device_config.h"

namespace {
constexpr uint16_t DEFAULT_DEVICE_ID = 1;
constexpr uint16_t DEFAULT_MASTER_ID = 1;
}

void loadDeviceConfig(Preferences &preferences, DeviceConfig &config) {
    uint8_t storedRole = preferences.getUChar("device_role", static_cast<uint8_t>(DeviceRole::STANDALONE));
    if (storedRole > static_cast<uint8_t>(DeviceRole::SLAVE)) {
        storedRole = static_cast<uint8_t>(DeviceRole::STANDALONE);
    }

    config.role = static_cast<DeviceRole>(storedRole);
    config.deviceId = preferences.getUShort("device_id", DEFAULT_DEVICE_ID);
    config.masterId = preferences.getUShort("master_id", DEFAULT_MASTER_ID);
    uint8_t storedNameSource = preferences.getUChar("name_source", 0);
    config.nameSource = storedNameSource == static_cast<uint8_t>(NameSource::REMOTE)
        ? NameSource::REMOTE : NameSource::LOCAL;

    if (config.deviceId == 0) config.deviceId = DEFAULT_DEVICE_ID;
    if (config.masterId == 0) config.masterId = DEFAULT_MASTER_ID;
}

void saveDeviceConfig(Preferences &preferences, const DeviceConfig &config) {
    preferences.putUChar("device_role", static_cast<uint8_t>(config.role));
    preferences.putUShort("device_id", config.deviceId == 0 ? DEFAULT_DEVICE_ID : config.deviceId);
    preferences.putUShort("master_id", config.masterId == 0 ? DEFAULT_MASTER_ID : config.masterId);
    preferences.putUChar("name_source", static_cast<uint8_t>(config.nameSource));
}

const char *deviceRoleName(DeviceRole role) {
    switch (role) {
        case DeviceRole::MASTER: return "MASTER";
        case DeviceRole::SLAVE: return "SLAVE";
        case DeviceRole::STANDALONE:
        default: return "STANDALONE";
    }
}

DeviceRole deviceRoleFromName(const String &name) {
    String normalized = name;
    normalized.toUpperCase();

    if (normalized == "MASTER") return DeviceRole::MASTER;
    if (normalized == "SLAVE") return DeviceRole::SLAVE;
    return DeviceRole::STANDALONE;
}
