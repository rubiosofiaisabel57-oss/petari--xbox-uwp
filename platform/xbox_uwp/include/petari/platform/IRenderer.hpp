#pragma once

#include <cstdint>

namespace petari::platform {

struct RenderSize final {
    std::uint32_t width{};
    std::uint32_t height{};
};

// Small boundary between game/render code and the platform implementation.
// Keep Wii GX types out of this interface; translate them in a separate GX layer.
class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual bool IsReady() const noexcept = 0;
    virtual void Resize(RenderSize size) = 0;
    virtual void BeginFrame(float r, float g, float b, float a) = 0;
    virtual void Present() = 0;
};

} // namespace petari::platform
