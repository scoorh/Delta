#include <core/types.h>

//TODO:  remove
#include "game/metadata.h"


static void wait_for_fence(renderer::frame_t *frame);
static void reset_fence(VkFence fence);
static void reset_commands(renderer::frame_t *frame);
static b8 acquire_swapchain_image(renderer::frame_t *frame);
static void present_swapchain_image(u32 image_idx, VkSemaphore wait_semaphore);

static void begin_draw_commands(VkCommandBuffer cmd);
static void geometry_pass(renderer::frame_t *frame, VkCommandBuffer cmd);
static void post_process_pass(renderer::frame_t *frame, VkCommandBuffer cmd);
static void submit_draw_commands(VkCommandBuffer cmd, VkFence signal_fence, VkSemaphore signal_semaphore, VkSemaphore *wait_for_semaphore, VkPipelineStageFlags2 *wait_stage, u32 wait_semaphore_count);

static void readback_interaction_buffer(renderer::frame_t *frame);
static void transfer_frame_data(renderer::frame_t *frame);
static void transfer_frame_uniform(renderer::frame_t *frame);

static void begin_compute_commands(VkCommandBuffer cmd);
static void mesh_culling(renderer::frame_t *frame, VkCommandBuffer cmd);
static void prepare_lights(renderer::frame_t *frame, VkCommandBuffer cmd);
static void submit_compute_commands(VkCommandBuffer cmd, VkFence signal_fence, VkSemaphore signal_semaphore, VkSemaphore *wait_for_semaphore, VkPipelineStageFlags2 *wait_stage, u32 wait_semaphore_count);

static VkExtent2D render_extent();


namespace renderer
{
    void initialize()
    {
        initialize_vulkan();
        window::initialize();
        gpu_info::enumerate();
        initialize_device();
        resource::descriptor_set_layout::initialize();
        resource::pipeline_layout::initialize();
        initialize_frames_descriptors();
        initialize_swapchain();
        resource::gpu_transfer_work::initialize();
        file::resource_package::load_everything("data/core.package");
        file::resource_package::validate_core_package_load();
        initialize_frames();
    }


    void draw_frame(const f32 delta_time, const f32 physics_alpha)
    {
        const u32 frame_idx = current_frame % frames_in_flight;
        const auto frame = &frames[frame_idx];

        ++current_frame;

        wait_for_fence(frame);

        if (!acquire_swapchain_image(frame))
            return;


        const u32 image_idx = frame->acquired_swapchain_image_idx;
        assert(image_idx < swapchain_image_count);
        const VkSemaphore present_wait_semaphore = swapchain_present_wait_semaphores[image_idx];


        reset_commands(frame);


        transfer_frame_data(frame);


        VkSemaphore wait_semaphore[4];
        VkPipelineStageFlags2 wait_semaphore_stage[4];
        u32 wait_semaphore_count = 0;


        begin_compute_commands(frame->mesh_culling_cmd_buffer);
        mesh_culling(frame, frame->mesh_culling_cmd_buffer);
        wait_semaphore_count = 1;
        wait_semaphore[0] = frame->gpu_transfer_completed;
        wait_semaphore_stage[0] = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        submit_compute_commands(frame->mesh_culling_cmd_buffer, nullptr, frame->mesh_culling_completed, wait_semaphore, wait_semaphore_stage, wait_semaphore_count);

        begin_compute_commands(frame->light_preparation_cmd_buffer);
        prepare_lights(frame, frame->light_preparation_cmd_buffer);
        submit_compute_commands(frame->light_preparation_cmd_buffer, nullptr, frame->light_culling_completed, nullptr, nullptr, 0);

        begin_draw_commands(frame->draw_geometry_cmd_buffer);
        geometry_pass(frame, frame->draw_geometry_cmd_buffer);
        wait_semaphore_count = 1;
        wait_semaphore[0] = frame->mesh_culling_completed;
        wait_semaphore_stage[0] = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        submit_draw_commands(frame->draw_geometry_cmd_buffer, nullptr, frame->geometry_pass_completed, wait_semaphore, wait_semaphore_stage, wait_semaphore_count);

        begin_draw_commands(frame->post_process_cmd_buffer);
        post_process_pass(frame, frame->post_process_cmd_buffer);
        wait_semaphore_count = 3;
        wait_semaphore[0] = frame->geometry_pass_completed;
        wait_semaphore_stage[0] = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        wait_semaphore[1] = frame->light_culling_completed;
        wait_semaphore_stage[1] = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        wait_semaphore[2] = frame->acquired_swapchain_image;
        wait_semaphore_stage[2] = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        submit_draw_commands(frame->post_process_cmd_buffer, frame->work_completed, present_wait_semaphore, wait_semaphore, wait_semaphore_stage, wait_semaphore_count);

        present_swapchain_image(image_idx, present_wait_semaphore);
    }
}


static VkExtent2D render_extent()
{
    return {
        math::min(renderer::window_width, renderer::max_render_width),
        math::min(renderer::window_height, renderer::max_render_height)
    };
}


