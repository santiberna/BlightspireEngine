#include "passes/gpu_particle_effect_pass.hpp"

#include "colors.hpp"
#include "common.hpp"
#include "gpu_scene.hpp"
#include "graphics_context.hpp"
#include "graphics_resources.hpp"
#include "pipeline_builder.hpp"
#include "resources/buffer.hpp"
#include "vulkan/vulkan.hpp"
#include "vulkan_helper.hpp"
#include "shaders/shader_loader.hpp"
#include "gpu_scene.hpp"
#include "vertex.hpp"
#include "single_time_commands.hpp"
#include "resource_management/image_resource_manager.hpp"
#include <array>


GPUParticleEffectPass::GPUParticleEffectPass(const std::shared_ptr<GraphicsContext>& context,
    const GBuffers& gBuffers)
    : _context(context)
    , _gBuffers(gBuffers)
{
    SetDepthSampledParticleCount(256);
    CreateLogicalBuffers();
    CreateDescriptorSetLayout();
    AllocateDescriptorSets();
    CreatePipelines();
}

GPUParticleEffectPass::~GPUParticleEffectPass()
{
    auto resources = _context->Resources();
    vk::Device device = _context->GetVulkanContext()->Device();

    for(auto& buffer : _particleBuffers)
    {
        resources->GetBufferResourceManager().Destroy(buffer.particleBuffer);
        resources->GetBufferResourceManager().Destroy(buffer.atomicCounterBuffer);
    }
    
    device.destroy(_initPipelineLayout);
    device.destroy(_initPipeline);
    device.destroy(_updatePipelineLayout);
    device.destroy(_updatePipeline);
    device.destroy(_spawnPipelineLayout);
    device.destroy(_spawnPipeline);
    device.destroy(_drawPipelineLayout);
    device.destroy(_drawPipeline);

    device.destroy(_setLayout);
    device.destroy(_indirectArgSetLayout);
    for (const vk::DescriptorSetLayout& layout : _drawDescriptorSetLayout)
    {
        device.destroy(layout);
    }
}

void GPUParticleEffectPass::SetDepthSampledParticleCount(bb::u32 count)
{
    ParticleBufferElementCount = count;

    RecreateParticleBuffer();
}

void GPUParticleEffectPass::RecordCommands(vk::CommandBuffer commandBuffer, bb::u32 frame, const RenderSceneDescription& scene)
{
    TracyVkZone(scene.tracyContext, commandBuffer, "GPU Particle Effect Pass");

    vk::Device device = _context->GetVulkanContext()->Device();
    auto resources = _context->Resources();

    _backBufferIndex = _bufferIndex;
    _bufferIndex = ++_bufferIndex % PARTICLE_BUFFER_COUNT;

    BuildInitCommands(commandBuffer);
    SyncComputeWriteToReadCommand(commandBuffer);
    BuildUpdateCommands(commandBuffer, scene);
    SyncComputeWriteToReadCommand(commandBuffer);
    BuildSpawnCommands(commandBuffer, scene, frame);
    SyncComputeWriteToVertexReadCommand(commandBuffer);
    BuildDrawCommands(commandBuffer, frame, scene);

    _frameIndex++;
}

void GPUParticleEffectPass::BuildInitCommands(vk::CommandBuffer commandBuffer)
{
    util::BeginLabel(commandBuffer, "Init", GetColor(ColorType::DarkRed));
    
    struct PushConstants {
        uint32_t backBufferIndex;
        uint32_t bufferIndex;
    } pushConstants {
        .backBufferIndex = _backBufferIndex,
        .bufferIndex = _bufferIndex
    };

    commandBuffer.pushConstants<PushConstants>(_initPipelineLayout, vk::ShaderStageFlagBits::eCompute, 0, pushConstants);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, _initPipeline);
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, _initPipelineLayout, 0, {_descriptorSet, _indirectArgDescriptorSet}, {});

    commandBuffer.dispatch(1, 1, 1);

    util::EndLabel(commandBuffer);
}

