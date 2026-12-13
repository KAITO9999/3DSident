#include <3ds.h>
#include <cstring>
#include <unistd.h>

#include "config.h"
#include "fs.h"
#include "hardware.h"
#include "kernel.h"
#include "misc.h"
#include "nnid.h"
#include "service.h"
#include "storage.h"
#include "system.h"
#include "utils.h"
#include "wifi.h"

namespace ACI {
    Result GetSecurityMode(acSecurityMode *mode) {
        Result ret = 0;
        u32 *cmdbuf = getThreadCommandBuffer();
        
        cmdbuf[0] = IPC_MakeHeader(0x413,0,0); // 0x04130000
        
        if (R_FAILED(ret = svcSendSyncRequest(*acGetSessionHandle()))) {
            return ret;
        }
        
        *mode = static_cast<acSecurityMode>(cmdbuf[2]);
        return static_cast<Result>(cmdbuf[1]);
    }

    Result GetPassphrase(char *passphrase) {
        Result ret = 0;
        u32 *cmdbuf = getThreadCommandBuffer();
        
        cmdbuf[0] = IPC_MakeHeader(0x415,0,0); // 0x04150000
        
        u32* staticbufs = getThreadStaticBuffers();
        staticbufs[0] = IPC_Desc_StaticBuffer(64, 0); // Password length is 64
        staticbufs[1] = reinterpret_cast<u32>(passphrase);
        
        if (R_FAILED(ret = svcSendSyncRequest(*acGetSessionHandle()))) {
            return ret;
        }

        return static_cast<Result>(cmdbuf[1]);
    }
}

namespace MCUHWC {
    Result GetBatteryTemperature(u8 *temp) {
        Result ret = 0;
        u32 *cmdbuf = getThreadCommandBuffer();
        
        cmdbuf[0] = IPC_MakeHeader(0xE,2,0); // 0x000E0080
        
        if (R_FAILED(ret = svcSendSyncRequest(*mcuHwcGetSessionHandle()))) {
            return ret;
        }
        
        *temp = cmdbuf[2];
        return static_cast<Result>(cmdbuf[1]);
    }
}

namespace Service {
    void Init(void) {
        acInit();
        actInit(true);
        ACT_Initialize(0xB0002F0, 0, 0);
        amInit();
    }

    void Exit(void) {
        amExit();
        actExit();
        acExit();
    }

    KernelInfo GetKernelInfo(const PrivacySettings &privacy) {
        KernelInfo info = { 0 };
        info.kernelVersion = Kernel::GetVersion(VERSION_INFO_KERNEL);
        info.firmVersion = Kernel::GetVersion(VERSION_INFO_FIRM);
        info.systemVersion = Kernel::GetVersion(VERSION_INFO_SYSTEM);
        info.initialVersion = Kernel::GetInitialVersion();
        info.sdmcCid = Privacy::IsEnabled(privacy, PRIVACY_SD_CID) ? Kernel::GetSdmcCid() : "";
        info.nandCid = Privacy::IsEnabled(privacy, PRIVACY_NAND_CID) ? Kernel::GetNandCid() : "";
        info.deviceId = Privacy::IsEnabled(privacy, PRIVACY_DEVICE_ID) ? Kernel::GetDeviceId() : 0;
        return info;
    }

    SystemInfo GetSystemInfo(const PrivacySettings &privacy) {
        SystemInfo info = { 0 };
        info.model = System::GetModel();
        info.hardware = System::GetRunningHW();
        info.region = System::GetRegion();
        info.language = System::GetLanguage();
        info.localFriendCodeSeed = Privacy::IsEnabled(privacy, PRIVACY_LOCAL_FCS) ? System::GetLocalFriendCodeSeed() : 0;
        info.nandLocalFriendCodeSeed = Privacy::IsEnabled(privacy, PRIVACY_NAND_FCS) ? System::GetNandLocalFriendCodeSeed() : "";
        info.macAddress = Privacy::IsEnabled(privacy, PRIVACY_MAC_ADDRESS) ? System::GetMacAddress() : "";
        info.serialNumber = Privacy::IsEnabled(privacy, PRIVACY_SERIAL_NUMBER) ? System::GetSerialNumber() : nullptr;
        info.checkDigit = (info.serialNumber != nullptr) ? System::GetCheckDigit(info.serialNumber) : 0;
        info.soapId = Privacy::IsEnabled(privacy, PRIVACY_SOAP_ID) ? System::GetSoapId() : 0;
        return info;
    }
    
    NNIDInfo GetNNIDInfo(const PrivacySettings &privacy) {
        NNIDInfo info = { 0 };
        info.persistentID = Privacy::IsEnabled(privacy, PRIVACY_NNID_PERSISTENT) ? NNID::GetPersistentId() : 0;
        info.transferableIdBase = Privacy::IsEnabled(privacy, PRIVACY_NNID_TRANSFER) ? NNID::GetTransferableIdBase() : 0;
        info.accountId = Privacy::IsEnabled(privacy, PRIVACY_NNID_ACCOUNT) ? NNID::GetAccountId() : "";
        info.countryName = Privacy::IsEnabled(privacy, PRIVACY_NNID_COUNTRY) ? NNID::GetCountryName() : "";
        info.principalID = Privacy::IsEnabled(privacy, PRIVACY_NNID_PRINCIPAL) ? NNID::GetPrincipalId() : 0;
        info.status = Privacy::IsEnabled(privacy, PRIVACY_NNID_ACCOUNT) ? NNID::IsServerAccountDeleted() : "";
        return info;
    }

