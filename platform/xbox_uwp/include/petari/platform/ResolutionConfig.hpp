#pragma once

#include "petari/platform/IRenderer.hpp"

#include <cstdint>

namespace petari::platform {

enum class ResolutionPreset : std::uint8_t {
    Performance = 0,
    Balanced,
    High,
    VeryHigh,
    Ultra
};

struct ResolutionOption {
    ResolutionPreset preset;
    RenderSize size;
    const char* name;
    std::uint32_t targetFps;
};

class ResolutionConfig {
public:
    static constexpr std::uint32_t TargetFps = 60;

    inline static constexpr ResolutionOption Options[] = {
        {ResolutionPreset::Performance, {854, 480}, "Rendimiento", 60},
        {ResolutionPreset::Balanced, {1280, 720}, "Equilibrado", 60},
        {ResolutionPreset::High, {1920, 1080}, "Alta", 60},
        {ResolutionPreset::VeryHigh, {2560, 1440}, "Muy alta", 60},
        {ResolutionPreset::Ultra, {3840, 2160}, "Ultra", 60}
    };

    static constexpr std::uint32_t OptionCount = 5;

    static constexpr ResolutionOption Get(
        ResolutionPreset preset) noexcept {
        const auto index = static_cast<std::uint32_t>(preset);
        return index < OptionCount ? Options[index] : Options[0];
    }

    static constexpr ResolutionOption Default() noexcept {
        return Options[0];
    }
};

} // namespace petari::platform
