#include "lnepch.h"
#include "Material.h"

#include <Core/Utils/Log.h>

#include "Graphics/Resources/Pipeline.h"
#include "Graphics/Resources/Shader.h"
#include "Graphics/Renderer.h"
#include "Core/ApplicationBase.h"
#include "Graphics/CommandPoolManager.h"
#include "Graphics/DynamicDescriptorAllocator.h"
#include "Graphics/Resources/Texture.h"
#include "GfxTechnique.h"
#include "Graphics/Resources/StorageBuffer.h"
#include "../FrameGraph/FrameGraph.h"

namespace lne
{
Material::Material(SafePtr<GfxTechnique> technique)
    : m_Technique(technique)
{
    for (auto& [passId, passBinding] : technique->GetPasses())
    {
        SafePtr shader = passBinding.PassEffect->GetShader();
        u32 matSetIndex = shader->GetSetIndex(ShaderSetIndexType::eMaterial);
        for (const auto& [name, element] : shader->GetReflectedData().StorageArrays)
        {
            if (element.SetIndex != matSetIndex)
                continue;
            MatPassDataHash hash{
                .PassId = passId,
                .SetIndex = matSetIndex,
                .Binding = element.BindingIndex
            };
            u8* passData = new u8[element.ElementSize];
            std::memset(passData, 0, element.ElementSize * sizeof(u8));
            m_PassData.emplace(hash, passData);
        }

        for (const auto& [name, element] : shader->GetReflectedData().StorageElements)
        {
            if (element.SetIndex != matSetIndex)
                continue;
            if (m_Constants.contains(name) == false)
                m_Constants.emplace(name, std::vector{ MaterialElement{passId, element} });
            else
                m_Constants[name].emplace_back(MaterialElement{ passId, element });
        }

        m_AllocatedSlots = technique->AllocateMaterialSlots();
    }
    LNE_ASSERT(!technique->GetPasses().empty(), "Technique has no passes");
    m_MaterialType = m_Technique->GetPasses().begin()->second.PassEffect->GetShader()->GetShaderDomain();
    InvalidateMaterial();
}

Material::~Material()
{

    for (auto& [_, passData] : m_PassData)
        delete[] passData;
}

SafePtr<lne::GfxTechnique> Material::GetTechnique() const
{
    return m_Technique;
}

MaterialPassSlot Material::GetMaterialPassSlot(PassID passId) const
{
    auto it = m_AllocatedSlots.find(passId);
    if (it == m_AllocatedSlots.end())
    {
        LNE_ERROR("PassID not found in material");
        return MaterialPassSlot{};
    }
    return it->second;
}

bool Material::CanRenderToPass(PassID passId) const
{
    return m_Technique->ContainsPass(passId);
}

void Material::SetTexture(const std::string& name, SafePtr<Texture> texture)
{
    bool success = SetProperty<u32>(name, texture->GetBindlessTextureHandle());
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

bool Material::SetProperty(const std::string& name, TypeId typeID, const void* value, u64 size)
{
    if (m_Constants.contains(name) == false)
        return false;
    auto& matConsts = m_Constants.at(name);
    bool success = true;
    std::lock_guard<std::mutex> lock(m_DataMutex);
    for (auto& matConst : matConsts)
    {
        if (IsOfShaderElementType(typeID, matConst.Element.Type) == false)
        {
            LNE_ERROR("Type mismatch when setting material property '{}'", name);
            success = false;
        }

        MatPassDataHash hash{
            .PassId = matConst.PassId,
            .SetIndex = matConst.Element.SetIndex,
            .Binding = matConst.Element.BindingIndex
        };
        if (m_PassData.contains(hash) == false) // normally shouldn't happen
        {
            LNE_ERROR("Pass data not found in material... what??");
            success = false;
        }
        u8* passData = m_PassData.at(hash);
        memcpy(passData + matConst.Element.Offset, value, size);
        InvalidateMaterial();
    }

    return success;
}

void Material::InvalidateMaterial()
{
    auto& renderer = ApplicationBase::GetRenderer();
    if (m_DirtyFrames == 0)
        renderer.AddDirtyMaterial(SafePtr(this));
    m_DirtyFrames = renderer.GetGfxContext()->GetMaxFramesInFlight();
}

bool Material::IsOfShaderElementType(TypeId typeId, ShaderElementType::Enum elemType)
{
    static const FlatHashMap<TypeId, ShaderElementType::Enum> typeMap = {
        { TypeIdHelper<float>::Get(), ShaderElementType::eFloat },
        { TypeIdHelper<glm::vec2>::Get(), ShaderElementType::eFloat2 },
        { TypeIdHelper<glm::vec3>::Get(), ShaderElementType::eFloat3 },
        { TypeIdHelper<glm::vec4>::Get(), ShaderElementType::eFloat4 },
        { TypeIdHelper<s32>::Get(), ShaderElementType::eInt },
        { TypeIdHelper<glm::ivec2>::Get(), ShaderElementType::eInt2 },
        { TypeIdHelper<glm::ivec3>::Get(), ShaderElementType::eInt3 },
        { TypeIdHelper<glm::ivec4>::Get(), ShaderElementType::eInt4 },
        { TypeIdHelper<u32>::Get(), ShaderElementType::eUInt },
        { TypeIdHelper<glm::uvec2>::Get(), ShaderElementType::eUInt2 },
        { TypeIdHelper<glm::uvec3>::Get(), ShaderElementType::eUInt3 },
        { TypeIdHelper<glm::uvec4>::Get(), ShaderElementType::eUInt4 },
        { TypeIdHelper<glm::mat2>::Get(), ShaderElementType::eMatrix2x2 },
        { TypeIdHelper<glm::mat3>::Get(), ShaderElementType::eMatrix3x3 },
        { TypeIdHelper<glm::mat4>::Get(), ShaderElementType::eMatrix4x4 },
    };
    if (typeMap.contains(typeId) == false)
        return false;
    return typeMap.at(typeId) == elemType;
}

bool Material::CopyPassDataToBuffers(vk::CommandBuffer cmdBuffer, u32 frameIndex)
{
    bool success = true;
    std::lock_guard<std::mutex> lock(m_DataMutex);
    for (auto& [hash, passData] : m_PassData)
    {
        auto effect = m_Technique->GetPassEffect(hash.PassId);
        if (effect->CopyMaterialDataToBuffer(cmdBuffer, frameIndex, 
                                         m_AllocatedSlots[hash.PassId].Slot, hash.Binding, 
                                         passData) == false)
            success = false;
    }
    return success;
}

lne::SafePtr<class GfxPipeline> Material::GetPipeline(PassID passId, SafePtr<FrameGraph> frameGraph)
{
    MaterialPipelineHash hash{
        .PassId = passId,
        .FrameGraphHash = (u64)frameGraph.GetPtr()
    };
    auto it = m_AllocatedPipelines.find(hash);
    if (it != m_AllocatedPipelines.end())
        return m_Technique->GetPipeline(passId, it->second);
    auto handle = m_Technique->CreateOrGetPipeline(passId, frameGraph);
    m_AllocatedPipelines.emplace(hash, handle);
    return m_Technique->GetPipeline(passId, handle);
}
}