void GPUParticleEffectPass::BuildUpdateCommands(vk::CommandBuffer commandBuffer, const RenderSceneDescription& scene)
{
    util::BeginLabel(commandBuffer, "Update", GetColor(ColorType::DarkRed));

    struct PushConstants {
        float deltaTime;
        uint32_t backBufferIndex;
        uint32_t bufferIndex;
    } pushConstants {
        .deltaTime = scene.deltaTime,
        .backBufferIndex = _backBufferIndex,
        .bufferIndex = _bufferIndex
    };

    commandBuffer.pushConstants<PushConstants>(_updatePipelineLayout, vk::ShaderStageFlagBits::eCompute, 0, pushConstants);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, _updatePipeline);
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, _updatePipelineLayout, 0, _descriptorSet, {});

    auto resources = _context->Resources();

    commandBuffer.dispatchIndirect(resources->GetBufferResourceManager().Access(_indirectDispatchBuffer)->buffer, 0);

    util::EndLabel(commandBuffer);
}

void GPUParticleEffectPass::BuildSpawnCommands(vk::CommandBuffer commandBuffer, const RenderSceneDescription& scene, bb::u32 currentFrame)
{
    util::BeginLabel(commandBuffer, "Spawn", GetColor(ColorType::DarkRed));

    struct PushConstants {
        uint32_t backBufferIndex;
        uint32_t bufferIndex;
        uint32_t depthImageIndex;
        uint32_t frameIndex; // for hashing
    } pushConstants {
        .backBufferIndex = _backBufferIndex,
        .bufferIndex = _bufferIndex,
        .depthImageIndex = _gBuffers.Depth().getIndex(),
        .frameIndex = _frameIndex
    };

    commandBuffer.pushConstants<PushConstants>(_spawnPipelineLayout, vk::ShaderStageFlagBits::eCompute, 0, pushConstants);
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, _spawnPipeline);
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, _spawnPipelineLayout, 
        0, {_context->BindlessSet(), scene.gpuScene->MainCamera().DescriptorSet(currentFrame), _descriptorSet}, {});

    commandBuffer.dispatch(4, 1, 1);

    util::EndLabel(commandBuffer);
}

void GPUParticleEffectPass::BuildDrawCommands(vk::CommandBuffer commandBuffer, bb::u32 currentFrame, const RenderSceneDescription& scene)
{
    auto vkContext = _context->GetVulkanContext();
    auto resources = _context->Resources();

    std::array<vk::RenderingAttachmentInfoKHR, 2> colorAttachmentInfos{};
    colorAttachmentInfos[0].imageView = resources->GetImageResourceManager().Access(_gBuffers.Attachments()[GBuffers::AMR_ATTACHMENT])->view;
    colorAttachmentInfos[0].imageLayout = vk::ImageLayout::eAttachmentOptimalKHR;
    colorAttachmentInfos[0].loadOp = vk::AttachmentLoadOp::eLoad;
    colorAttachmentInfos[0].storeOp = vk::AttachmentStoreOp::eStore;
    colorAttachmentInfos[1].imageView = resources->GetImageResourceManager().Access(_gBuffers.Attachments()[GBuffers::NORMAL_ATTACHMENT])->view;
    colorAttachmentInfos[1].imageLayout = vk::ImageLayout::eAttachmentOptimalKHR;
    colorAttachmentInfos[1].loadOp = vk::AttachmentLoadOp::eLoad;
    colorAttachmentInfos[1].storeOp = vk::AttachmentStoreOp::eStore;

    vk::RenderingAttachmentInfoKHR depthAttachmentInfo{};
    depthAttachmentInfo.imageView = resources->GetImageResourceManager().Access(_gBuffers.Depth())->view;
    depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
    depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eLoad;
    depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;

    vk::RenderingAttachmentInfoKHR stencilAttachmentInfo{};
    stencilAttachmentInfo.loadOp = vk::AttachmentLoadOp::eDontCare;
    stencilAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;

    vk::RenderingInfoKHR renderingInfo {};
    renderingInfo.renderArea.extent = vk::Extent2D{ .width=_gBuffers.Size().x, .height=_gBuffers.Size().y };
    renderingInfo.renderArea.offset = vk::Offset2D{ 0, 0 };
    renderingInfo.colorAttachmentCount = static_cast<uint32_t>(colorAttachmentInfos.size());
    renderingInfo.pColorAttachments = colorAttachmentInfos.data();
    renderingInfo.layerCount = 1;
    renderingInfo.pDepthAttachment = &depthAttachmentInfo;
    renderingInfo.pStencilAttachment = util::HasStencilComponent(_gBuffers.DepthFormat()) ? &stencilAttachmentInfo : nullptr;

    util::BeginLabel(commandBuffer, "Draw", GetColor(ColorType::DarkRed));

    struct PushConstant {
        uint32_t particleBufferIndex;
    } pushConstant{
        .particleBufferIndex = _bufferIndex
    };

    commandBuffer.beginRenderingKHR(&renderingInfo);

    commandBuffer.setViewport(0, 1, &_gBuffers.Viewport());
    commandBuffer.setScissor(0, 1, &_gBuffers.Scissor());

    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, _drawPipeline);
    commandBuffer.pushConstants<PushConstant>(_drawPipelineLayout, 
        vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment, 0, pushConstant);
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, 
        _drawPipelineLayout, 0, {scene.gpuScene->MainCamera().DescriptorSet(currentFrame), _descriptorSet}, {});

    commandBuffer.draw(6, 256, 0, 0);
    _context->GetDrawStats().Draw(6);

    commandBuffer.endRendering();

    util::EndLabel(commandBuffer);
}

