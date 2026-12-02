#pragma once

#include <memory>
#include "graphics/Shader.hpp"

namespace TileWeaver {
namespace Rendering {

class Renderer {
public:
    Renderer() = default;
    virtual ~Renderer() = default;

    virtual bool initialize() = 0;
    virtual void beginFrame() = 0;
    virtual void render() = 0;
    virtual void endFrame() = 0;
    virtual void shutdown() = 0;
};

} // namespace Rendering
} // namespace TileWeaver

