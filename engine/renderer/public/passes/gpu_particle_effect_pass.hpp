#pragma once

#include "frame_graph.hpp"
#include "resource_manager.hpp"
#include "vulkan/vulkan.hpp"
#include "gbuffers.hpp"

#include <array>
#include <memory>

class GraphicsContext;

class GPUParticleEffectPass : public FrameGraphRenderPass
{
public:
    GPUParticleEffectPass(const std::shared_ptr<GraphicsContext>& context, const GBuffers& gBuffers);
    virtual ~GPUParticleEffectPass();

    void SetDepthSampledParticleCount(bb::u32 count);

    void RecordCommands(vk::CommandBuffer commandBuffer, [[maybe_unused]] bb::u32 curentFrame, const RenderSceneDescription& scene) final;

private:
    void BuildInitCommands(vk::CommandBuffer commandBuffer);
    void BuildUpdateCommands(vk::CommandBuffer commandBuffer, const RenderSceneDescription& scene);
    void BuildSpawnCommands(vk::CommandBuffer commandBuffer, const RenderSceneDescription& scene, bb::u32 currentFrame);
    void BuildDrawCommands(vk::CommandBuffer commandBuffer, bb::u32 currentFrame, const RenderSceneDescription& scene);

    void SyncComputeWriteToReadCommand(vk::CommandBuffer commandBuffer);
    void SyncComputeWriteToVertexReadCommand(vk::CommandBuffer commandBuffer);

private:
    void CreateDescriptorSetLayout();
    void AllocateDescriptorSets();
    void RecreateParticleBuffer();
    void CreateLogicalBuffers();
    void CreatePipelines();

    struct Particle
    {
        glm::vec3 value;
        float RemainingTime;
        float OriginalDepthSample;
    };

private:
    static constexpr bb::u8 PARTICLE_BUFFER_COUNT = 2;
    static constexpr bb::u32 PARTICLE_BUFFER_ELEMENT_COUNT = 64;

    std::shared_ptr<GraphicsContext> _context = {};
    const GBuffers& _gBuffers;

    vk::PipelineLayout _initPipelineLayout{};
    vk::Pipeline _initPipeline{};

    vk::PipelineLayout _updatePipelineLayout{};
    vk::Pipeline _updatePipeline{};

    vk::PipelineLayout _spawnPipelineLayout{};
    vk::Pipeline _spawnPipeline{};

    vk::PipelineLayout _drawPipelineLayout{};
    vk::Pipeline _drawPipeline{};

    // We are using  a single layout for all different shaders
    // Push constants might differ
    // -RWStructuredBuffer<Particle>[2]
    // -RWStructuredBuffer<Atomic<uint32_t>[2]
    vk::DescriptorSetLayout _setLayout = {};
    vk::DescriptorSetLayout _indirectArgSetLayout = {};

    vk::DescriptorSet _descriptorSet;
    vk::DescriptorSet _indirectArgDescriptorSet = {};

    std::vector<vk::DescriptorSetLayout> _drawDescriptorSetLayout = {};

    struct ParticleBuffer
    {
        ResourceHandle<bb::Buffer> particleBuffer;
        ResourceHandle<bb::Buffer> atomicCounterBuffer;
    };

    struct DispatchArgs
    {
        uint32_t X;
        uint32_t Y;
        uint32_t Z;
        uint32_t Count;
    };

    bb::u32 _bufferIndex = 0;
    bb::u32 _backBufferIndex = 0;
    std::array<ParticleBuffer, PARTICLE_BUFFER_COUNT> _particleBuffers;

    bb::u32 ParticleBufferElementCount = 0;

    ResourceHandle<bb::Buffer> _indirectDispatchBuffer;

    bb::u32 _frameIndex = 0;
};