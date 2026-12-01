#include <core/types.h>


static u32 get_device_host_local_memory_type(u32 bits);
static u32 get_device_local_memory_type(u32 bits);
static b8 find_free_allocation(u32 size, u32 alignment, u32 type, memory::allocation_t& out);


namespace memory
{
    void initialize()
    {
        struct _init_t
        {
            union
            {
                void *ptr;
                linear_block_t* b;
                resource_pool_id16_t* p;
                array_t* a;
            };
            u32 stride;
            u32 size;
            PFN_allocate_function allocate_function;
            logger::code error;
        };
        constexpr u32 init_count = 13;
        _init_t t[init_count];

        t[0] = { .ptr = &temporary_block_1, .stride = 0, .size = settings::memory::temporary_block_1_size, .allocate_function = allocate_from_heap, .error = logger::code::initialize_memory_block };
        t[1] = { .ptr = &temporary_block_2, .stride = 0, .size = settings::memory::temporary_block_2_size, .allocate_function = allocate_from_heap, .error = logger::code::initialize_memory_block };
        t[2] = { .ptr = &core_block, .stride = 0, .size = settings::memory::core_block_size, .allocate_function = allocate_from_heap, .error = logger::code::initialize_memory_block };
        t[3] = { .ptr = &resource::buffers, .stride = sizeof(resource::buffer_t), .size = settings::memory::buffer_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[4] = { .ptr = &resource::images, .stride = sizeof(resource::image_t), .size = settings::memory::image_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[5] = { .ptr = &resource::image_samplers, .stride = sizeof(resource::image_sampler_t), .size = settings::memory::image_sampler_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[6] = { .ptr = &resource::shaders, .stride = sizeof(resource::shader_t), .size = settings::memory::shader_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[7] = { .ptr = &resource::pipelines, .stride = sizeof(resource::pipeline_t), .size = settings::memory::pipeline_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[8] = { .ptr = &resource::materials, .stride = sizeof(resource::material_t), .size = settings::memory::material_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[9] = { .ptr = &resource::meshes, .stride = sizeof(resource::mesh_t), .size = settings::memory::mesh_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };
        t[10] = { .ptr = &gpu_blocks, .stride = sizeof(gpu_block_t), .size = settings::memory::gpu_block_array_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_array };
        t[11] = { .ptr = &free_allocations, .stride = sizeof(allocation_t), .size = settings::memory::free_allocation_array_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_array };
        t[12] = { .ptr = &scene::lights, .stride = sizeof(scene::light_t), .size = settings::memory::scene_light_resource_pool_size, .allocate_function = allocate_from_core_block, .error = logger::code::initialize_resource_pool };

        for (u32 i = 0; i < init_count; ++i)
        {
            switch (t[i].error)
            {
                case logger::code::initialize_memory_block:
                    if (!linear_block::initialize(*t[i].b, t[i].size, t[i].allocate_function))
                        logger::critical_error(t[i].error, t[i].size);
                    break;
                case logger::code::initialize_resource_pool:
                    if (!resource_pool::initialize(*t[i].p, t[i].stride, t[i].size, t[i].allocate_function))
                        logger::critical_error(t[i].error, t[i].size);
                    break;
                case logger::code::initialize_array:
                    if (!array::initialize(*t[i].a, t[i].stride, t[i].size, t[i].allocate_function))
                        logger::critical_error(t[i].error, t[i].size);
                    break;
                default:
                    break;
            }
        }
    }


    b8 allocate_from_gpu(const VkMemoryRequirements &requirements, allocation_t &allocation, const b8 gpu_local_memory)
    {
        const u32 type = gpu_local_memory ? get_device_local_memory_type(requirements.memoryTypeBits) : get_device_host_local_memory_type(requirements.memoryTypeBits);
        if (type == invalid_gpu_memory_type)
        {
            logger::error(logger::code::invalid_gpu_memory_type, requirements.memoryTypeBits);
            return false;
        }


        if (find_free_allocation((u32)requirements.size, (u32)requirements.alignment, type, allocation))
        {
            return true;
        }


        for (u32 i = 0; i < gpu_blocks.used; ++i)
        {
            auto gpu_block = array::find<gpu_block_t>(gpu_blocks, i);

            if (gpu_block::allocate(*gpu_block, (u32)requirements.size, type, (u32)requirements.alignment, allocation))
            {
                return true;
            }
        }


        auto gpu_block = array::allocate<gpu_block_t>(gpu_blocks);
        if (!gpu_block)
        {
            logger::error(logger::code::allocate_from_gpu_block_array, gpu_blocks.used);
            return false;
        }


        const u32 block_size = gpu_local_memory ? gpu_block_size : (u32)requirements.size;

        if (!gpu_block::initialize(*gpu_block, block_size, type))
        {
            return false;
        }

        gpu_block::allocate(*gpu_block, (u32)requirements.size, type, (u32)requirements.alignment, allocation);

        return true;
    }


    void free(const allocation_t& allocation)
    {
        const auto dst = array::allocate<allocation_t>(free_allocations);

        if (!dst)
        {
            logger::error(logger::code::allocate_from_free_allocation_array, gpu_blocks.used);
            return;
        }
        *dst = allocation;
    }


    void *allocate_from_heap(const u32 size)
    {
        return malloc(size);
    }


    void *allocate_from_temporary_block_1(const u32 size)
    {
        return linear_block::allocate(temporary_block_1, size);
    }


    void *allocate_from_temporary_block_2(const u32 size)
    {
        return linear_block::allocate(temporary_block_2, size);
    }


    void *allocate_from_core_block(const u32 size)
    {
        return linear_block::allocate(core_block, size);
    }


    void reset_temporary_block_1()
    {
        linear_block::reset(temporary_block_1);
    }


    void reset_temporary_block_2()
    {
        linear_block::reset(temporary_block_2);
    }


    void zero_memory(void *ptr, const u32 size)
    {
        const auto p = (u8 *) ptr;
        const __m256i zero = _mm256_setzero_si256();
        u32 i = 0;

        for (; i + 32 < size; i += 32)
        {
            _mm256_storeu_si256((__m256i *) (p + i), zero);
        }
        for (; i < size; i++)
        {
            p[i] = 0;
        }
    }


    void copy_memory(void* dst, const void* src, u32 size)
    {
        if (size == 0 || dst == src)
            return;

        auto* d = (u8*)dst;
        auto* s = (const u8*)src;

        while (size >= 128)
        {
            __m256i a = _mm256_loadu_si256((const __m256i*)(s +  0));
            __m256i b = _mm256_loadu_si256((const __m256i*)(s + 32));
            __m256i c = _mm256_loadu_si256((const __m256i*)(s + 64));
            __m256i e = _mm256_loadu_si256((const __m256i*)(s + 96));

            _mm256_storeu_si256((__m256i*)(d +  0), a);
            _mm256_storeu_si256((__m256i*)(d + 32), b);
            _mm256_storeu_si256((__m256i*)(d + 64), c);
            _mm256_storeu_si256((__m256i*)(d + 96), e);

            s += 128;
            d += 128;
            size -= 128;
        }

        if (size >= 32)
        {
            __m256 data = _mm256_loadu_ps((const float*)s);
            _mm256_storeu_ps((float*)d, data);
            s += 32;
            d += 32;
            size -= 32;
        }

        if (size >= 16)
        {
            __m128 data = _mm_loadu_ps((const float*)s);
            _mm_storeu_ps((float*)d, data);
            s += 16;
            d += 16;
            size -= 16;
        }

        if (size >= 8)
        {
            *(u64*)d = *(const u64*)s;
            s += 8;
            d += 8;
            size -= 8;
        }

        if (size >= 2)
        {
            *(u16*)d = *(const u16*)s;
            s += 2;
            d += 2;
            size -= 2;
        }

        if (size)
            *d = *s;
    }
}


static u32 get_device_host_local_memory_type(const u32 bits)
{
    for (u32 i = 0; i < 32; ++i)
    {
        const u32 cb = (1 << i);
        if (0 == (bits & cb))
        {
            continue;
        }
        if (0 == (gpu_info::memory->host_visible_type_bits & cb) ||
            0 == (gpu_info::memory->host_coherent_type_bits & cb))
        {
            continue;
        }
        return i;
    }
    return memory::invalid_gpu_memory_type;
}


static u32 get_device_local_memory_type(const u32 bits)
{
    for (u32 i = 0; i < 32; ++i)
    {
        const u32 cb = (1 << i);
        if (0 == (bits & cb))
        {
            continue;
        }
        if (0 == (gpu_info::memory->device_local_type_bits & cb))
        {
            continue;
        }
        return i;
    }
    return memory::invalid_gpu_memory_type;
}


static b8 find_free_allocation(const u32 size, const u32 alignment, const u32 type, memory::allocation_t& out)
{
    for (u32 i = 0; i < memory::free_allocations.used; ++i)
    {
        auto allocation = memory::array::find<memory::allocation_t>(memory::free_allocations, i);

        const u32 size_leeway = size + (size >> 2);

        if (allocation->type == type &&
            allocation->offset % alignment == 0 &&
            allocation->size >= size &&
            allocation->size < size_leeway)
        {
            out = *allocation;
            memory::array::free(memory::free_allocations, i);
            return true;
        }
    }

    return false;
}