#include "frame_graph.hpp"

class SwapChain;
class GraphicsContext;

// Additional pass that circumvents the old blit inside the debug pass. 
// Teh rendere viewport is not blitted anymore but drawn into the window as a separate ImGUI
// window for docking purposes.
class EditorGUIPresentationPass final : public FrameGraphRenderPass
{
public:
	EditorGUIPresentationPass(const std::shared_ptr<GraphicsContext>& context, const SwapChain& swapChain, ResourceHandle<GPUImage> sceneTarget);
	void RecordCommands(vk::CommandBuffer, [[maybe_unused]] bb::u32 frameInFlight, const RenderSceneDescription& Scene) final;

private:
	std::shared_ptr<GraphicsContext> _context;
	const SwapChain& _swapChain;
	ResourceHandle<GPUImage> _sceneTarget;
};