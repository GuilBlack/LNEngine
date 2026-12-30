#pragma once
#include "Engine/Core/Utils/Defines.h"

namespace lne
{

namespace LightType
{
enum Enum : u32
{
    eDirectional = 0,
    ePoint = 1,
    eSpot = 2
};
}

namespace ShaderStage
{
enum Enum : u8
{
    eVertex = 0,
    eTessellationControl = 1,
    eTessellationEvaluation = 2,
    eGeometry = 3,
    eFragment = 4,
    eCompute = 5,
    eMesh = 6,
    eTask = 7,
    eUnknown = 255
};

enum Mask
{
    mVertex = 1 << 0,
    mTessellationControl = 1 << 1,
    mTessellationEvaluation = 1 << 2,
    mGeometry = 1 << 3,
    mFragment = 1 << 4,
    mCompute = 1 << 5,
    mUnknown = 1 << 6
};

extern const char** s_Enum;

inline std::string_view ToString(Enum type)
{
    return s_Enum[type];
}

inline Mask ToMask(Enum type)
{
    return (Mask)(1 << type);
}
}

namespace ShaderElementType
{
enum Enum : u8
{
    eUnknown,
    eFloat, eFloat2, eFloat3, eFloat4,
    eInt, eInt2, eInt3, eInt4,
    eUInt, eUInt2, eUInt3, eUInt4,
    eMatrix2x2, eMatrix3x3, eMatrix4x4
};

extern const char** s_Enum;

inline std::string_view ToString(Enum type)
{
    return s_Enum[type];
}
}

namespace DescriptorType
{
enum Enum : u8
{
    eUniformOnly =          0,
    eStorageOnly =          1,
    eUniformAndStorage =    2,
};

extern const char** s_Enum;

inline std::string_view ToString(Enum type)
{
    return s_Enum[type];
}
}

namespace ShaderDomain
{
enum Enum : char
{
    eUnknown =      -1,
    eMesh =         0,
    ePostProcess =  1,
    eMeshlet =      2,
    eCompute =      3,
};

constexpr u32 NUM_MATERIAL_TYPES = 4;
}

namespace ShaderSetIndexType
{
enum Enum : char
{
    eUnknown =              -1,
    eGlobal =               0,
    eMaterial =             1,
    eTexture =              2,
    eVertex =               3,
    eTransform =            4,
    eLight =                5,
    eComputeParams =        6,
    eCustom =               7, // will probably be used at some point
};

constexpr u32 NUM_MATERIAL_SET_INDICES = 8;
}

namespace PipelineType
{
enum Enum : u8
{
    eUnknown = 0,
    eGraphics,
    eCompute
};
}

namespace FrameGraphResourceType
{
enum Enum : u8
{
    eUnknown = 0,
    eTexture,
    eBuffer,
    eAttachment,
    eProxy
};

extern const char** s_Enum;

inline std::string_view ToString(Enum type)
{
    return s_Enum[type];
}
}

namespace ResourceType
{
enum Enum : u8
{
    eUnknown = 0,
    eTexture,
    eBuffer,
    ePipeline,
    eShader,
    eImageView,
    eDescriptorSet
};

extern const char** s_Enum;

inline std::string_view ToString(Enum type)
{
    return s_Enum[type];
}
}

namespace StorageBufferType
{
enum Enum : u8
{
    eStatic = 0,
    eDynamic
};
}

namespace GeometryType
{
enum Enum : u8
{
    eClassic = 0, // traditional vertex/index buffer
    eMeshlet
};
}

namespace RenderPassType
{
enum Enum : u8
{
    eGraphics = 0,
    eCompute,
    eTransfer
};
}

namespace TextureUsageType
{
enum Enum : u8
{
    eUnknown = 0,
    eSampled,
    eStorage,
    eSampledAndStorage
};
}

namespace TransparencyMode
{
enum Enum : u8
{
    eOpaque,                // no blending
    eTransparent,           // standard src alpha
    ePremultiplied,         // src is premultiplied by alpha
    eAdditive,              // glow/particles
    eAlphaAdditive,         // soft add: alpha scales the add
    eMultiply,              // color burn/multiply
    eScreen,                // 1 - (1-S)*(1-D)
    eDisabled               // no blend and no depth (for post-process)
};
}

namespace DepthMode
{
enum Enum : u8
{
    eNone = 0,
    eReadOnly = 1,
    eReadWrite = 2
};
}

// TODO: convert these to enum namespaces
enum class EFillMode : u8
{
    Solid = 0,
    Wireframe = 1,
    Point = 2
};

enum class ECullMode : u8
{
    None = 0,
    Front = 1,
    Back = 2,
    FrontAndBack = 3
};

enum class EBlendColorWriteMask : u8
{
    Red = 1 << 0,
    Green = 1 << 1,
    Blue = 1 << 2,
    Alpha = 1 << 3,
    All = Red | Green | Blue | Alpha
};

enum class EWindingOrder : u8
{
    CounterClockwise = 0,
    Clockwise = 1,
};

enum class ECompareOperation : u8
{
    Never = 0,
    Less = 1,
    Equal = 2,
    LessOrEqual = 3,
    Greater = 4,
    NotEqual = 5,
    GreaterOrEqual = 6,
    Always = 7
};

enum class EQueueFamilyType : u8
{
    Graphics,
    Compute,
    Transfer,
    Present
};

inline std::string_view QueueFamilyTypeToString(EQueueFamilyType type)
{
    switch (type)
    {
    case EQueueFamilyType::Graphics: return "Graphics";
    case EQueueFamilyType::Compute: return "Compute";
    case EQueueFamilyType::Transfer: return "Transfer";
    case EQueueFamilyType::Present: return "Present";
    default: return "Unknown";
    }
}
}
