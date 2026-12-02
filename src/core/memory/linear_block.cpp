#include <core/types.h>


namespace memory::linear_block
{
    b8 initialize(linear_block_t& ptr, const u32 size, const PFN_allocate_function allocate_function)
    {
        ptr.used = 0;
        ptr.size = size;
        ptr.block = (c8*)allocate_function(size);
        return ptr.block != nullptr;
    }


    void* allocate(linear_block_t& ptr, const u32 size, const u32 alignment)
    {
        if (!ptr.block || ptr.used > ptr.size)
            return nullptr;

        const auto address = reinterpret_cast<uintptr_t>(ptr.block + ptr.used);
        const u32 padding = padding_for_alignment(static_cast<u32>(address), alignment);
        const u32 remaining = ptr.size - ptr.used;
        if (padding > remaining || size > remaining - padding)
            return nullptr;

        const u32 offset = ptr.used + padding;
        ptr.used = offset + size;
        return ptr.block + offset;
    }


    void free(linear_block_t& ptr, const u32 size)
    {
        assert(size <= ptr.used);
        ptr.used -= size;
    }


    void reset(linear_block_t& ptr)
    {
        ptr.used = 0;
    }
}
