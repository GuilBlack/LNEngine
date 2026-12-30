#include "ComputeProgram.h"
#include "Engine/Core/ApplicationBase.h"
#include "Engine/Graphics/Renderer.h"

namespace lne
{
ComputeProgram::ComputeProgram(SafePtr<ComputePipeline> pipeline)
    : m_Pipeline(pipeline)
{
    DescriptorSet materialDescSet = m_Pipeline->m_Shader->GetReflectedData().DescriptorSets.at(0);

    for (const auto& [binding, ub] : materialDescSet.UniformBuffers)
        m_UniformBuffers.emplace(std::make_pair(ub.BindingIndex, SafePtr(lnnew UniformBuffer(m_Pipeline->m_Context, ub.Size))));

    for (const auto& [name, element] : m_Pipeline->m_Shader->GetReflectedData().UniformElements)
    {
        if (element.SetIndex == 0)
            m_ProgramConstants.emplace(name, element);
    }
    std::vector<vk::WriteDescriptorSet> progWriteDescriptorSets;
    std::vector<vk::DescriptorBufferInfo> progUbInfo;
    progUbInfo.reserve(m_UniformBuffers.size());
    auto context = m_Pipeline->GetContext();

    m_DescriptorSet = context->AllocateDescriptorSet(
        pipeline->GetDescriptorSetLayouts()[0],
        DescriptorType::eUniformOnly
    );

    for (const auto& [binding, ub] : m_UniformBuffers)
    {
        progUbInfo.emplace_back(ub->GetDescriptorInfo());
        progWriteDescriptorSets.emplace_back(vk::WriteDescriptorSet{
            m_DescriptorSet,
            binding,
            0,
            1,
            vk::DescriptorType::eUniformBuffer,
            nullptr,
            &progUbInfo.back(),
            nullptr
                                             });
    }
    context->GetDevice().updateDescriptorSets(progWriteDescriptorSets, nullptr);
}

ComputeProgram::~ComputeProgram()
{
    DescriptorSetDeletion descSetDeletion{
        .Type = DescriptorType::eUniformOnly,
        .DescriptorSet = m_DescriptorSet
    };
    ResourceDeletion resourceDeletion{
        .Type = ResourceType::eDescriptorSet,
        .Resource = descSetDeletion
    };
    ApplicationBase::GetRenderer().GetGfxContext()->EnqueueResourceDeletion(resourceDeletion);
}

void ComputeProgram::SetTexture(vk::CommandBuffer cmdBuffer, const std::string& name, SafePtr<Texture> texture, bool isStorage)
{
    bool success = false;
    if (isStorage)
        success = SetProperty<u32>(cmdBuffer, std::string(name), texture->GetBindlessStorageHandle());
    else
        success = SetProperty<u32>(cmdBuffer, std::string(name), texture->GetBindlessTextureHandle());

    if (!success)
    {
        LNE_WARN("Texture property '{}' not found in material", name);
        return;
    }
    if (m_Textures.contains(name))
        m_Textures.at(name) = texture;
    else
        m_Textures.emplace(name, texture);
}

void ComputeProgram::Dispatch(u32 groupCountX, u32 groupCountY, u32 groupCountZ, bool immediate)
{
    ApplicationBase::GetRenderer().Dispatch(this, groupCountX, groupCountY, groupCountZ, immediate);
}

void ComputeProgram::SetUniformBuffer(vk::CommandBuffer cmdBuffer, u32 binding, const void* data, u32 size, u32 offset)
{
    auto ub = m_UniformBuffers.at(binding);
    auto& renderer = ApplicationBase::GetRenderer();
    ub->CopyData(cmdBuffer, data, size, offset);
}
}