void GPUParticleEffectPass::SyncComputeWriteToReadCommand(vk::CommandBuffer commandBuffer)
{
    vk::MemoryBarrier2 memoryBarrier = {};
    memoryBarrier.srcStageMask = vk::PipelineStageFlagBits2::eComputeShader;
    memoryBarrier.srcAccessMask = vk::AccessFlagBits2::eShaderStorageWrite;
    memoryBarrier.dstStageMask = vk::PipelineStageFlagBits2::eComputeShader;
    memoryBarrier.dstAccessMask = vk::AccessFlagBits2::eShaderStorageRead;

    vk::DependencyInfo dependencyInfo = {
        .memoryBarrierCount = 1,
        .pMemoryBarriers = &memoryBarrier
    };

    commandBuffer.pipelineBarrier2(dependencyInfo);
}

void GPUParticleEffectPass::SyncComputeWriteToVertexReadCommand(vk::CommandBuffer commandBuffer)
{
    vk::MemoryBarrier2 memoryBarrier = {};
    memoryBarrier.srcStageMask = vk::PipelineStageFlagBits2::eComputeShader;
    memoryBarrier.srcAccessMask = vk::AccessFlagBits2::eShaderStorageWrite;
    memoryBarrier.dstStageMask = vk::PipelineStageFlagBits2::eVertexShader;
    memoryBarrier.dstAccessMask = vk::AccessFlagBits2::eShaderRead;

    vk::DependencyInfo dependencyInfo{
        .memoryBarrierCount = 1,
        .pMemoryBarriers = &memoryBarrier
    };

    commandBuffer.pipelineBarrier2(dependencyInfo);
}

void GPUParticleEffectPass::RecreateParticleBuffer()
{
    std::shared_ptr<GraphicsResources> resources = _context->Resources();
    for (bb::u8 i = 0; i < PARTICLE_BUFFER_COUNT; i++)
    {
        bb::Flags<bb::BufferFlags> flags = { bb::BufferFlags::STORAGE_USAGE };

        _particleBuffers[i].particleBuffer = resources->GetBufferResourceManager().Create(
            sizeof(Particle) * ParticleBufferElementCount,
            flags,
            std::string("GPU Particle effect buffer ").append(std::to_string(i)).c_str());
    }
}

void GPUParticleEffectPass::CreateLogicalBuffers()
{
    std::shared_ptr<GraphicsResources> resources = _context->Resources();

    {
        for (bb::u8 i = 0; i < PARTICLE_BUFFER_COUNT; i++)
        {
            bb::Flags<bb::BufferFlags> flags = { bb::BufferFlags::STORAGE_USAGE };

            _particleBuffers[i].atomicCounterBuffer = resources->GetBufferResourceManager().Create(
                sizeof(bb::u32),
                flags,
                std::string("GPU Particle effect buffer atomic counter").append(std::to_string(i)).c_str()
            );
        }
    }
    
    {
        bb::Flags<bb::BufferFlags> flags = { bb::BufferFlags::INDIRECT_USAGE, bb::BufferFlags::STORAGE_USAGE };
        _indirectDispatchBuffer = resources->GetBufferResourceManager().Create(
            sizeof(vk::DispatchIndirectCommand),
            flags,
            std::string("GPU Particle effects indirect dispatch buffer").c_str()
        );
    }
}

