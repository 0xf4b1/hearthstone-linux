#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>

typedef void (*NativeLogCallback)(int32_t level, const char *message);

void T5_Initialize(const char *bundle_identifier, const char *logger_name,
                   NativeLogCallback log_callback)
{
    /* These Linux metrics do not require a platform logger or initialization. */
    (void)bundle_identifier;
    (void)logger_name;
    (void)log_callback;
}

void T5_Dispose(void)
{
}

static int64_t read_proc_bytes(const char *path, const char *field)
{
    FILE *file = fopen(path, "r");
    if (!file)
        return -1;

    char line[256];
    size_t length = strlen(field);
    int64_t result = -1;
    while (fgets(line, sizeof(line), file)) {
        long long kibibytes;
        if (strncmp(line, field, length) == 0 &&
            sscanf(line + length, "%lld kB", &kibibytes) == 1) {
            result = kibibytes * 1024;
            break;
        }
    }
    fclose(file);
    return result;
}

int64_t T5_GetAppMemoryResidentBytes(void)
{
    return read_proc_bytes("/proc/self/status", "VmRSS:");
}

int64_t T5_GetAppMemoryFootprintBytes(void)
{
    /* Use resident memory plus swap as an approximation of physical footprint. */
    int64_t resident = T5_GetAppMemoryResidentBytes();
    int64_t swap = read_proc_bytes("/proc/self/status", "VmSwap:");
    return resident >= 0 && swap >= 0 ? resident + swap : -1;
}

int64_t T5_GetSystemMemoryAvailableBytes(void)
{
    return read_proc_bytes("/proc/meminfo", "MemAvailable:");
}

int64_t T5_GetDiskSpaceUsedBytes(void)
{
    struct statvfs volume;
    if (statvfs(".", &volume) != 0)
        return -1;
    return (int64_t)(volume.f_blocks - volume.f_bfree) * volume.f_frsize;
}

int64_t T5_GetDiskSpaceAvailableBytes(void)
{
    struct statvfs volume;
    if (statvfs(".", &volume) != 0)
        return -1;
    return (int64_t)volume.f_bavail * volume.f_frsize;
}

int32_t T5_GetDeviceThermalState(void)
{
    /* Linux offers no system-wide equivalent of the Apple thermal state. */
    return -1;
}
