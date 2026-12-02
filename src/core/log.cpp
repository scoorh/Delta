#include <core/types.h>


namespace logger
{
    void error(code code, const c8* identifier)
    {
        c8 message[256];
        snprintf(
            message,
            sizeof(message),
            "Application error %u / %s",
            (u32)code,
            identifier
        );

        std::fprintf(stderr, "%s\n", message);
#ifndef NDEBUG
        MessageBoxA(nullptr, message, "Error", MB_OK | MB_ICONERROR);
        ExitProcess((u32)code);
#endif
    }


    void error(const code code, const s32 identifier)
    {
        //
        // TODO: ..
        //
        error(code, (u32)identifier);
    }


    void error(const code code, const u32 identifier)
    {
        c8 message[256];
        const c8* format = code == code::mesh_gpu_upload_failed
            ? "Application error %u / Mesh GPU upload failed for mesh ID %u"
            : "Application error %u / %u";
        snprintf(message, sizeof(message), format, (u32)code, identifier);

        std::fprintf(stderr, "%s\n", message);
#ifndef NDEBUG
        MessageBoxA(nullptr, message, "Error", MB_OK | MB_ICONERROR);
        ExitProcess((u32)code);
#endif
    }


    void critical_error(const code code, const s32 identifier)
    {
        //
        // TODO: ..
        //
        critical_error(code, (u32)identifier);
    }


    void critical_error(const code code, const u32 identifier)
    {
        //
        // TODO: ..
        //
        c8 message[256];
        snprintf(
            message,
            sizeof(message),
            "Application encountered critical error and cannot continue - error code = %u / %u",
            (u32)code,
            identifier
        );

        MessageBoxA(nullptr, message, "Critical Error", MB_OK | MB_ICONERROR);
        ExitProcess((u32)code);
    }
}
