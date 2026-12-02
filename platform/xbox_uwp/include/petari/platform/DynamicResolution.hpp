#pragma once

#include "petari/platform/IRenderer.hpp"

#include <cstdint>

namespace petari::platform {

// Resolution policy for an FPS-first profile. Rendering starts at 854x480 and
// never drops below 480p; it may scale up when GPU frame time has headroom.
class DynamicResolution final {
public:
    struct Settings final {
        RenderSize minimum{854, 480};
        RenderSize maximum{1920, 1080};
        float targetFrameMs{16.6667F}; // 60 FPS
        float increaseThreshold{0.82F};
        float decreaseThreshold{0.96F};
        float scaleStep{0.05F};
        float initialScale{0.444444F}; // 854 / 1920; 480 / 1080
    };

    DynamicResolution() noexcept;
    explicit DynamicResolution(Settings settings) noexcept;
    void SetOutputSize(RenderSize output) noexcept;
    void Reset() noexcept;
    void SubmitGpuFrameTime(float gpuMilliseconds) noexcept;

    [[nodiscard]] RenderSize InternalSize() const noexcept;
    [[nodiscard]] float Scale() const noexcept { return m_scale; }
    [[nodiscard]] float TargetFrameMs() const noexcept { return m_settings.targetFrameMs; }

private:
    [[nodiscard]] RenderSize ClampAndAlign(float scale) const noexcept;

    Settings m_settings;
    RenderSize m_output{};
    float m_scale{};
    float m_smoothedGpuMs{};
    std::uint32_t m_sampleCount{};
    std::uint32_t m_adjustCooldown{};
};

} // namespace petari::platform
