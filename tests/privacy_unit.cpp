#include <cassert>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>

#include "privacy.h"

int main() {
    std::remove(PRIVACY_SETTINGS_PATH);
    rmdir(PRIVACY_SETTINGS_DIR);

    PrivacySettings settings = {};
    Privacy::Load(settings);
    assert(settings.enabledMask == 0);

    Privacy::SetEnabled(settings, PRIVACY_WIFI_PASSWORD, true);
    Privacy::SetEnabled(settings, PRIVACY_SERIAL_NUMBER, true);
    assert(Privacy::IsEnabled(settings, PRIVACY_WIFI_PASSWORD));
    assert(Privacy::IsEnabled(settings, PRIVACY_SERIAL_NUMBER));
    assert(!Privacy::IsEnabled(settings, PRIVACY_MAC_ADDRESS));
    assert(Privacy::Save(settings));

    PrivacySettings loaded = {};
    Privacy::Load(loaded);
    assert(Privacy::IsEnabled(loaded, PRIVACY_WIFI_PASSWORD));
    assert(Privacy::IsEnabled(loaded, PRIVACY_SERIAL_NUMBER));
    assert(!Privacy::IsEnabled(loaded, PRIVACY_MAC_ADDRESS));

    Privacy::SetEnabled(loaded, PRIVACY_WIFI_PASSWORD, false);
    assert(Privacy::Save(loaded));
    PrivacySettings reloaded = {};
    Privacy::Load(reloaded);
    assert(!Privacy::IsEnabled(reloaded, PRIVACY_WIFI_PASSWORD));
    assert(Privacy::IsEnabled(reloaded, PRIVACY_SERIAL_NUMBER));

    FILE *file = std::fopen(PRIVACY_SETTINGS_PATH, "w");
    assert(file != nullptr);
    std::fputs("FFFFFFFF", file);
    std::fclose(file);
    PrivacySettings sanitized = {};
    Privacy::Load(sanitized);
    assert(Privacy::IsEnabled(sanitized, PRIVACY_IP_ADDRESS));
    assert(Privacy::IsEnabled(sanitized, PRIVACY_WIFI_PASSWORD));

    std::remove(PRIVACY_SETTINGS_PATH);
    rmdir(PRIVACY_SETTINGS_DIR);
    return 0;
}
