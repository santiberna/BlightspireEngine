#include "passes/editor_gui_presentation_pass.hpp"

#include "gpu_scene.hpp"
#include "graphics_context.hpp"
#include "graphics_resources.hpp"
#include "resource_management/image_resource_manager.hpp"

#include <imgui_impl_vulkan.h>
#include "vulkan/vulkan.hpp"
#include "vulkan_helper.hpp"


EditorGUIPresentationPass::EditorGUIPresentationPass(const std::shared_ptr<GraphicsContext>& context, const SwapChain& swapChain)
	:_context(context)
	,_swapChain(swapChain)
{

}

void EditorGUIPresentationPass::RecordCommands(vk::CommandBuffer commandBuffer, [[maybe_unused]]bb::u32 frameInFlight, const RenderSceneDescription& scene)
{
	TracyVkZone(scene.tracyContext, commandBuffer, "Editor GUI pass");

	const vk::Image swapChainImage = _swapChain.GetImage(scene.targetSwapChainImageIndex);
	const vk::ImageView swapChainView = _swapChain.GetImageView(scene.targetSwapChainImageIndex);

	util::TransitionImageLayout(
		commandBuffer, swapChainImage, _swapChain.GetFormat(),
		vk::ImageLayout::eUndefined, vk::ImageLayout::eColorAttachmentOptimal);

	vk::RenderingAttachmentInfoKHR colorAttachment{
		.imageView = swapChainView,
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eStore,
		.clearValue = { .color = vk::ClearColorValue{ .float32 = { { 0.0f, 0.0f, 0.0f, 1.0f } } } }
	};

	vk::RenderingInfoKHR renderingInfo{
		.renderArea = { .offset = { 0, 0 }, .extent = _swapChain.GetExtent() },
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &colorAttachment
	};

	commandBuffer.beginRenderingKHR(&renderingInfo);
	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
	commandBuffer.endRenderingKHR();

	// swapChain: color attachment -> present src
	{
		util::TransitionImageLayout(
			commandBuffer, swapChainImage, _swapChain.GetFormat(),
			vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR);
	}
}