#include <cstdio>
#include <sys/stat.h>

#include "privacy.h"

#ifndef PRIVACY_SETTINGS_ROOT
#define PRIVACY_SETTINGS_ROOT "sdmc:/3ds"
#endif
#ifndef PRIVACY_SETTINGS_DIR
#define PRIVACY_SETTINGS_DIR "sdmc:/3ds/3DSident"
#endif
#ifndef PRIVACY_SETTINGS_PATH
#define PRIVACY_SETTINGS_PATH "sdmc:/3ds/3DSident/privacy.cfg"
#endif

namespace Privacy {
    static const u32 KNOWN_MASK = (1u << 21) - 1u;

    void Load(PrivacySettings &settings) {
        settings.enabledMask = 0;
        FILE *file = std::fopen(PRIVACY_SETTINGS_PATH, "r");
        if (file == nullptr) return;

        unsigned int mask = 0;
        if (std::fscanf(file, "%x", &mask) == 1) {
            settings.enabledMask = static_cast<u32>(mask) & KNOWN_MASK;
        }
        std::fclose(file);
    }

    bool Save(const PrivacySettings &settings) {
        mkdir(PRIVACY_SETTINGS_ROOT, 0777);
        mkdir(PRIVACY_SETTINGS_DIR, 0777);
        FILE *file = std::fopen(PRIVACY_SETTINGS_PATH, "w");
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

    bool ToggleAndSave(PrivacySettings &settings, PrivacyField field) {
        const bool previous = IsEnabled(settings, field);
        SetEnabled(settings, field, !previous);
        if (Save(settings)) return true;
        SetEnabled(settings, field, previous);
        return false;
    }
}
