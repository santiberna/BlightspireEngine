#include "passes/editor_gui_presentation_pass.hpp"

#include "gpu_scene.hpp"
#include "graphics_context.hpp"
#include "graphics_resources.hpp"
#include "resource_management/image_resource_manager.hpp"

#include <imgui_impl_vulkan.h>
#include "vulkan/vulkan.hpp"
#include "vulkan_helper.hpp"


EditorGUIPresentationPass::EditorGUIPresentationPass(const std::shared_ptr<GraphicsContext>& context, const SwapChain& swapChain, ResourceHandle<GPUImage> sceneTarget)
	:_context(context)
	,_swapChain(swapChain)
	,_sceneTarget(sceneTarget)
{

}

void EditorGUIPresentationPass::RecordCommands(vk::CommandBuffer commandBuffer, bb::u32 frameInFlight, const RenderSceneDescription& scene)
{
	TracyVkZone(scene.tracyContext, commandBuffer, "Editor GUI pass");

	const vk::Image swapChainImage = _swapChain.GetImage(scene.targetSwapChainImageIndex);
	const vk::ImageView swapChainView = _swapChain.GetImageView(scene.targetSwapChainImageIndex);
	const GPUImage* sceneImage = _context->Resources()->GetImageResourceManager().Access(_sceneTarget);

#define TEMPORARY_SWAPCHAIN_BLIT

	std::array<vk::ImageMemoryBarrier2, 1> barriers{};
	vk::DependencyInfo dependencyInfo{};

#ifdef TEMPORARY_SWAPCHAIN_BLIT // Temporary blit to still be able to see the rendered scene, eventually this will be contained in a imgui window

	// Input image: color attachment -> transfer src
	{
		util::InitializeImageMemoryBarrier(barriers[0], sceneImage->handle, sceneImage->format,
			vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::eTransferSrcOptimal);

		barriers[0].srcStageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput;

		dependencyInfo.imageMemoryBarrierCount = barriers.size();
		dependencyInfo.pImageMemoryBarriers = barriers.data();

		commandBuffer.pipelineBarrier2(dependencyInfo);
	}

	// Swapchain: undefined->transfer dst optimal
	{
		util::InitializeImageMemoryBarrier(barriers[0], swapChainImage, _swapChain.GetFormat(),
			vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);

		dependencyInfo.imageMemoryBarrierCount = barriers.size();
		dependencyInfo.pImageMemoryBarriers = barriers.data();

		commandBuffer.pipelineBarrier2(dependencyInfo);
	}


	util::CopyImageToImage(commandBuffer, sceneImage->handle, 
		_swapChain.GetImage(scene.targetSwapChainImageIndex), 
		vk::Extent2D{ sceneImage->width, sceneImage->height }, _swapChain.GetExtent());

	// Input image: transfer -> color attachment
	{
		util::InitializeImageMemoryBarrier(barriers[0], sceneImage->handle, sceneImage->format,
			vk::ImageLayout::eTransferSrcOptimal, vk::ImageLayout::eColorAttachmentOptimal);

		barriers[0].srcStageMask = vk::PipelineStageFlagBits2::eTransfer;

		dependencyInfo = {};
		dependencyInfo.imageMemoryBarrierCount = barriers.size();
		dependencyInfo.pImageMemoryBarriers = barriers.data();

		commandBuffer.pipelineBarrier2(dependencyInfo);
	}

	// swapChain: transfer dst -> color attachment
	{
		util::InitializeImageMemoryBarrier(barriers[0], swapChainImage, _swapChain.GetFormat(),
			vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eColorAttachmentOptimal);

		barriers[0].srcStageMask = vk::PipelineStageFlagBits2::eTransfer;

		dependencyInfo = {};
		dependencyInfo.imageMemoryBarrierCount = barriers.size();
		dependencyInfo.pImageMemoryBarriers = barriers.data();

		commandBuffer.pipelineBarrier2(dependencyInfo);
	}

#endif

	vk::RenderingAttachmentInfoKHR colorAttachment{
		.imageView = swapChainView,
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
#ifdef TEMPORARY_SWAPCHAIN_BLIT
		.loadOp = vk::AttachmentLoadOp::eLoad,
#else
		.loadOp = vk::AttachmentLoadOp::eClear,
#endif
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