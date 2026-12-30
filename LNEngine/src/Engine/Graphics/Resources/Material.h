#pragma once
#include "Engine/Core/SafePtr.h"
#include "Engine/Core/Utils/TypeId.h"
#include "Engine/Core/Utils/Log.h"
#include "Engine/Graphics/Resources/Pipeline.h"
#include "Engine/Graphics/Structs.h"
#include "Engine/Graphics/StructsHashes.h"
#include "Engine/GlobalUtils.h"
#include "Engine/Core/DataStructures/FlatHashClasses.h"

namespace lne
{
class GfxPipeline;
class GfxTechnique;
class Texture;
class ComputePipeline;
class FrameGraph;

struct MatPassDataHash
{
    PassID          PassId;
    u32        SetIndex;
    u32        Binding;

    bool operator==(const MatPassDataHash& other) const
    {
        return PassId == other.PassId && SetIndex == other.SetIndex && Binding == other.Binding;
    }
};

struct MatPassDataHasher
{
    std::size_t operator()(const MatPassDataHash& k) const
    {
        size_t seed = 0;
        GlobalUtils::HashCombine(seed, k.PassId);
        GlobalUtils::HashCombine(seed, k.SetIndex);
        GlobalUtils::HashCombine(seed, k.Binding);
        return seed;
    }
};

class Material : public RefCountBase
{
public:
    Material(SafePtr<GfxTechnique> technique);
    ~Material();

    ShaderDomain::Enum          GetMaterialType() const { return m_MaterialType; }
    SafePtr<GfxTechnique>       GetTechnique() const;
    MaterialPassSlot            GetMaterialPassSlot(PassID passId) const;
    bool                        CanRenderToPass(PassID passId) const;

    bool                        SetProperty(const std::string& name, u32 value)
    { return SetProperty<u32>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::uvec2& value)
    { return SetProperty<glm::uvec2>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::uvec3& value)
    { return SetProperty<glm::uvec3>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::uvec4& value)
    { return SetProperty<glm::uvec4>(name, value); }

    bool                        SetProperty(const std::string& name, s32 value)
    { return SetProperty<s32>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::ivec2& value)
    { return SetProperty<glm::ivec2>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::ivec3& value)
    { return SetProperty<glm::ivec3>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::ivec4& value)
    { return SetProperty<glm::ivec4>(name, value); }

    bool                        SetProperty(const std::string& name, float value)
    { return SetProperty<float>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::vec2& value)
    { return SetProperty<glm::vec2>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::vec3& value)
    { return SetProperty<glm::vec3>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::vec4& value)
    { return SetProperty<glm::vec4>(name, value); }

    bool                        SetProperty(const std::string& name, const glm::mat2& value)
    { return SetProperty<glm::mat2>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::mat3& value)
    { return SetProperty<glm::mat3>(name, value); }
    bool                        SetProperty(const std::string& name, const glm::mat4& value)
    { return SetProperty<glm::mat4>(name, value); }

    void SetTexture(const std::string& name, SafePtr<Texture> texture);

    SafePtr<class GfxPipeline>  GetPipeline(PassID passId, SafePtr<FrameGraph> frameGraph);

private:
    struct MaterialElement
    {
        PassID                  PassId;
        StorageBufferElement    Element;
    };

    friend class Renderer;
    using MatPassDataMap = FlatHashMap<MatPassDataHash, u8*, MatPassDataHasher>;
    using MaterialElementsMap = FlatHashMap<std::string, std::vector<MaterialElement>>;
    using TextureMap = FlatHashMap<std::string, SafePtr<Texture>>;

    SafePtr<GfxTechnique>                           m_Technique;
    MaterialElementsMap                             m_Constants;
    MatPassDataMap                                  m_PassData;
    std::mutex                                      m_DataMutex;
    FlatHashMap<PassID, MaterialPassSlot>           m_AllocatedSlots;
    FlatHashMap<MaterialPipelineHash, PipelineHandle, boost::hash<lne::MaterialPipelineHash>>       m_AllocatedPipelines;
    bool                                            m_IsTransparent{ false };
    TextureMap                                      m_Textures;
    u32                                             m_DirtyFrames{ 0 };
    ShaderDomain::Enum                              m_MaterialType{ ShaderDomain::eUnknown };

private:
    template<typename T> requires std::is_trivially_copyable_v<T>
    bool SetProperty(const std::string& name, const T& value)
    {
        return SetProperty(name, TypeIdHelper<T>::Get(), &value, sizeof(value));
    }
    bool SetProperty(const std::string& name, TypeId typeID, const void* value, u64 size);
    void                        InvalidateMaterial();
    bool                        IsOfShaderElementType(TypeId typeId, ShaderElementType::Enum elemType);
    bool                        CopyPassDataToBuffers(vk::CommandBuffer cmdBuffer, u32 frameIndex);
};
}
