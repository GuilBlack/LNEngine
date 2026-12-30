#pragma once
// Standard Library
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <utility>

// Data Structures
#include <array>
#include <bitset>
#include <map>
#include <queue>
#include <span>
#include <stack>
#include <string>
#include <sstream>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "../vendor/BOOST/include/Unordered/boost_unordered.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include "../vendor/IMGUI/imgui/imgui.h"
#include "../vendor/GLM/glm/glm.hpp"
#include "../vendor/GLM/glm/gtc/constants.hpp"
#include "../vendor/GLM/glm/gtc/epsilon.hpp"
#include "../vendor/GLM/glm/gtc/matrix_transform.hpp"
#include "../vendor/GLM/glm/gtc/quaternion.hpp"
#include "../vendor/GLM/glm/gtc/type_ptr.hpp"
#include "../vendor/GLM/glm/gtx/quaternion.hpp"
#include "../vendor/GLM/glm/gtx/transform.hpp"
#include "../vendor/VKBOOTSTRAP/vkbootstrap/src/VkBootstrap.h"

#include "Engine/Core/ApplicationBase.h"
#include "Engine/Core/Layer.h"
#include "Engine/Core/SafePtr.h"
#include "Engine/Core/Window.h"
#include "Engine/Core/Events/ApplicationEvents.h"
#include "Engine/Core/Events/KeyboardEvents.h"
#include "Engine/Core/Events/MouseEvents.h"
#include "Engine/Core/Events/WindowEvents.h"
#include "Engine/Core/Inputs/InputCodes.h"
#include "Engine/Core/Utils/Defines.h"
#include "Engine/Core/Utils/Log.h"
#include "Engine/Core/Utils/Profiling.h"

#include "Engine/Graphics/CommandBuffer.h"
#include "Engine/Graphics/CommandPoolManager.h"
#include "Engine/Graphics/DynamicDescriptorAllocator.h"
#include "Engine/Graphics/Framebuffer.h"
#include "Engine/Graphics/GfxContext.h"
#include "Engine/Graphics/Renderer.h"
#include "Engine/Graphics/WorldEnvironment.h"
#include "Engine/Graphics/WorldRenderer.h"
#include "Engine/Graphics/FrameGraph/FrameGraph.h"
#include "Engine/Graphics/FrameGraph/RenderPass/RenderPasses.h"
#include "Engine/Graphics/ImGui/ImGuiService.h"
#include "Engine/Graphics/Resources/ComputeProgram.h"
#include "Engine/Graphics/Resources/Effect.h"
#include "Engine/Graphics/Resources/GfxTechnique.h"
#include "Engine/Graphics/Resources/Mesh.h"
#include "Engine/Graphics/Resources/Material.h"
#include "Engine/Graphics/Resources/Pipeline.h"
#include "Engine/Graphics/Resources/Texture.h"

#include "Engine/Scene/Components.h"
#include "Engine/Scene/Entity.h"
#include "Engine/Scene/HierarchicalScene.h"

#include <vulkan/vulkan.hpp>
