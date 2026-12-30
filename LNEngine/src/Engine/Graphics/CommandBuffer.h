#pragma once
#include "Engine/Graphics/Enums.h"
#include "Engine/Graphics/Structs.h"
#include "Engine/Core/SafePtr.h"
#include "Engine/Graphics/Resources/Pipeline.h"
#include <bitset>

namespace lne
{
class GfxContext;
class Texture;
class Framebuffer;
class PipelineBase;
class ComputeProgram;

class CommandBuffer
{
public:
    enum Type
    {
        ePrimary,
        eSecondary
    };
public:
    CommandBuffer(GfxContext* contextRef, vk::CommandPool commandPoolRef,
                  EQueueFamilyType queueType, Type type,
                  std::string_view name = "");

    vk::CommandBuffer           GetVkCommandBuffer() const { return m_CommandBuffer; }

#pragma region CommandBuffer Operations
    void                        ClearState();
    void                        Reset() { m_CommandBuffer.reset(vk::CommandBufferResetFlagBits::eReleaseResources); }

    void                        BeginRecording(vk::CommandBufferUsageFlags usage);
    void                        BeginRecording(vk::CommandBufferUsageFlags usage,
                                               const vk::CommandBufferInheritanceInfo& inheritanceInfo);
    void                        BeginRecording(vk::CommandBufferUsageFlags usage,
                                               const vk::CommandBufferInheritanceInfo& inheritanceInfo,
                                               const vk::CommandBufferInheritanceRenderingInfo& renderInheritanceInfo);
    void                        EndRecording();
#pragma endregion

#pragma region Image Operations
    void                        TransitionLayout(Texture* textureRef, vk::ImageLayout newLayout,
                                                 u32 srcQueueFamily = VK_QUEUE_FAMILY_IGNORED,
                                                 u32 dstQueueFamily = VK_QUEUE_FAMILY_IGNORED);
    void                        TransitionLayoutMips(Texture* textureRef,
                                                     vk::ImageLayout oldLayout, vk::ImageLayout newLayout,
                                                     u32 baseMip, u32 mipLevels,
                                                     u32 srcQueueFamily = VK_QUEUE_FAMILY_IGNORED,
                                                     u32 dstQueueFamily = VK_QUEUE_FAMILY_IGNORED);
    void                        TransitionLayout(Texture* textureRef,
                                                 vk::ImageLayout oldLayout, vk::ImageLayout newLayout,
                                                 u32 baseMip, u32 mipLevels, u32 baseLayer, u32 numLayers,
                                                 u32 srcQueueFamily, u32 dstQueueFamily,
                                                 bool changeTextureLayout);

    void                        CopyBufferToImage(const BufferAllocation& bufferAlloc, Texture* textureRef,
                                                  vk::ImageLayout dstLayout, std::span<vk::BufferImageCopy> regions);

    void                        GenerateMips(Texture* textureRef);
    void                        Blit(Texture* srcRef, Texture* dstRef);
#pragma endregion

#pragma region Buffer Operations
    void                        CopyBuffer(const BufferAllocation& srcBuffer, const BufferAllocation& dstBuffer,
                                           std::span<vk::BufferCopy> regions);
#pragma endregion

#pragma region Frame Operations
    void                        SetViewport(const vk::Viewport& viewport);
    void                        SetScissor(const vk::Rect2D& scissor);

    /**
    * keeps a reference to the framebuffer, so it must outlive the command buffer.
    * The framebuffer will be unbound when the command buffer is reset or destroyed.
    * You must use the EndRenderPass() function to unbind the framebuffer before binding another one.
    * @param framebuffer The framebuffer to bind. Must not be nullptr.
    * @param renderPassID The ID of the render pass to begin.
    */
    void                        BeginRenderPass(Framebuffer* framebuffer, PassID renderPassID);

    /**
    * Unbinds the currently bound framebuffer and does the necessary layout transitions.
    */
    void                        EndRenderPass();
#pragma endregion

#pragma region Pipeline Operations
    void                        BindPipeline(SafePtr<PipelineBase>& pipeline);
    void                        SetDescriptorSet(u32 setIndex, vk::DescriptorSet descriptorSet);
    void                        FlushDescriptorSets();
    void                        ClearDescriptorSets();

    /**
    * Dispatches a compute program with the given number of workgroups in the x, y, and z dimensions.
    * @param program The compute program to dispatch. Must not be nullptr.
    * @param x The number of workgroups to dispatch in the x dimension.
    * @param y The number of workgroups to dispatch in the y dimension.
    * @param z The number of workgroups to dispatch in the z dimension.
    */
    void                        DispatchProgram(SafePtr<ComputeProgram>& program, u32 x, u32 y, u32 z);
#pragma endregion

#pragma region Utilities
    void                        PushLabel(std::string_view label, const glm::vec4& color = glm::vec4(1.0f));
    void                        PopLabel();
#pragma endregion

private:
    Type                            m_Type;
    EQueueFamilyType                m_QueueType;
    bool                            m_IsRecording{ false };

    vk::CommandPool                 m_CommandPoolRef;
    vk::CommandBuffer               m_CommandBuffer;

    Framebuffer*                    m_BoundFramebuffer{ nullptr }; // resource that outlasts the command buffer, so we don't own it
    PassID                          m_BoundRenderPassID{ ~0ull };

    SafePtr<PipelineBase>           m_BoundPipeline;
    vk::DescriptorSet               m_BoundDescriptorSets[32];
    u32                             m_DirtyDescriptorSetMask{ 0 };
    u32                             m_MaxDescriptorSets{ 0 };

private:
    CommandBuffer(const CommandBuffer&) = delete;
    CommandBuffer& operator=(const CommandBuffer&) = delete;
    CommandBuffer(CommandBuffer&&) = delete;
    CommandBuffer& operator=(CommandBuffer&&) = delete;

    vk::PipelineBindPoint GetBindPointFromPipelineType(PipelineType::Enum type) const;
};
}
