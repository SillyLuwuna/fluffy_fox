#pragma once

#include "gfx/world/camera.hpp"
#include "gfx/descriptor_allocator.hpp"
#include "gfx/world/directional_light.hpp"
#include "gfx/world/material.hpp"
#include "gfx/world/mesh.hpp"
#include "gfx/world/transform.hpp"
#include "gfx/buffers/uniform_buffer.hpp"
#include "gfx/ui/transform.hpp"
#include "gfx/window.hpp"
#include "gfx/command.hpp"
#include "gfx/instance.hpp"
#include "gfx/pipeline.hpp"
#include "gfx/swapchain.hpp"
#include "gfx/world/model.hpp"
#include "gfx/world/point_light.hpp"
#include "gfx/buffers/storage_buffer.hpp"
#include "gfx/ui/text.hpp"
#include "gfx/ui/material.hpp"
#include "gfx/ui/quad.hpp"
#include "gfx/ui/rect.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <fluff/types.hpp>
#include <vector>

using namespace fluff::types;


namespace fluffy_fox::gfx
{
	struct DrawCmd
	{
		ResourceHandle<Mesh> mesh;
		ResourceHandle<Material> material;
		glm::mat4 model;
	};

	struct UIDrawCmd // TODO change to ui renderer? with ui namespace
	{
		// either text or quad + material
		std::shared_ptr<const ui::Text> text; // TODO replace text with quad + material
		std::shared_ptr<const ui::Quad> quad;
		std::shared_ptr<const ui::Material> material;
		glm::mat3 model;
	};

	struct FrameData
	{
		vk::raii::Fence in_flight_fence;
		vk::raii::Semaphore present_complete_semaphor;
		Command command;

		UniformBuffer<Camera> camera;
		StorageBuffer<PointLight> point_lights;
		UniformBuffer<u32> point_lights_count;
		StorageBuffer<DirectionalLight> directional_lights;
		UniformBuffer<u32> directional_lights_count;

		vk::DescriptorSet global_set;

		std::vector<DrawCmd> draws;
		std::vector<UIDrawCmd> ui_draws;
	};

	struct DrawOpts
	{
		// glm::vec3 tint = {0, 0, 0};
	};

	class Renderer
	{
	private:
		static constexpr u32 max_lights = 16;
		static constexpr u32 global_set = 0;
		static constexpr u32 material_set = 1;
		static constexpr u32 ui_set = 0;

		u32 frames_in_flight_;
		u32 curr_frame_;

		Window& window_;
		Instance instance_;
		vk::raii::SurfaceKHR surface_;
		Device device_;
		Swapchain swapchain_;
		ResourceHandle<Shader> gfx_shader_;
		Pipeline gfx_pipeline_;
		ResourceHandle<Shader> ui_shader_;
		Pipeline ui_pipeline_;

		//TODO MAKE OPTIONAL
		DescriptorAllocator global_allocator_;
		DescriptorAllocator material_allocator_;
		std::optional<DescriptorAllocator> ui_allocator_;

		std::vector<FrameData> frames_;

		std::vector<vk::raii::Semaphore> render_finished_semaphores_;

		Camera camera_; // what the user last set -> TODO should be in it's own struct
		std::vector<DrawCmd> pending_draws_;
		std::vector<UIDrawCmd> pending_ui_draws_;
		glm::vec3 clear_color_;
		std::vector<PointLight> point_lights_;
		std::vector<DirectionalLight> directional_lights_;

		bool framebuffer_resized_;

		static ResourceHandle<Shader> create_gfx_shader(const Device& device);
		static ResourceHandle<Shader> create_ui_shader(const Device& device);

		static std::optional<DescriptorAllocator> create_allocator(
			const Device& device,
			const Shader& shader,
			u32 frames_in_flight
		);

		static Pipeline create_gfx_pipeline(
			const Device& device,
			const Swapchain& swapchain,
			ResourceHandle<Shader> shader
		);

		static Pipeline create_ui_pipeline(
			const Device& device,
			const Swapchain& swapchain,
			ResourceHandle<Shader> shader
		);

		std::vector<FrameData> create_frames(u32 count);
		std::vector<Command> create_commands(const Device& device, u32 max_frames_in_flight) const;
		std::vector<vk::raii::Semaphore> create_present_complete_semaphores(const Device& device, u32 max_frames_in_flight);
		std::vector<vk::raii::Semaphore> create_render_finished_semaphores(const Device& device, u64 swapchain_image_count);
		std::vector<vk::raii::Fence> create_in_flight_fences(const Device& device, u32 max_frames_in_flight);

		void recreate_swapchain();
		void record_command_buffer(u64 image_index);
		void update_uniform_buffers();
		void set_window_settings();

		void on_window_resize(i32, i32);
		void on_window_focus(bool focus);

		void prepare_materials(Mesh& mesh);

	public:
		Renderer(
			// Window&& window,
			Window& window,
			const std::string& app_name,
			Instance::Version version,
			u32 frames_in_flight,
			bool enable_validation_layers = false
		);
		~Renderer();

		static Instance::Version make_version(u32 major, u32 minor, u32 patch);

		inline const Device& device() const { return device_; }
		inline DescriptorAllocator& material_allocator() { return material_allocator_; }
		inline std::optional<DescriptorAllocator*> ui_allocator()
		{
			return ui_allocator_.has_value()
				? std::optional<DescriptorAllocator*>(&*ui_allocator_)
				: std::optional<DescriptorAllocator*>(std::nullopt);
		}
		inline u32 frame() const { return curr_frame_; }
		inline u32 frames_in_flight() const { return frames_in_flight_; }

		void set_clear_color(const glm::vec3& color);
		void set_camera(const Camera& camera);
		void add_light(const PointLight& point_light);
		void add_light(const DirectionalLight& directional_light);

		void draw(
			const ResourceHandle<Mesh> mesh,
			const ResourceHandle<Material> material,
			const Transform& transform,
			const DrawOpts& draw_options = {}
		);
		void draw(
			const Model& model,
			const Transform& transform
		);
		void draw(
			std::shared_ptr<ui::Text> text,
			const ui::Transform& transform
		);
		void draw(
			std::shared_ptr<const ui::Quad> quad,
			std::shared_ptr<const ui::Material> material,
			const ui::Transform& transform
		);
		void draw(
			const ui::Rect rect,
			const ui::Transform& transform
		);
		void draw_frame();
	};
}
