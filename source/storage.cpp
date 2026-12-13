#include <3ds.h>
#include <memory>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#include "log.h"

namespace Storage {
    static FS_ArchiveResource GetResource(FS_SystemMediaType mediaType) {
        Result ret = 0;
        FS_ArchiveResource resource = {0};

        if (R_FAILED(ret = FSUSER_GetArchiveResource(std::addressof(resource), mediaType))) {
#ifdef BUILD_DEBUG
            Log::Error("%s(%d) failed: 0x%x\n", __func__, mediaType, ret);
#endif
            return resource;
        }

        return resource;
    }

    u64 GetFreeStorage(FS_SystemMediaType mediaType) {
        FS_ArchiveResource resource = Storage::GetResource(mediaType);
        return ((static_cast<u64>(resource.freeClusters) * static_cast<u64>(resource.clusterSize)));
    }

    u64 GetTotalStorage(FS_SystemMediaType mediaType) {
        FS_ArchiveResource resource = Storage::GetResource(mediaType);
        return ((static_cast<u64>(resource.totalClusters) * static_cast<u64>(resource.clusterSize)));
    }

    u64 GetUsedStorage(FS_SystemMediaType mediaType) {
        return Storage::GetTotalStorage(mediaType) - Storage::GetFreeStorage(mediaType);
    }

    u64 GetClusterSize(void) {
        FS_ArchiveResource resource = Storage::GetResource(SYSTEM_MEDIATYPE_SD);
        return static_cast<u64>(resource.clusterSize);
    }

    bool RunSdReadWriteTest(char *status, size_t statusSize) {
        if (status == nullptr || statusSize == 0) return false;
        status[0] = 0;

        const u64 testSize = 256 * 1024;
        if (Storage::GetFreeStorage(SYSTEM_MEDIATYPE_SD) < testSize * 2) {
            std::snprintf(status, statusSize, "not enough free SD space");
            return false;
        }

        mkdir("sdmc:/3ds", 0777);
        mkdir("sdmc:/3ds/3DSident", 0777);
        const char *testPath = "sdmc:/3ds/3DSident/.sd-health-test.tmp";
        const int fd = open(testPath, O_CREAT | O_EXCL | O_WRONLY, 0600);
        if (fd < 0) {
            std::snprintf(status, statusSize, "test file exists / create failed");
            return false;
        }

        FILE *writeFile = fdopen(fd, "wb");
        if (writeFile == nullptr) {
            close(fd);
            std::remove(testPath);
            std::snprintf(status, statusSize, "could not open test file");
            return false;
        }

        unsigned char buffer[4096];
        bool writeOk = true;
        const u64 writeStart = osGetTime();
        for (u64 offset = 0; offset < testSize; offset += sizeof(buffer)) {
            for (size_t i = 0; i < sizeof(buffer); ++i) {
                buffer[i] = static_cast<unsigned char>(((offset + i) * 37u + 11u) & 0xFFu);
            }
            if (std::fwrite(buffer, 1, sizeof(buffer), writeFile) != sizeof(buffer)) {
                writeOk = false;
                break;
            }
        }
        if (writeOk && std::fflush(writeFile) != 0) writeOk = false;
        const u64 writeMs = osGetTime() - writeStart;
        if (std::fclose(writeFile) != 0) writeOk = false;
        if (!writeOk) {
            const bool cleanupOk = (std::remove(testPath) == 0);
            std::snprintf(status, statusSize, cleanupOk ? "write/flush error" : "write error; temp file remains");
            return false;
        }

        FILE *readFile = std::fopen(testPath, "rb");
        if (readFile == nullptr) {
            const bool cleanupOk = (std::remove(testPath) == 0);
            std::snprintf(status, statusSize, cleanupOk ? "read open failed" : "read open failed; temp file remains");
            return false;
        }

        bool readOk = true;
        const u64 readStart = osGetTime();
        for (u64 offset = 0; offset < testSize; offset += sizeof(buffer)) {
            if (std::fread(buffer, 1, sizeof(buffer), readFile) != sizeof(buffer)) {
                readOk = false;
                break;
            }
            for (size_t i = 0; i < sizeof(buffer); ++i) {
                const unsigned char expected = static_cast<unsigned char>(((offset + i) * 37u + 11u) & 0xFFu);
                if (buffer[i] != expected) {
                    readOk = false;
                    break;
                }
            }
            if (!readOk) break;
        }
        const u64 readMs = osGetTime() - readStart;
        if (std::fclose(readFile) != 0) readOk = false;

        const bool cleanupOk = (std::remove(testPath) == 0);
        if (!readOk) {
            std::snprintf(status, statusSize, cleanupOk ? "read/verify error" : "read error; temp file remains");
            return false;
        }
        if (!cleanupOk) {
            std::snprintf(status, statusSize, "verified; temp file cleanup failed");
            return false;
        }

        std::snprintf(status, statusSize, "256KiB verified (W %llums / R %llums)",
            static_cast<unsigned long long>(writeMs), static_cast<unsigned long long>(readMs));
        return true;
    }

    void GetStorageForMedia(FS_SystemMediaType mediaType, u64 &freeOut, u64 &usedOut, u64 &totalOut) {
        FS_ArchiveResource resource = Storage::GetResource(mediaType);
        u64 clusterSize = static_cast<u64>(resource.clusterSize);
        totalOut = static_cast<u64>(resource.totalClusters) * clusterSize;
        freeOut  = static_cast<u64>(resource.freeClusters)  * clusterSize;
        usedOut  = totalOut - freeOut;
    }
}