static void geometry_pass(renderer::frame_t *frame, VkCommandBuffer cmd)
{
    const auto extent = render_extent();


    constexpr u32 attachment_image_barrier_count = 6;
    VkImageMemoryBarrier2 attachment_image_barriers[attachment_image_barrier_count] = {};
    VkDependencyInfo layout_transition_barrier_dependency_info = {};

    layout_transition_barrier_dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    layout_transition_barrier_dependency_info.imageMemoryBarrierCount = attachment_image_barrier_count;
    layout_transition_barrier_dependency_info.pImageMemoryBarriers = attachment_image_barriers;

    resource::image::layout_transition(attachment_image_barriers[0],
                                       renderer::attachment_image.color, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    resource::image::layout_transition(attachment_image_barriers[1],
                                       renderer::attachment_image.mraos, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);


    resource::image::layout_transition(attachment_image_barriers[2],
                                       renderer::attachment_image.material, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    resource::image::layout_transition(attachment_image_barriers[3],
                                       renderer::attachment_image.normal, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    resource::image::layout_transition(attachment_image_barriers[4],
                                       renderer::attachment_image.interaction[frame - renderer::frames], VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);


    resource::image::layout_transition(attachment_image_barriers[5],
                                       renderer::attachment_image.depth, VK_IMAGE_ASPECT_DEPTH_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                       VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);

    vulkan::vkCmdPipelineBarrier2(cmd, &layout_transition_barrier_dependency_info);


    namespace layout = resource::pipeline_layout::draw_mesh;
    VkRenderingAttachmentInfo color_attachment_info[layout::color_attachment_count] = {};
    auto &color_attachment = color_attachment_info[layout::color_attachment_idx];
    auto &mraos_attachment = color_attachment_info[layout::mraos_attachment_idx];
    auto &material_attachment = color_attachment_info[layout::material_attachment_idx];
    auto &normal_attachment = color_attachment_info[layout::normal_attachment_idx];
    auto &interaction_attachment = color_attachment_info[layout::interaction_attachment_idx];
    VkRenderingAttachmentInfo depth_attachment_info = {};

    color_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color_attachment.imageView = renderer::attachment_image_view.color;
    color_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color_attachment.clearValue.color.float32[0] = 0.39f;
    color_attachment.clearValue.color.float32[1] = 0.58f;
    color_attachment.clearValue.color.float32[2] = 0.93f;
    color_attachment.clearValue.color.float32[3] = 1.0f;

    mraos_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    mraos_attachment.imageView = renderer::attachment_image_view.mraos;
    mraos_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    mraos_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    mraos_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    mraos_attachment.clearValue.color.float32[0] = 0.0f;
    mraos_attachment.clearValue.color.float32[1] = 0.0f;
    mraos_attachment.clearValue.color.float32[2] = 0.0f;
    mraos_attachment.clearValue.color.float32[3] = 0.0f;

    material_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    material_attachment.imageView = renderer::attachment_image_view.material;
    material_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    material_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    material_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    material_attachment.clearValue.color.uint32[0] = resource::shader::invalid_material_idx;

    normal_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    normal_attachment.imageView = renderer::attachment_image_view.normal;
    normal_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    normal_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    normal_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    normal_attachment.clearValue.color.float32[0] = 0.0f;
    normal_attachment.clearValue.color.float32[1] = 0.0f;
    normal_attachment.clearValue.color.float32[2] = 0.0f;
    normal_attachment.clearValue.color.float32[3] = 0.0f;

    interaction_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    interaction_attachment.imageView = renderer::attachment_image_view.interaction[frame - renderer::frames];
    interaction_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    interaction_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    interaction_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    interaction_attachment.clearValue.color.uint32[0] = 0xffffffff;

    depth_attachment_info.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depth_attachment_info.imageView = renderer::attachment_image_view.depth;
    depth_attachment_info.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    depth_attachment_info.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth_attachment_info.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depth_attachment_info.clearValue.depthStencil.depth = 0.0f;
    depth_attachment_info.clearValue.depthStencil.stencil = 0;

    VkRenderingInfo rendering_info = {};
    rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    rendering_info.renderArea.extent = extent;
    rendering_info.layerCount = 1;
    rendering_info.colorAttachmentCount = layout::color_attachment_count;
    rendering_info.pColorAttachments = color_attachment_info;
    rendering_info.pDepthAttachment = &depth_attachment_info;

    vulkan::vkCmdBeginRendering(cmd, &rendering_info);


    VkRect2D scissor = {};
    VkViewport viewport = {};

    scissor.extent = extent;
    viewport.width = (f32)extent.width;
    viewport.height = (f32)extent.height;
    viewport.maxDepth = 1.0f;

    vulkan::vkCmdSetViewport(cmd, 0, 1, &viewport);
    vulkan::vkCmdSetScissor(cmd, 0, 1, &scissor);


    resource::pipeline_t *pipeline;
    resource::mesh_t *mesh;

    pipeline = resource::pipeline::find(metadata::resource_package::draw_character_pipeline_id);
    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->layout, 0, resource::pipeline_layout::draw_mesh::descriptor_count, frame->descriptor_set.draw_mesh_array, 0, nullptr);

    mesh = resource::mesh::find(metadata::resource_package::default_character_body_mesh_id);
    vulkan::vkCmdBindIndexBuffer(cmd, mesh->index_buffer, 0, VK_INDEX_TYPE_UINT16);

    vulkan::vkCmdDrawIndexedIndirect(cmd, frame->data_buffer, frame->data_offset.mesh_indirect_draw_cmds, 3, sizeof(resource::shader::mesh_indirect_draw_cmd_t));
    /*
        pipeline = resource::pipeline::find(metadata::resource_package::outer_mesh_outline_pipeline_id);
        vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->handle);
        vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->layout, 0, resource::pipeline_layout::draw_mesh::descriptor_count, frame->descriptor_set.draw_mesh_array, 0, nullptr);

        mesh = resource::mesh::find(metadata::resource_package::default_character_body_mesh_id);
        vulkan::vkCmdBindIndexBuffer(cmd, mesh->index_buffer, 0, VK_INDEX_TYPE_UINT16);

        vulkan::vkCmdDrawIndexedIndirect(cmd, frame->data_buffer, frame->data_offset.mesh_indirect_draw_cmds, 3, sizeof(resource::shader::mesh_indirect_draw_cmd_t));

    */
    vulkan::vkCmdEndRendering(cmd);
}


static void post_process_pass(renderer::frame_t *frame, VkCommandBuffer cmd)
{
    const auto extent = render_extent();


    constexpr u32 attachment_image_barrier_count = 6;
    VkImageMemoryBarrier2 attachment_image_barriers[attachment_image_barrier_count] = {};
    VkDependencyInfo layout_transition_barrier_dependency_info = {};

    layout_transition_barrier_dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    layout_transition_barrier_dependency_info.imageMemoryBarrierCount = attachment_image_barrier_count;
    layout_transition_barrier_dependency_info.pImageMemoryBarriers = attachment_image_barriers;

    resource::image::layout_transition(attachment_image_barriers[0],
                                       renderer::swapchain_image_array[frame->acquired_swapchain_image_idx], VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

    resource::image::layout_transition(attachment_image_barriers[1],
                                       renderer::attachment_image.color, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    resource::image::layout_transition(attachment_image_barriers[2],
                                       renderer::attachment_image.mraos, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    resource::image::layout_transition(attachment_image_barriers[3],
                                       renderer::attachment_image.material, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    resource::image::layout_transition(attachment_image_barriers[4],
                                       renderer::attachment_image.normal, VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    resource::image::layout_transition(attachment_image_barriers[5],
                                       renderer::attachment_image.depth, VK_IMAGE_ASPECT_DEPTH_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);

    vulkan::vkCmdPipelineBarrier2(cmd, &layout_transition_barrier_dependency_info);


    namespace layout = resource::pipeline_layout::light_accumulator;
    VkRenderingAttachmentInfo color_attachment_info[layout::color_attachment_count] = {};
    auto &color_attachment = color_attachment_info[layout::color_attachment_idx];

    color_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color_attachment.imageView = renderer::swapchain_image_view_array[frame->acquired_swapchain_image_idx];
    color_attachment.imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    VkRenderingInfo rendering_info = {};
    rendering_info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    rendering_info.renderArea.extent.width = renderer::window_width;
    rendering_info.renderArea.extent.height = renderer::window_height;
    rendering_info.layerCount = 1;
    rendering_info.colorAttachmentCount = layout::color_attachment_count;
    rendering_info.pColorAttachments = color_attachment_info;

    vulkan::vkCmdBeginRendering(cmd, &rendering_info);


    VkRect2D scissor = {};
    VkViewport viewport = {};

    scissor.extent.width = renderer::window_width;
    scissor.extent.height = renderer::window_height;
    viewport.width = (f32)renderer::window_width;
    viewport.height = (f32)renderer::window_height;
    viewport.maxDepth = 1.0f;

    vulkan::vkCmdSetViewport(cmd, 0, 1, &viewport);
    vulkan::vkCmdSetScissor(cmd, 0, 1, &scissor);


    resource::pipeline_layout::light_accumulator::push_constant_t light_accumulator_push_constant = {};
    light_accumulator_push_constant.light_count = scene::light_count();
    light_accumulator_push_constant.directional_light_count = scene::directional_light_count;
    light_accumulator_push_constant.resolution[0] = extent.width;
    light_accumulator_push_constant.resolution[1] = extent.height;
    light_accumulator_push_constant.grid_size[0] = math::divide_round_up(extent.width, resource::shader::light_culling_tile_size);
    light_accumulator_push_constant.grid_size[1] = math::divide_round_up(extent.height, resource::shader::light_culling_tile_size);
    light_accumulator_push_constant.slice_scale = (f32)(resource::shader::light_culling_slice_count - 1u) / math::log2(scene::main_camera.far_z / scene::main_camera.near_z);
    light_accumulator_push_constant.slice_inverse_scale = 1.0f / light_accumulator_push_constant.slice_scale;
    light_accumulator_push_constant.exposure = -3.0f;
    light_accumulator_push_constant.output_to_render_scale[0] = (f32)extent.width / (f32)renderer::window_width;
    light_accumulator_push_constant.output_to_render_scale[1] = (f32)extent.height / (f32)renderer::window_height;


    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, frame->pipeline.light_accumulator.handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, frame->pipeline.light_accumulator.layout, 0, resource::pipeline_layout::light_accumulator::descriptor_count, frame->descriptor_set.light_accumulator_array, 0,
                                    nullptr);
    vulkan::vkCmdPushConstants(cmd, frame->pipeline.light_accumulator.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(light_accumulator_push_constant), &light_accumulator_push_constant);
    vulkan::vkCmdDraw(cmd, 3, 1, 0, 0);


    vulkan::vkCmdEndRendering(cmd);


    layout_transition_barrier_dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    layout_transition_barrier_dependency_info.imageMemoryBarrierCount = 1;
    layout_transition_barrier_dependency_info.pImageMemoryBarriers = attachment_image_barriers;

    resource::image::layout_transition(attachment_image_barriers[0],
                                       renderer::swapchain_image_array[frame->acquired_swapchain_image_idx], VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0);

    vulkan::vkCmdPipelineBarrier2(cmd, &layout_transition_barrier_dependency_info);
}


static void transfer_frame_uniform(renderer::frame_t *frame)
{
    const auto extent = render_extent();


    assert(renderer::window_width > 0 && renderer::window_height > 0);
    assert(math::is_finite(scene::main_camera.far_z) && scene::main_camera.far_z > scene::main_camera.near_z);
    const auto gpu_transfer_work = frame->gpu_transfer_work;

    const auto frame_data_uniform = resource::gpu_transfer_work::memory_pointer<resource::shader::frame_uniform_t>(*gpu_transfer_work);
    const auto frame_data_uniform_src_offset = resource::gpu_transfer_work::memory_offset(*gpu_transfer_work);

    frame_data_uniform->camera_position = scene::main_camera.position;
    frame_data_uniform->viewport_size.width = (f32)extent.width;
    frame_data_uniform->viewport_size.height = (f32)extent.height;
    frame_data_uniform->ndc_scale.width = 2.0f / (f32)extent.width;
    frame_data_uniform->ndc_scale.height = 2.0f / (f32)extent.height;
    frame_data_uniform->camera_near_z = scene::main_camera.near_z;
    frame_data_uniform->camera_far_z = scene::main_camera.far_z;

    frame_data_uniform->projection = math::matrix4x4::perspective((f32) renderer::window_width / (f32) renderer::window_height, scene::main_camera.fov, scene::main_camera.near_z);
    frame_data_uniform->inverse_projection = math::matrix4x4::inverse_perspective((f32) renderer::window_width / (f32) renderer::window_height, scene::main_camera.fov, scene::main_camera.near_z);
    frame_data_uniform->view = math::matrix4x4::look_at(scene::main_camera.position, scene::main_camera.rotation);
    frame_data_uniform->view_projection = frame_data_uniform->projection * frame_data_uniform->view;


    resource::gpu_transfer_work_t::cmd_t transfer_cmd = {};
    transfer_cmd.buffer.dst = frame->data_buffer;
    transfer_cmd.buffer.dst_offset = frame->data_offset.frame_uniform;
    transfer_cmd.buffer.src_offset = frame_data_uniform_src_offset;
    transfer_cmd.buffer.src_size = sizeof(resource::shader::frame_uniform_t);
    resource::gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, transfer_cmd);


    constexpr u32 mesh_instance_count = 3;
    const auto mesh_instance = resource::gpu_transfer_work::memory_pointer<resource::shader::mesh_instance_t>(*gpu_transfer_work, mesh_instance_count);
    const auto mesh_instance_src_offset = resource::gpu_transfer_work::memory_offset(*gpu_transfer_work);

    math::matrix4x4_t m;
    math::quaternion_t q = {1.0f, 0.0f, 0.0f, 0.0f};

    static f32 rr = 0.0f;
    rr += 0.0015f;
    q = math::quaternion::from_euler(0.0f, rr, 0.0f);


    m = math::matrix4x4::world_transform(0.0f, 0.0f, 0.0f, 0.5, q);


    mesh_instance[0].packed0.x = m.columns[0].x;
    mesh_instance[0].packed0.y = m.columns[1].x;
    mesh_instance[0].packed0.z = m.columns[2].x;
    mesh_instance[0].packed0.w = m.columns[3].x;
    mesh_instance[0].packed1.x = m.columns[0].y;
    mesh_instance[0].packed1.y = m.columns[1].y;
    mesh_instance[0].packed1.z = m.columns[2].y;
    mesh_instance[0].packed1.w = m.columns[3].y;
    mesh_instance[0].packed2.x = m.columns[0].z;
    mesh_instance[0].packed2.y = m.columns[1].z;
    mesh_instance[0].packed2.z = m.columns[2].z;
    mesh_instance[0].packed2.w = m.columns[3].z;

    auto body_mesh = resource::mesh::find(metadata::resource_package::default_character_body_mesh_id);
    auto hair_mesh = resource::mesh::find(metadata::resource_package::hair_mesh_id);
    auto clothes_mesh = resource::mesh::find(metadata::resource_package::clothes_mesh_id);

    auto body_material = resource::material::find(metadata::resource_package::default_character_body_material_id);
    auto hair_material = resource::material::find(metadata::resource_package::default_character_hair_material_id);
    auto clothes_material = resource::material::find(metadata::resource_package::default_character_clothes_material_id);

    mesh_instance[0].position_vertex_ssbo_idx = body_mesh->position_vertex_ssbo_idx;
    mesh_instance[0].attribute_vertex_ssbo_idx = body_mesh->attribute_vertex_ssbo_idx;
    mesh_instance[0].material_idx = body_material->descriptor_index;
    mesh_instance[0].interaction_id = 0;
    mesh_instance[0].outline_pixel_size = 1;

    mesh_instance[1] = mesh_instance[0];
    mesh_instance[1].material_idx = hair_material->descriptor_index;
    mesh_instance[2] = mesh_instance[0];
    mesh_instance[2].material_idx = clothes_material->descriptor_index;


    m = math::matrix4x4::world_transform(0.0f, 8.1184f / 2.0f, -0.023793f / 2.0f, 0.5f, q);
    mesh_instance[1].packed0.x = m.columns[0].x;
    mesh_instance[1].packed0.y = m.columns[1].x;
    mesh_instance[1].packed0.z = m.columns[2].x;
    mesh_instance[1].packed0.w = m.columns[3].x;
    mesh_instance[1].packed1.x = m.columns[0].y;
    mesh_instance[1].packed1.y = m.columns[1].y;
    mesh_instance[1].packed1.z = m.columns[2].y;
    mesh_instance[1].packed1.w = m.columns[3].y;
    mesh_instance[1].packed2.x = m.columns[0].z;
    mesh_instance[1].packed2.y = m.columns[1].z;
    mesh_instance[1].packed2.z = m.columns[2].z;
    mesh_instance[1].packed2.w = m.columns[3].z;


    transfer_cmd.buffer.dst = frame->data_buffer;
    transfer_cmd.buffer.dst_offset = frame->data_offset.mesh_instances;
    transfer_cmd.buffer.src_offset = mesh_instance_src_offset;
    transfer_cmd.buffer.src_size = sizeof(resource::shader::mesh_instance_t) * mesh_instance_count;
    resource::gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, transfer_cmd);


    constexpr u32 mesh_indirect_draw_cmd_count = 3;
    const auto mesh_indirect_draw_cmd = resource::gpu_transfer_work::memory_pointer<resource::shader::mesh_indirect_draw_cmd_t>(*gpu_transfer_work, mesh_indirect_draw_cmd_count);
    const auto mesh_indirect_draw_cmd_src_offset = resource::gpu_transfer_work::memory_offset(*gpu_transfer_work);


    mesh_indirect_draw_cmd[0].index_count = body_mesh->index_count;
    mesh_indirect_draw_cmd[0].first_index = body_mesh->first_index;
    mesh_indirect_draw_cmd[0].vertex_offset = body_mesh->first_vertex;
    mesh_indirect_draw_cmd[0].first_instance = 0;

    mesh_indirect_draw_cmd[1].index_count = hair_mesh->index_count;
    mesh_indirect_draw_cmd[1].first_index = hair_mesh->first_index;
    mesh_indirect_draw_cmd[1].vertex_offset = hair_mesh->first_vertex;
    mesh_indirect_draw_cmd[1].first_instance = 1;

    mesh_indirect_draw_cmd[2].index_count = clothes_mesh->index_count;
    mesh_indirect_draw_cmd[2].first_index = clothes_mesh->first_index;
    mesh_indirect_draw_cmd[2].vertex_offset = clothes_mesh->first_vertex;
    mesh_indirect_draw_cmd[2].first_instance = 2;


    transfer_cmd.buffer.dst = frame->data_buffer;
    transfer_cmd.buffer.dst_offset = frame->data_offset.mesh_indirect_draw_cmds;
    transfer_cmd.buffer.src_offset = mesh_indirect_draw_cmd_src_offset;
    transfer_cmd.buffer.src_size = sizeof(resource::shader::mesh_indirect_draw_cmd_t) * mesh_indirect_draw_cmd_count;
    resource::gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, transfer_cmd);


    constexpr u32 mesh_indirect_draw_cmd_data_count = 3;
    const auto mesh_indirect_draw_cmd_data = resource::gpu_transfer_work::memory_pointer<resource::shader::mesh_indirect_draw_cmd_data_t>(*gpu_transfer_work, mesh_indirect_draw_cmd_data_count);
    const auto mesh_indirect_draw_cmd_data_src_offset = resource::gpu_transfer_work::memory_offset(*gpu_transfer_work);

    mesh_indirect_draw_cmd_data[0].initial_instance_count = 1;
    mesh_indirect_draw_cmd_data[1].initial_instance_count = 1;
    mesh_indirect_draw_cmd_data[2].initial_instance_count = 1;

    transfer_cmd.buffer.dst = frame->data_buffer;
    transfer_cmd.buffer.dst_offset = frame->data_offset.mesh_indirect_draw_cmds_data;
    transfer_cmd.buffer.src_offset = mesh_indirect_draw_cmd_data_src_offset;
    transfer_cmd.buffer.src_size = sizeof(resource::shader::mesh_indirect_draw_cmd_data_t) * mesh_indirect_draw_cmd_data_count;
    resource::gpu_transfer_work::send_buffer_cmd(*gpu_transfer_work, transfer_cmd);
}


static void transfer_frame_data(renderer::frame_t *frame)
{
    const auto gpu_transfer_work = frame->gpu_transfer_work;

    if (!resource::gpu_transfer_work::begin(*gpu_transfer_work))
        logger::critical_error(logger::code::frame_data_transfer, 0);

    readback_interaction_buffer(frame);
    transfer_frame_uniform(frame);
    vulkan::vkCmdFillBuffer(gpu_transfer_work->cmd_buffer, frame->data_buffer, frame->data_offset.light_index_counter, sizeof(u32), 0);

    if (!resource::gpu_transfer_work::submit(*gpu_transfer_work, true))
        logger::critical_error(logger::code::frame_data_transfer, 0);
}


static void begin_draw_commands(VkCommandBuffer cmd)
{
    VkCommandBufferBeginInfo command_buffer_begin_info = {};
    command_buffer_begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    command_buffer_begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    auto result = vulkan::vkBeginCommandBuffer(cmd, &command_buffer_begin_info);
    if (result)
    {
        logger::critical_error(logger::code::vkBeginCommandBuffer_graphics, result);
    }
}


static void submit_draw_commands(VkCommandBuffer cmd, VkFence signal_fence, VkSemaphore signal_semaphore, VkSemaphore *wait_for_semaphore, VkPipelineStageFlags2 *wait_stage, const u32 wait_semaphore_count)
{
    auto result = vulkan::vkEndCommandBuffer(cmd);
    if (result)
    {
        logger::critical_error(logger::code::vkEndCommandBuffer_graphics, result);
    }


    constexpr u32 max_wait_semaphore_count = 4;
    assert(max_wait_semaphore_count >= wait_semaphore_count);

    VkSemaphoreSubmitInfo wait_semaphore_info[max_wait_semaphore_count] = {};
    VkCommandBufferSubmitInfo cmd_buffer_submit_info = {};
    VkSemaphoreSubmitInfo signal_semaphore_info = {};
    VkSubmitInfo2 submit_info = {};

    for (u32 i = 0; i < wait_semaphore_count; ++i)
    {
        wait_semaphore_info[i].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        wait_semaphore_info[i].semaphore = wait_for_semaphore[i];
        wait_semaphore_info[i].stageMask = wait_stage[i];
    }

    cmd_buffer_submit_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    cmd_buffer_submit_info.commandBuffer = cmd;

    signal_semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal_semaphore_info.semaphore = signal_semaphore;
    signal_semaphore_info.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit_info.waitSemaphoreInfoCount = wait_semaphore_count;
    submit_info.pWaitSemaphoreInfos = wait_semaphore_info;
    submit_info.commandBufferInfoCount = 1;
    submit_info.pCommandBufferInfos = &cmd_buffer_submit_info;
    submit_info.signalSemaphoreInfoCount = 1;
    submit_info.pSignalSemaphoreInfos = &signal_semaphore_info;

    renderer::lock_queue_mutex();
    if (nullptr != signal_fence)
    {
        reset_fence(signal_fence);
    }

    result = vulkan::vkQueueSubmit2(renderer::default_queue, 1, &submit_info, signal_fence);
    renderer::unlock_queue_mutex();

    if (result)
    {
        logger::critical_error(logger::code::vkQueueSubmit2_graphics, result);
    }
}


static b8 acquire_swapchain_image(renderer::frame_t *frame)
{
    const auto result = vulkan::vkAcquireNextImageKHR(renderer::device, renderer::swapchain, 0, frame->acquired_swapchain_image, nullptr, &frame->acquired_swapchain_image_idx);

    if (VK_SUCCESS != result)
    {
        if (result == VK_TIMEOUT || result == VK_NOT_READY)
        {
            return false;
        }
        if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            return false;
        }
        logger::critical_error(logger::code::vkAcquireNextImageKHR, result);
    }
    return true;
}


static void present_swapchain_image(const u32 image_idx, const VkSemaphore wait_semaphore)
{
    VkPresentInfoKHR present_info = {};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = &wait_semaphore;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = &renderer::swapchain;
    present_info.pImageIndices = &image_idx;

    renderer::lock_queue_mutex();
    const VkResult result = vulkan::vkQueuePresentKHR(renderer::default_queue, &present_info);
    renderer::unlock_queue_mutex();

    if (result != VK_SUCCESS &&
        result != VK_SUBOPTIMAL_KHR &&
        result != VK_ERROR_OUT_OF_DATE_KHR)
    {
        logger::critical_error(logger::code::vkQueuePresentKHR, result);
    }
}


static void reset_commands(renderer::frame_t *frame)
{
    vulkan::vkResetCommandPool(renderer::device, frame->default_command_pool, 0);
}


static void wait_for_fence(renderer::frame_t *frame)
{
    VkResult result;

    result = vulkan::vkWaitForFences(renderer::device, 1, &frame->work_completed, VK_TRUE, UINT64_MAX);
    if (result)
    {
        logger::critical_error(logger::code::vkWaitForFences_frame, result);
    }
}


static void reset_fence(VkFence fence)
{
    VkResult result;

    result = vulkan::vkResetFences(renderer::device, 1, &fence);
    if (result)
    {
        logger::critical_error(logger::code::vkResetFences_frame, result);
    }
}


static void readback_interaction_buffer(renderer::frame_t *frame)
{
    const auto gpu_transfer_work = frame->gpu_transfer_work;
    const auto cmd = gpu_transfer_work->cmd_buffer;

    constexpr u32 attachment_image_barrier_count = 1;
    VkImageMemoryBarrier2 attachment_image_barriers[attachment_image_barrier_count] = {};
    VkDependencyInfo layout_transition_barrier_dependency_info = {};

    layout_transition_barrier_dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    layout_transition_barrier_dependency_info.imageMemoryBarrierCount = attachment_image_barrier_count;
    layout_transition_barrier_dependency_info.pImageMemoryBarriers = attachment_image_barriers;

    resource::image::layout_transition(attachment_image_barriers[0],
                                       renderer::attachment_image.interaction[frame - renderer::frames], VK_IMAGE_ASPECT_COLOR_BIT,
                                       VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                       VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                       VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);

    vulkan::vkCmdPipelineBarrier2(cmd, &layout_transition_barrier_dependency_info);


    resource::gpu_transfer_work_t::cmd_t transfer_cmd = {};
    transfer_cmd.attachment_readback.dst = gpu_transfer_work->src_buffer;
    transfer_cmd.attachment_readback.dst_offset = 0;
    transfer_cmd.attachment_readback.src = renderer::attachment_image.interaction[frame - renderer::frames];
    transfer_cmd.attachment_readback.src_x_offset = 0;
    transfer_cmd.attachment_readback.src_y_offset = 0;
    transfer_cmd.attachment_readback.src_width = 1;
    transfer_cmd.attachment_readback.src_height = 1;
    transfer_cmd.attachment_readback.src_size = sizeof(u32);
    transfer_cmd.memory_barrier.stage_mask = VK_PIPELINE_STAGE_2_HOST_BIT;
    transfer_cmd.memory_barrier.access_mask = VK_ACCESS_2_HOST_READ_BIT;
    resource::gpu_transfer_work::read_attachment_cmd(*gpu_transfer_work, transfer_cmd);
}


static void begin_compute_commands(VkCommandBuffer cmd)
{
    VkCommandBufferBeginInfo command_buffer_begin_info = {};
    command_buffer_begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    command_buffer_begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    auto result = vulkan::vkBeginCommandBuffer(cmd, &command_buffer_begin_info);
    if (result)
    {
        logger::critical_error(logger::code::vkBeginCommandBuffer_compute, result);
    }
}


static void mesh_culling(renderer::frame_t *frame, VkCommandBuffer cmd)
{
    resource::pipeline_layout::mesh_culling::push_constant_t mesh_culling_push_constant = {};
    mesh_culling_push_constant.instance_count = 3;
    mesh_culling_push_constant.indirect_draw_cmd_count = 3;

    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.mesh_culling.handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.mesh_culling.layout, 0, resource::pipeline_layout::mesh_culling::descriptor_count, frame->descriptor_set.mesh_culling_array, 0, nullptr);
    vulkan::vkCmdPushConstants(cmd, frame->pipeline.mesh_culling.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(mesh_culling_push_constant), &mesh_culling_push_constant);
    vulkan::vkCmdDispatch(cmd, (mesh_culling_push_constant.indirect_draw_cmd_count + frame->pipeline.compute_wave_size - 1) / frame->pipeline.compute_wave_size, 1, 1);
}


static void dispatch_light_culling(VkCommandBuffer cmd, const u32 item_count, const u32 max_workgroup_count_x, const u32 max_workgroup_count_y)
{
    assert(item_count > 0);
    assert(max_workgroup_count_x > 0);
    constexpr u32 subgroup_size = 32u;
    constexpr u32 workgroup_size = resource::shader::light_culling_workgroup_size;
    constexpr u32 subgroups_per_workgroup = workgroup_size / subgroup_size;
    const u32 group_count = (item_count - 1u) / subgroups_per_workgroup + 1u;
    const u32 group_count_x = math::min(group_count, max_workgroup_count_x);
    const u32 group_count_y = (group_count - 1u) / group_count_x + 1u;
    assert(group_count_y <= max_workgroup_count_y);

    vulkan::vkCmdDispatch(cmd, group_count_x, group_count_y, 1);
}


static void dispatch_light_compaction(VkCommandBuffer cmd, const u32 tile_count, const u32 slice_count, const u32 max_workgroup_count_x, const u32 max_workgroup_count_y)
{
    constexpr u32 subgroup_size = 32u;
    constexpr u32 workgroup_size = resource::shader::light_culling_workgroup_size;
    constexpr u32 subgroups_per_workgroup = workgroup_size / subgroup_size;
    const u32 group_count_x = math::divide_round_up(tile_count, subgroups_per_workgroup);
    const u32 group_count_y = slice_count;
    assert(group_count_x <= max_workgroup_count_x);
    assert(group_count_y <= max_workgroup_count_y);

    vulkan::vkCmdDispatch(cmd, group_count_x, group_count_y, 1);
}


static void prepare_lights(renderer::frame_t *frame, VkCommandBuffer cmd)
{
    const auto extent = render_extent();


    VkBufferMemoryBarrier2 buffer_memory_barrier[2] = {};
    VkDependencyInfo barrier_dependency_info = {};
    for (u32 i = 0; i < 2; ++i)
    {
        buffer_memory_barrier[i].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
        buffer_memory_barrier[i].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        buffer_memory_barrier[i].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        buffer_memory_barrier[i].srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        buffer_memory_barrier[i].srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        buffer_memory_barrier[i].dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        buffer_memory_barrier[i].dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    }
    barrier_dependency_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    barrier_dependency_info.bufferMemoryBarrierCount = 2;
    barrier_dependency_info.pBufferMemoryBarriers = buffer_memory_barrier;


    resource::pipeline_layout::light_preparation::push_constant_t light_preparation_push_constant = {};
    resource::pipeline_layout::light_culling::push_constant_t light_culling_push_constant = {};


    light_preparation_push_constant.light_count = scene::light_count();
    light_culling_push_constant.light_index_capacity = resource::shader::light_culling_max_light_index_capacity;
    light_culling_push_constant.light_count = scene::light_count();
    light_culling_push_constant.directional_light_count = scene::directional_light_count;
    light_culling_push_constant.resolution[0] = extent.width;
    light_culling_push_constant.resolution[1] = extent.height;
    light_culling_push_constant.grid_size[0] = math::divide_round_up(extent.width, resource::shader::light_culling_tile_size);
    light_culling_push_constant.grid_size[1] = math::divide_round_up(extent.height, resource::shader::light_culling_tile_size);
    light_culling_push_constant.slice_scale = (f32)(resource::shader::light_culling_slice_count - 1u) / math::log2(scene::main_camera.far_z / scene::main_camera.near_z);
    light_culling_push_constant.slice_inverse_scale = 1.0f / light_culling_push_constant.slice_scale;

    const u32 tile_count = light_culling_push_constant.grid_size[0] * light_culling_push_constant.grid_size[1];
    const u32 cluster_count = tile_count * resource::shader::light_culling_slice_count;
    assert(cluster_count <= resource::shader::light_culling_max_cluster_count);
    assert((u64)resource::shader::light_culling_max_cluster_count * resource::shader::max_light_count <= 0xffffffffU);


    if (scene::light_count())
    {
        vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_preparation.handle);
        vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_preparation.layout, 0, resource::pipeline_layout::light_preparation::descriptor_count, frame->descriptor_set.light_preparation_array, 0,
                                        nullptr);
        vulkan::vkCmdPushConstants(cmd, frame->pipeline.light_preparation.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(light_preparation_push_constant), &light_preparation_push_constant);
        vulkan::vkCmdDispatch(cmd, math::divide_round_up(light_preparation_push_constant.light_count, frame->pipeline.compute_wave_size), 1, 1);

        buffer_memory_barrier[0].buffer = frame->data_buffer;
        buffer_memory_barrier[0].offset = frame->data_offset.lights;
        buffer_memory_barrier[0].size = sizeof(resource::shader::light_t) * light_preparation_push_constant.light_count;
        barrier_dependency_info.bufferMemoryBarrierCount = 1;
        vulkan::vkCmdPipelineBarrier2(cmd, &barrier_dependency_info);
    }


    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_slice_culling.handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_slice_culling.layout, 0, resource::pipeline_layout::light_culling::descriptor_count, frame->descriptor_set.light_culling_array, 0, nullptr);
    vulkan::vkCmdPushConstants(cmd, frame->pipeline.light_slice_culling.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(light_culling_push_constant), &light_culling_push_constant);
    dispatch_light_culling(cmd, resource::shader::light_culling_slice_count, frame->pipeline.max_workgroup_size_x, frame->pipeline.max_workgroup_size_y);

    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_tile_culling.handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_tile_culling.layout, 0, resource::pipeline_layout::light_culling::descriptor_count, frame->descriptor_set.light_culling_array, 0, nullptr);
    vulkan::vkCmdPushConstants(cmd, frame->pipeline.light_tile_culling.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(light_culling_push_constant), &light_culling_push_constant);
    dispatch_light_culling(cmd, tile_count, frame->pipeline.max_workgroup_size_x, frame->pipeline.max_workgroup_size_y);

    if (scene::light_count())
    {
        const u32 word_count = (scene::light_count() + 31u) / 32u;
        buffer_memory_barrier[0].buffer = frame->data_buffer;
        buffer_memory_barrier[0].offset = frame->data_offset.light_slice_masks;
        buffer_memory_barrier[0].size = resource::shader::light_culling_slice_count * word_count * sizeof(u32);
        buffer_memory_barrier[1].buffer = frame->data_buffer;
        buffer_memory_barrier[1].offset = frame->data_offset.light_tile_masks;
        buffer_memory_barrier[1].size = tile_count * word_count * sizeof(u32);
        barrier_dependency_info.bufferMemoryBarrierCount = 2;
        vulkan::vkCmdPipelineBarrier2(cmd, &barrier_dependency_info);
    }


    vulkan::vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_cluster_compaction.handle);
    vulkan::vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, frame->pipeline.light_cluster_compaction.layout, 0, resource::pipeline_layout::light_culling::descriptor_count, frame->descriptor_set.light_culling_array, 0, nullptr);
    vulkan::vkCmdPushConstants(cmd, frame->pipeline.light_cluster_compaction.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(light_culling_push_constant), &light_culling_push_constant);
    dispatch_light_compaction(cmd, tile_count, resource::shader::light_culling_slice_count, frame->pipeline.max_workgroup_size_x, frame->pipeline.max_workgroup_size_y);
}


