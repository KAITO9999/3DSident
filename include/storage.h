#pragma once

#include <3ds.h>
#include <stddef.h>

namespace Storage {
    u64 GetFreeStorage(FS_SystemMediaType mediaType);
    u64 GetTotalStorage(FS_SystemMediaType mediaType);
    u64 GetUsedStorage(FS_SystemMediaType mediaType);
    u64 GetClusterSize(void);
    bool RunSdReadWriteTest(char *status, size_t statusSize);
    void GetStorageForMedia(FS_SystemMediaType mediaType, u64 &freeOut, u64 &usedOut, u64 &totalOut);
}
