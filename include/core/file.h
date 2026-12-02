#pragma once


// ==================================================
// file types
// ==================================================
namespace file
{
    constexpr u32 resource_package_alignment = 32;


    namespace detail
    {
        // a compiler option such as -fpack-struct=4 changes layout and fails the build
        // this is used so packager and load alignment matches
        struct resource_package_alignment_probe_t
        {
            u8 prefix;
            u64 value;
        };
        static_assert(alignof(resource_package_alignment_probe_t) == 8 &&
                      sizeof(resource_package_alignment_probe_t) == 16,
                      "Resource packages require natural alignment");
    }


    // ==================================================
    // base
    // ==================================================
    struct base_t
    {
        FILE *handle;
    };


    // ==================================================
    // resource package
    // ==================================================
    struct resource_package_t
    {
        base_t base;

        struct alignas(resource_package_alignment) header_t
        {
            u16 buffer_count;
            u16 mesh_count;
            u16 image_count;
            u16 image_sampler_count;
            u16 material_count;
            u16 shader_count;
            u16 pipeline_count;
            u16 _pad0;

            u32 buffer_setup_offset;
            u32 mesh_setup_offset;
            u32 image_setup_offset;
            u32 image_sampler_setup_offset;
            u32 material_setup_offset;
            u32 shader_setup_offset;
            u32 pipeline_setup_offset;
        } header;
    };
    static_assert(alignof(resource_package_t::header_t) == resource_package_alignment);
}


// ==================================================
// resource package functions
// ==================================================
namespace file::resource_package
{
    b8 open(resource_package_t* f, const c8* filename);
    void close(resource_package_t* f);

    b8 load_everything(const c8* filename);
    b8 load_all_shaders(const resource_package_t* f);
    b8 load_all_pipelines(const resource_package_t* f);
    b8 load_all_buffers(const resource_package_t* f);
    b8 load_all_meshes(const resource_package_t* f);
    b8 load_all_images(const resource_package_t* f);
    b8 load_all_image_samplers(const resource_package_t* f);
    b8 load_all_materials(const resource_package_t* f);

    void validate_core_package_load();
}


// ==================================================
// base functions
// ==================================================
namespace file::base
{
    b8 open(base_t *f, const c8 *filename, const c8 *mode);
    void close(base_t *f);
    void move_pointer(const base_t *f, u32 offset);
    void read_binary(const base_t *f, void *ptr, u32 size);
}