static void submit_compute_commands(VkCommandBuffer cmd, VkFence signal_fence, VkSemaphore signal_semaphore, VkSemaphore *wait_for_semaphore, VkPipelineStageFlags2 *wait_stage, const u32 wait_semaphore_count)
{
    VkResult result = vulkan::vkEndCommandBuffer(cmd);
    if (result)
    {
        logger::critical_error(logger::code::vkEndCommandBuffer_compute, result);
    }


    constexpr u32 max_wait_semaphore_count = 4;
    assert(max_wait_semaphore_count >= wait_semaphore_count);

    VkSemaphoreSubmitInfo wait_semaphore_info[max_wait_semaphore_count] = {};
    VkCommandBufferSubmitInfo cmd_buffer_submit_info = {};
    VkSemaphoreSubmitInfo signal_semaphore_info = {};
    VkSubmitInfo2 submit_info = {};

    for (u32 i = 0; i < wait_semaphore_count; ++i)
    {
        wait_semaphore_info[i].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        wait_semaphore_info[i].semaphore = wait_for_semaphore[i];
        wait_semaphore_info[i].stageMask = wait_stage[i];
    }

    cmd_buffer_submit_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    cmd_buffer_submit_info.commandBuffer = cmd;

    signal_semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal_semaphore_info.semaphore = signal_semaphore;
    signal_semaphore_info.stageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit_info.waitSemaphoreInfoCount = wait_semaphore_count;
    submit_info.pWaitSemaphoreInfos = wait_semaphore_info;
    submit_info.commandBufferInfoCount = 1;
    submit_info.pCommandBufferInfos = &cmd_buffer_submit_info;
    submit_info.signalSemaphoreInfoCount = 1;
    submit_info.pSignalSemaphoreInfos = &signal_semaphore_info;

    renderer::lock_queue_mutex();
    result = vulkan::vkQueueSubmit2(renderer::default_queue, 1, &submit_info, signal_fence);
    renderer::unlock_queue_mutex();

    if (result)
    {
        logger::critical_error(logger::code::vkQueueSubmit2_compute, result);
    }
}
