#include <cstdio>
#include <sys/stat.h>

#include "privacy.h"

namespace Privacy {
    static const char *SETTINGS_PATH = "sdmc:/3ds/3DSident/privacy.cfg";
    static const u32 KNOWN_MASK = (1u << 21) - 1u;

    void Load(PrivacySettings &settings) {
        settings.enabledMask = 0;
        FILE *file = std::fopen(SETTINGS_PATH, "r");
        if (file == nullptr) return;

        unsigned int mask = 0;
        if (std::fscanf(file, "%x", &mask) == 1) {
            settings.enabledMask = static_cast<u32>(mask) & KNOWN_MASK;
        }
        std::fclose(file);
    }

    bool Save(const PrivacySettings &settings) {
        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSident", 0777);
        FILE *file = std::fopen(SETTINGS_PATH, "w");
        if (file == nullptr) return false;

        const int written = std::fprintf(file, "%08X\n", static_cast<unsigned int>(settings.enabledMask & KNOWN_MASK));
        const int closeResult = std::fclose(file);
        return written > 0 && closeResult == 0;
    }

    bool IsEnabled(const PrivacySettings &settings, PrivacyField field) {
        return (settings.enabledMask & static_cast<u32>(field)) != 0;
    }

    void SetEnabled(PrivacySettings &settings, PrivacyField field, bool enabled) {
        const u32 bit = static_cast<u32>(field);
        if (enabled) settings.enabledMask |= bit;
        else settings.enabledMask &= ~bit;
    }
}