    ConfigInfo GetConfigInfo(const PrivacySettings &privacy) {
        ConfigInfo info = { 0 };
        info.username = Privacy::IsEnabled(privacy, PRIVACY_USERNAME) ? Config::GetUsername() : "";
        info.birthday = Privacy::IsEnabled(privacy, PRIVACY_BIRTHDAY) ? Config::GetBirthday() : "";
        info.eulaVersion = Config::GetEulaVersion();
        info.parentalPin = Privacy::IsEnabled(privacy, PRIVACY_PARENTAL_PIN) ? Config::GetParentalPin() : "";
        info.parentalEmail = Privacy::IsEnabled(privacy, PRIVACY_PARENTAL_EMAIL) ? Config::GetParentalEmail() : "";
        info.parentalSecretAnswer = Privacy::IsEnabled(privacy, PRIVACY_PARENTAL_ANSWER) ? Config::GetParentalSecretAnswer() : "";
        return info;
    }

    HardwareInfo GetHardwareInfo(void) {
        HardwareInfo info = { 0 };

        gspLcdScreenType top, bottom;
        Hardware::GetScreenType(top, bottom);

        if (top == GSPLCD_SCREEN_UNK) {
            info.screenUpper = "unknown";
        }
        else {
            info.screenUpper = (top == GSPLCD_SCREEN_TN)? "TN" : "IPS";
        }

        if (bottom == GSPLCD_SCREEN_UNK) {
            info.screenLower = "unknown";
        }
        else {
            info.screenLower = (bottom == GSPLCD_SCREEN_TN)? "TN" : "IPS";
        }

        info.soundOutputMode = Hardware::GetSoundOutputMode();
        info.autoBrightnessStatus = Hardware::GetAutoBrightnessStatus();
        return info;
    }

    MiscInfo GetMiscInfo(const PrivacySettings &privacy) {
        MiscInfo info = { 0 };
        info.sdTitleCount = Misc::GetTitleCount(MEDIATYPE_SD);
        info.nandTitleCount = Misc::GetTitleCount(MEDIATYPE_NAND);
        info.ticketCount = Misc::GetTicketCount();
        info.manufacturingDate = Misc::GetManufacturingDate();
        if (Privacy::IsEnabled(privacy, PRIVACY_IP_ADDRESS)) {
            gethostname(info.ipAddress, sizeof(info.ipAddress) - 1);
            info.ipAddress[sizeof(info.ipAddress) - 1] = 0;
        }
        return info;
    }

    WifiInfo GetWifiInfo(const PrivacySettings &privacy) {
        WifiInfo info = { 0 };

        const bool showSsid = Privacy::IsEnabled(privacy, PRIVACY_WIFI_SSID);
        const bool showPassword = Privacy::IsEnabled(privacy, PRIVACY_WIFI_PASSWORD);
        if (showSsid || showPassword) {
            for (u32 i = 0; i < 3; i++) {
                if (R_SUCCEEDED(ACI_LoadNetworkSetting(i))) {
                    info.slot[i] = true;
                    if (showSsid) std::strncpy(info.ssid[i], Wifi::GetSSID(), sizeof(info.ssid[i]) - 1);
                    if (showPassword) std::strncpy(info.passphrase[i], Wifi::GetPassphrase(), sizeof(info.passphrase[i]) - 1);
                    std::strncpy(info.securityMode[i], Wifi::GetSecurityMode(), sizeof(info.securityMode[i]) - 1);
                }
            }
        }

        return info;
    }

    StorageInfo GetStorageInfo(void) {
        StorageInfo info = { 0 };

        for (int i = 0; i < 4; i++) {
            u64 free = 0, used = 0, total = 0;
            Storage::GetStorageForMedia(static_cast<FS_SystemMediaType>(i), free, used, total);
            info.usedSize[i]  = used;
            info.totalSize[i] = total;
            Utils::GetSizeString(info.freeSizeString[i],  free);
            Utils::GetSizeString(info.usedSizeString[i],  used);
            Utils::GetSizeString(info.totalSizeString[i], total);
        }

        Utils::GetSizeString(info.clusterSizeString, Storage::GetClusterSize());
        FS_Archive sdArchive;
        const Result sdOpenResult = FS::OpenArchive(&sdArchive, ARCHIVE_SDMC);
        if (R_SUCCEEDED(sdOpenResult)) {
            info.sdAccessStatus = (info.totalSize[SYSTEM_MEDIATYPE_SD] > 0) ? "archive open / capacity OK" : "archive open / capacity unknown";
            FS::CloseArchive(sdArchive);
        } else {
            info.sdAccessStatus = "SD archive open failed";
        }
        info.sdWearStatus = "not exposed by standard 3DS userland";

        return info;
    }

    SystemStateInfo GetSystemStateInfo(void) {
        mcuHwcInit();
        SystemStateInfo info = { 0 };

        if (R_FAILED(MCUHWC_ReadRegister(0x7F, std::addressof(info), sizeof(SystemStateInfo)))) {
            mcuHwcExit();
            return info;
        }

        MCUHWC_GetFwVerHigh(std::addressof(info.mcuFwVerHigh));
        MCUHWC_GetFwVerLow(std::addressof(info.mcuFwVerLow));

        mcuHwcExit();
        return info;
    }
}
