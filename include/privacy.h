#pragma once

#include <3ds.h>

enum PrivacyField : u32 {
    PRIVACY_SD_CID          = 1u << 0,
    PRIVACY_NAND_CID        = 1u << 1,
    PRIVACY_DEVICE_ID       = 1u << 2,
    PRIVACY_LOCAL_FCS       = 1u << 3,
    PRIVACY_NAND_FCS        = 1u << 4,
    PRIVACY_MAC_ADDRESS     = 1u << 5,
    PRIVACY_SERIAL_NUMBER   = 1u << 6,
    PRIVACY_SOAP_ID         = 1u << 7,
    PRIVACY_NNID_PERSISTENT = 1u << 8,
    PRIVACY_NNID_TRANSFER   = 1u << 9,
    PRIVACY_NNID_PRINCIPAL  = 1u << 10,
    PRIVACY_NNID_ACCOUNT    = 1u << 11,
    PRIVACY_NNID_COUNTRY    = 1u << 12,
    PRIVACY_USERNAME        = 1u << 13,
    PRIVACY_BIRTHDAY        = 1u << 14,
    PRIVACY_PARENTAL_PIN    = 1u << 15,
    PRIVACY_PARENTAL_EMAIL  = 1u << 16,
    PRIVACY_PARENTAL_ANSWER = 1u << 17,
    PRIVACY_WIFI_SSID       = 1u << 18,
    PRIVACY_WIFI_PASSWORD   = 1u << 19,
    PRIVACY_IP_ADDRESS      = 1u << 20
};

struct PrivacySettings {
    u32 enabledMask;
};

namespace Privacy {
    void Load(PrivacySettings &settings);
    bool Save(const PrivacySettings &settings);
    bool IsEnabled(const PrivacySettings &settings, PrivacyField field);
    void SetEnabled(PrivacySettings &settings, PrivacyField field, bool enabled);
    bool ToggleAndSave(PrivacySettings &settings, PrivacyField field);
}
