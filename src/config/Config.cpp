#include "Config.h"

#include <fstream>
#include <string>

static int readNumber(const std::string& json, const std::string& key, int fallback) {
    const std::string search = "\"" + key + "\"";
    const size_t keyPosition = json.find(search);

    if (keyPosition == std::string::npos) {
        return fallback;
    }

    const size_t colon = json.find(':', keyPosition + search.size());
    if (colon == std::string::npos) {
        return fallback;
    }

    const size_t valueStart = json.find_first_of("0123456789", colon + 1);
    if (valueStart == std::string::npos) {
        return fallback;
    }

    try {
        return std::stoi(json.substr(valueStart));
    } catch (...) {
        return fallback;
    }
}

static bool readBool(const std::string& json, const std::string& key, bool fallback) {
    const std::string search = "\"" + key + "\"";
    const size_t keyPosition = json.find(search);

    if (keyPosition == std::string::npos) {
        return fallback;
    }

    const size_t colon = json.find(':', keyPosition + search.size());
    if (colon == std::string::npos) {
        return fallback;
    }

    const size_t valueStart = json.find_first_not_of(" \t\r\n", colon + 1);
    if (valueStart == std::string::npos) {
        return fallback;
    }

    if (json.compare(valueStart, 4, "true") == 0) return true;
    if (json.compare(valueStart, 5, "false") == 0) return false;
    return fallback;
}

PulseConfig loadConfig() {
    PulseConfig config;

    char exePath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);

    std::string path(exePath);
    const size_t slash = path.find_last_of("\\/");
    if (slash != std::string::npos) {
        path.resize(slash + 1);
    }

    path += "config\\settings.json";

    std::ifstream file(path);
    if (!file.is_open()) {
        return config;
    }

    const std::string json(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    const int opacity = readNumber(json, "opacity", 80);
    const int interval = readNumber(json, "refresh_interval", 1000);

    config.opacity = static_cast<BYTE>(
        opacity < 0 ? 0 : (opacity > 100 ? 100 : (opacity * 255) / 100)
    );

    config.refreshInterval = static_cast<UINT>(
        interval < 250 ? 250 : (interval > 10000 ? 10000 : interval)
    );

    config.alwaysOnTop = readBool(json, "always_on_top", true);
    return config;
}


void saveConfig(const PulseConfig& config) {
    char exePath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);

    std::string path(exePath);
    const size_t slash = path.find_last_of("\\/");
    if (slash != std::string::npos) path.resize(slash + 1);
    path += "config\\settings.json";

    const int opacity = (static_cast<int>(config.opacity) * 100 + 127) / 255;
    std::ofstream file(path, std::ios::trunc);
    if (!file.is_open()) return;

    file << "{\n"
         << "  \"overlay\": {\n"
         << "    \"opacity\": " << opacity << ",\n"
         << "    \"always_on_top\": " << (config.alwaysOnTop ? "true" : "false") << "\n"
         << "  },\n"
         << "  \"monitor\": {\n"
         << "    \"refresh_interval\": " << config.refreshInterval << "\n"
         << "  }\n"
         << "}\n";
}
