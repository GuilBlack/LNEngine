#pragma once
#include "Engine/Core/SafePtr.h"
#include "Engine/Core/Utils/TypeId.h"
#include "Engine/Graphics/Resources/Pipeline.h"
#include "Engine/Graphics/Structs.h"
#include "Engine/Graphics/StructsHashes.h"
#include "Engine/Graphics/Resources/UniformBuffer.h"
#include "Engine/Core/DataStructures/FlatHashClasses.h"

namespace lne
{
class ComputeProgram : public RefCountBase
{
public:
    ComputeProgram(SafePtr<ComputePipeline> pipeline);
    ~ComputeProgram();

    SafePtr<ComputePipeline>    GetPipeline() const { return m_Pipeline; }

    // Set property overloads.
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, float value)
    { SetProperty<float>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, u32 value)
    { SetProperty<u32>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, s32 value)
    { SetProperty<s32>(cmdBuffer, name, value); }

    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::vec2& value)
    { SetProperty<glm::vec2>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::vec3& value)
    { SetProperty<glm::vec3>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::vec4& value)
    { SetProperty<glm::vec4>(cmdBuffer, name, value); }

    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::mat2& value)
    { SetProperty<glm::mat2>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::mat3& value)
    { SetProperty<glm::mat3>(cmdBuffer, name, value); }
    void                        SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const glm::mat4& value)
    { SetProperty<glm::mat4>(cmdBuffer, name, value); }
    void                        SetTexture(vk::CommandBuffer cmdBuffer, const std::string& name, SafePtr<class Texture> texture, bool isStorage = true);

    // Dispatch method: bind the compute pipeline and launch compute work.
    void Dispatch(u32 groupCountX,
                  u32 groupCountY,
                  u32 groupCountZ,
                  bool async = true);

private:
    // Pointer to our compute pipeline.
    SafePtr<ComputePipeline>                                m_Pipeline;
    vk::DescriptorSet                                       m_DescriptorSet;

    // A map of uniform metadata. This should be populated during shader reflection.
    FlatHashMap<std::string, UniformElement>                m_ProgramConstants;
    FlatHashMap<u32, SafePtr<UniformBuffer>>                m_UniformBuffers;
    FlatHashMap<std::string, SafePtr<Texture>>              m_Textures;

    friend class Renderer;

private:

    // Templated helper to update a uniform buffer given the name.
    template<typename T> requires std::is_trivially_copyable_v<T>
    bool SetProperty(vk::CommandBuffer cmdBuffer, const std::string& name, const T& value)
    {
        if (m_ProgramConstants.contains(name) == false)
            return false;
        auto& progConst = m_ProgramConstants.at(name);
        if (progConst.Size == sizeof(T))
            SetUniformBuffer(cmdBuffer, progConst.BindingIndex, &value, sizeof(T), progConst.Offset);
        else
            return false;
        return true;
    }

    // Function to update the uniform buffer for a given binding.
    void SetUniformBuffer(vk::CommandBuffer cmdBuffer, u32 binding, const void* data, u32 size, u32 offset = 0);
};
}