void GPUParticleEffectPass::CreateDescriptorSetLayout()
{
    vk::Device device = _context->GetVulkanContext()->Device();

    // Flip-flop buffers and buffer counters, used in:
    // - Init pass
    // - Update pass
    // - Spawn pass
    // - Draw pass
    {
        vk::DescriptorSetLayoutBinding layoutBindings[2] = {};
        for(bb::u32 i = 0; i < 2; i++)
        {
            layoutBindings[i].binding = i;
            layoutBindings[i].descriptorCount = 2;
            layoutBindings[i].descriptorType = vk::DescriptorType::eStorageBuffer;
            layoutBindings[i].stageFlags = vk::ShaderStageFlagBits::eAll;
        }


        vk::DescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.bindingCount = 2;
        layoutInfo.pBindings = layoutBindings;

        _setLayout = device.createDescriptorSetLayout(layoutInfo).value;
    }

    // Indirect args set used in:
    // - Spawn pass
    {
        vk::DescriptorSetLayoutBinding layoutBinding{};
        layoutBinding.binding = 0;
        layoutBinding.descriptorCount = 1;
        layoutBinding.descriptorType = vk::DescriptorType::eStorageBuffer;
        layoutBinding.stageFlags = vk::ShaderStageFlagBits::eCompute;

        vk::DescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &layoutBinding;

        _indirectArgSetLayout = device.createDescriptorSetLayout(layoutInfo).value;
    }
}

void GPUParticleEffectPass::AllocateDescriptorSets()
{
    auto resources = _context->Resources();
    std::shared_ptr<VulkanContext> vkContext = _context->GetVulkanContext();
    vk::Device device = _context->GetVulkanContext()->Device();

    {
        vk::DescriptorSetAllocateInfo allocateInfo{};
        allocateInfo.descriptorPool = vkContext->DescriptorPool();
        allocateInfo.descriptorSetCount = 1;
        allocateInfo.pSetLayouts = &_setLayout;
        util::VK_ASSERT(device.allocateDescriptorSets(&allocateInfo, &_descriptorSet), 
            "Failed to allocate gpu particle effect descriptor set");

        vk::DescriptorBufferInfo particleBufferInfos[2] = {};
        vk::DescriptorBufferInfo counterBufferInfos[2] = {};

        for(bb::u8 i = 0; i < 2; i++)
        {
            particleBufferInfos[i].buffer = resources->GetBufferResourceManager().Access(_particleBuffers[i].particleBuffer)->buffer;
            particleBufferInfos[i].offset = 0;
            particleBufferInfos[i].range = vk::WholeSize;
            
            counterBufferInfos[i].buffer = resources->GetBufferResourceManager().Access(_particleBuffers[i].atomicCounterBuffer)->buffer;
            counterBufferInfos[i].offset = 0;
            counterBufferInfos[i].range = vk::WholeSize;
        }

        vk::WriteDescriptorSet writeSets[2] = {};
        writeSets[0].dstSet = _descriptorSet;
        writeSets[0].dstBinding = 0;
        writeSets[0].descriptorType = vk::DescriptorType::eStorageBuffer;
        writeSets[0].descriptorCount = 2;
        writeSets[0].pBufferInfo = particleBufferInfos;

        writeSets[1].dstSet = _descriptorSet;
        writeSets[1].dstBinding = 1;
        writeSets[1].descriptorType = vk::DescriptorType::eStorageBuffer;
        writeSets[1].descriptorCount = 2;
        writeSets[1].pBufferInfo = counterBufferInfos;

        device.updateDescriptorSets(writeSets, {});
    }

    {
        vk::DescriptorSetAllocateInfo allocateInfo {};
        allocateInfo.descriptorPool = vkContext->DescriptorPool();
        allocateInfo.descriptorSetCount = 1;
        allocateInfo.pSetLayouts = &_indirectArgSetLayout;
        util::VK_ASSERT(device.allocateDescriptorSets(&allocateInfo, &_indirectArgDescriptorSet), 
            "Failed to allocate gpu particles indirect arg descriptor set");

        vk::DescriptorBufferInfo indirectBufferInfo{};
        indirectBufferInfo.buffer = resources->GetBufferResourceManager().Access(_indirectDispatchBuffer)->buffer;
        indirectBufferInfo.offset = 0;
        indirectBufferInfo.range = vk::WholeSize;

        vk::WriteDescriptorSet writeSet = {};
        writeSet.dstSet = _indirectArgDescriptorSet;
        writeSet.dstBinding = 0;
        writeSet.descriptorType = vk::DescriptorType::eStorageBuffer;
        writeSet.descriptorCount = 1;
        writeSet.pBufferInfo = &indirectBufferInfo;

        device.updateDescriptorSets(writeSet, {});
    }
}

