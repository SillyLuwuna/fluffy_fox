// #pragma once
//
// #include "gfx/gpu/gpu_image.hpp"
//
// #include <fluff/types.hpp>
// using namespace fluff::types;
//
// namespace fluffy_fox::gfx
// {
// 	enum class RenderTargetType : u8
// 	{
// 		Color,
// 		Depth
// 	};
//
// 	// 1 max (depth or color)
// 	struct RenderTargetInfo // TODO or pass in a GpuImage
// 	{
// 		RenderTargetType type;
// 		vk::Format format;
// 		vk::Extent2D extent;
// 		vk::Image image;
// 		vk::ImageView image_view;
// 	};
//
// 	// 1 max (TODO check if all have same msaa_sample_count when passing GpuImage)
// 	struct RenderTargetDrawOpts // TODO default when passing GpuImage
// 	{
// 		vk::SampleCountFlags msaa_sample_count; // TODO if multisampling detected, do cached buffers
// 		vk::Viewport viewport;
// 		vk::Rect2D scissor;
// 	};
//
// 	// 1 max (depth or color)
// 	struct RenderTargetOpts
// 	{
// 		vk::AttachmentLoadOp load_op;
// 		vk::AttachmentStoreOp store_op;
// 	};
//
// 	struct RenderTargetExtras
// 	{
// 		bool depth_testing; // TODO if type is not color, then this being true is nonsensical
// 	};
//
// 	// struct RenderTargetColorOpts2
// 	// {
// 	// 	// RenderTargetType type;
// 	// 	vk::Format format;
// 	// 	vk::Extent2D extent;
// 	// 	vk::Image image;
// 	// 	vk::ImageView image_view;
// 	// 	vk::Image depth_image;
// 	// 	vk::ImageView depth_image_view;
// 	// 	vk::AttachmentLoadOp load_op = vk::AttachmentLoadOp::eClear;
// 	// 	vk::AttachmentStoreOp store_op = vk::AttachmentStoreOp::eStore;
// 	// 	vk::SampleCountFlags msaa_sample_count = vk::SampleCountFlagBits::e1;
// 	// 	vk::Rect2D scissor = {
// 	// 		.offset = vk::Offset2D { 0, 0 },
// 	// 		.extent = extent // FIXME uses self
// 	// 	};
// 	// 	vk::Viewport viewport = {
// 	// 		.x = 0.0f,
// 	// 		.y = static_cast<float>(extent.height),
// 	// 		.width = static_cast<float>(extent.width),
// 	// 		.height = -static_cast<float>(extent.height),
// 	// 		.minDepth = 0.0f,
// 	// 		.maxDepth = 1.0f
// 	// 	};
// 	// };
// 	//
// 	// struct RenderTargetDepthOpts
// 	// {
// 	// 	vk::Format format;
// 	// 	vk::Extent2D extent;
// 	// 	vk::Image image;
// 	// 	vk::ImageView image_view;
// 	// 	vk::AttachmentLoadOp load_op = vk::AttachmentLoadOp::eClear;
// 	// 	vk::AttachmentStoreOp store_op = vk::AttachmentStoreOp::eDontCare;
// 	// 	vk::SampleCountFlags msaa_sample_count = vk::SampleCountFlagBits::e1;
// 	// 	vk::Rect2D scissor = {
// 	// 		.offset = vk::Offset2D { 0, 0 },
// 	// 		.extent = extent // FIXME uses self
// 	// 	};
// 	// 	vk::Viewport viewport = {
// 	// 		.x = 0.0f,
// 	// 		.y = static_cast<float>(extent.height),
// 	// 		.width = static_cast<float>(extent.width),
// 	// 		.height = -static_cast<float>(extent.height),
// 	// 		.minDepth = 0.0f,
// 	// 		.maxDepth = 1.0f
// 	// 	};
// 	// };
//
// 	class RenderTarget
// 	{
// 	private:
// 		RenderTargetType type_;
// 		vk::Format format_;
// 		vk::Extent2D extent_;
// 		vk::Image image_;
// 		vk::ImageView image_view_;
// 		vk::AttachmentLoadOp load_op_;
// 		vk::AttachmentStoreOp store_op_;
// 		vk::Viewport viewport_;
// 		vk::Rect2D scissor_;
// 		vk::SampleCountFlags msaa_sample_count_;
//
//
// 	public:
// 		// TODO take multisampling info from the GpuImage (if it's a GpuImage)
// 		inline RenderTarget(const GpuImage& image)
// 		{
//
// 		}
//
// 		inline RenderTarget(const GpuImage& image)
// 		{
//
// 		}
// 	};
// }