void GPUParticleEffectPass::CreatePipelines()
{
    vk::Device device = _context->GetVulkanContext()->Device();
    auto resources = _context->Resources();

    vk::PipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &_setLayout;
    
    // Init pipeline
    {
        vk::PushConstantRange pcRange{};
        pcRange.stageFlags = vk::ShaderStageFlagBits::eCompute;
        pcRange.offset = 0;
        pcRange.size = 2 * sizeof(int32_t);

        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &pcRange;

        vk::DescriptorSetLayout layouts[2] = {
            _setLayout,
            _indirectArgSetLayout
        };
        layoutInfo.setLayoutCount = 2;
        layoutInfo.pSetLayouts = layouts;

        _initPipelineLayout = device.createPipelineLayout(layoutInfo).value;

        layoutInfo.setLayoutCount = 1;
        layoutInfo.pSetLayouts = &_setLayout;

        layoutInfo.pushConstantRangeCount = 0;
        layoutInfo.pPushConstantRanges = nullptr;

        std::vector<std::byte> shader = shader::ReadFile("slang_shaders/bin/particles/particle_init.spv");

        vk::ShaderModuleCreateInfo moduleCi{
            .codeSize = shader.size(),
            .pCode = reinterpret_cast<const bb::u32*>(shader.data())
        };

        vk::ShaderModule shaderModule = device.createShaderModule(moduleCi).value;

        vk::PipelineShaderStageCreateInfo stageCi{
            .stage = vk::ShaderStageFlagBits::eCompute,
            .module = shaderModule,
            .pName = "main"
        };

        vk::ComputePipelineCreateInfo pipelineCi{
            .stage = stageCi,
            .layout = _initPipelineLayout
        };

        _initPipeline = device.createComputePipeline(VK_NULL_HANDLE, pipelineCi).value;

        device.destroy(shaderModule);
    }
    // Update pipeline
    {
        vk::PushConstantRange pcRange{};
        pcRange.stageFlags = vk::ShaderStageFlagBits::eCompute;
        pcRange.offset = 0;
        pcRange.size = 2 * sizeof(int32_t) + sizeof(float);

        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &pcRange;

        _updatePipelineLayout = device.createPipelineLayout(layoutInfo).value;

        layoutInfo.pushConstantRangeCount = 0;
        layoutInfo.pPushConstantRanges = nullptr;

        std::vector<std::byte> shader = shader::ReadFile("slang_shaders/bin/particles/particle_update.spv");

        vk::ShaderModuleCreateInfo moduleCi{
            .codeSize = shader.size(),
            .pCode = reinterpret_cast<const bb::u32*>(shader.data())
        };

        vk::ShaderModule shaderModule = device.createShaderModule(moduleCi).value;

        vk::PipelineShaderStageCreateInfo stageCi{
            .stage = vk::ShaderStageFlagBits::eCompute,
            .module = shaderModule,
            .pName = "main"
        };

        vk::ComputePipelineCreateInfo pipelineCi{
            .stage = stageCi,
            .layout = _updatePipelineLayout
        };

        _updatePipeline = device.createComputePipeline(VK_NULL_HANDLE, pipelineCi).value;

        device.destroy(shaderModule);
    }

      // Spawn pipeline
    {
        vk::PushConstantRange pcRange{};
        pcRange.stageFlags = vk::ShaderStageFlagBits::eCompute;
        pcRange.offset = 0;
        pcRange.size = 4 * sizeof(int32_t);

        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &pcRange;

        std::array<vk::DescriptorSetLayout, 3> layouts = {
            _context->BindlessLayout(),
            CameraResource::DescriptorSetLayout(),
            _setLayout
        };

        layoutInfo.setLayoutCount = static_cast<uint32_t>(layouts.size());
        layoutInfo.pSetLayouts = layouts.data();

        _spawnPipelineLayout = device.createPipelineLayout(layoutInfo).value;

        layoutInfo.setLayoutCount = 1;
        layoutInfo.pSetLayouts = &_setLayout;

        layoutInfo.pushConstantRangeCount = 0;
        layoutInfo.pPushConstantRanges = nullptr;

        std::vector<std::byte> shader = shader::ReadFile("slang_shaders/bin/particles/particle_spawn.spv");

        vk::ShaderModuleCreateInfo moduleCi{
            .codeSize = shader.size(),
            .pCode = reinterpret_cast<const bb::u32*>(shader.data())
        };

        vk::ShaderModule shaderModule = device.createShaderModule(moduleCi).value;

        vk::PipelineShaderStageCreateInfo stageCi{
            .stage = vk::ShaderStageFlagBits::eCompute,
            .module = shaderModule,
            .pName = "main"
        };

        vk::ComputePipelineCreateInfo pipelineCi{
            .stage = stageCi,
            .layout = _spawnPipelineLayout
        };

        _spawnPipeline = device.createComputePipeline(VK_NULL_HANDLE, pipelineCi).value;

        device.destroy(shaderModule);
    }

    // drawing pipeline
    {
        std::array<vk::PipelineColorBlendAttachmentState, 2> colorBlendAttachmentStates{};
        {
            vk::PipelineColorBlendAttachmentState attachmentState{};
            attachmentState.blendEnable = vk::False;
            attachmentState.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

            colorBlendAttachmentStates.fill(attachmentState);
        }

        vk::PipelineColorBlendStateCreateInfo colorBlendStateCi{};
        colorBlendStateCi.logicOpEnable = vk::False;
        colorBlendStateCi.attachmentCount = colorBlendAttachmentStates.size();
        colorBlendStateCi.pAttachments = colorBlendAttachmentStates.data();

        vk::PipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo{};
        depthStencilStateCreateInfo.depthTestEnable = vk::True;
        depthStencilStateCreateInfo.depthWriteEnable = vk::True; 
        depthStencilStateCreateInfo.depthCompareOp = vk::CompareOp::eGreaterOrEqual;
        depthStencilStateCreateInfo.depthBoundsTestEnable = vk::False;
        depthStencilStateCreateInfo.minDepthBounds = 0.0f;
        depthStencilStateCreateInfo.maxDepthBounds = 1.0f;
        depthStencilStateCreateInfo.stencilTestEnable = vk::False;

        std::vector<vk::Format> formats = {
            resources->GetImageResourceManager().Access(_gBuffers.Attachments().at(GBuffers::AMR_ATTACHMENT))->format,
            resources->GetImageResourceManager().Access(_gBuffers.Attachments()[GBuffers::NORMAL_ATTACHMENT])->format
        };

        std::vector<std::byte> spv = shader::ReadFile("slang_shaders/bin/particles/particle_draw.spv");

        GraphicsPipelineBuilder pipelineBuilder {_context };
        pipelineBuilder.AddShaderStage(vk::ShaderStageFlagBits::eVertex, spv, "main_vert");
        pipelineBuilder.AddShaderStage(vk::ShaderStageFlagBits::eFragment, spv, "main_frag");

        auto buildResult = pipelineBuilder
            .SetColorBlendState(colorBlendStateCi)
            .SetColorAttachmentFormats(formats)
            .SetDepthAttachmentFormat(_gBuffers.DepthFormat())
            .SetDepthStencilState(depthStencilStateCreateInfo)
            .BuildPipeline();

        _drawPipelineLayout = std::get<0>(buildResult);
        _drawPipeline = std::get<1>(buildResult);
        _drawDescriptorSetLayout = pipelineBuilder.GetDescriptorSetLayouts();
    }
}