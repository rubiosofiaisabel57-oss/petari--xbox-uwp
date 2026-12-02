#include "petari/platform/DynamicResolution.hpp"

#include <algorithm>
#include <cmath>

namespace petari::platform {

DynamicResolution::DynamicResolution() noexcept : DynamicResolution(Settings{}) {}

DynamicResolution::DynamicResolution(Settings settings) noexcept : m_settings(settings) {
    m_scale = std::clamp(m_settings.initialScale, 0.01F, 1.0F);
}

void DynamicResolution::SetOutputSize(RenderSize output) noexcept {
    if (output.width == 0 || output.height == 0) return;
    m_output = output;
    // Do not start below 480p. On outputs smaller than 480p, fit to output.
    const float minScaleX = static_cast<float>(m_settings.minimum.width) /
                            static_cast<float>(output.width);
    const float minScaleY = static_cast<float>(m_settings.minimum.height) /
                            static_cast<float>(output.height);
    const float requiredScale = std::min(1.0F, std::min(minScaleX, minScaleY));
    // Start at the smallest scale that still produces at least 854x480.
    // This remains 480p even when the display output is 1440p or 4K.
    m_scale = requiredScale;
    m_smoothedGpuMs = 0.0F;
    m_sampleCount = 0;
    m_adjustCooldown = 0;
}

void DynamicResolution::Reset() noexcept {
    m_scale = std::clamp(m_settings.initialScale, 0.01F, 1.0F);
    if (m_output.width && m_output.height) SetOutputSize(m_output);
}

void DynamicResolution::SubmitGpuFrameTime(float gpuMilliseconds) noexcept {
    if (!std::isfinite(gpuMilliseconds) || gpuMilliseconds <= 0.0F) return;

    // Exponential moving average smooths short spikes before changing resolution.
    constexpr float alpha = 0.08F;
    m_smoothedGpuMs = (m_sampleCount == 0)
        ? gpuMilliseconds
        : (alpha * gpuMilliseconds + (1.0F - alpha) * m_smoothedGpuMs);
    ++m_sampleCount;

    if (m_adjustCooldown > 0) {
        --m_adjustCooldown;
        return;
    }
    if (m_sampleCount < 30) return;

    const float target = m_settings.targetFrameMs;
    if (m_smoothedGpuMs > target * m_settings.decreaseThreshold) {
        const float minScaleX = static_cast<float>(std::min(m_settings.minimum.width, m_output.width)) /
                                static_cast<float>(std::max(1U, m_output.width));
        const float minScaleY = static_cast<float>(std::min(m_settings.minimum.height, m_output.height)) /
                                static_cast<float>(std::max(1U, m_output.height));
        const float minScale = std::min(minScaleX, minScaleY);
        m_scale = std::max(minScale, m_scale - m_settings.scaleStep);
        m_adjustCooldown = 20;
    } else if (m_smoothedGpuMs < target * m_settings.increaseThreshold) {
        m_scale = std::min(1.0F, m_scale + m_settings.scaleStep);
        m_adjustCooldown = 30;
    }
}

RenderSize DynamicResolution::ClampAndAlign(float scale) const noexcept {
    if (!m_output.width || !m_output.height) return m_settings.minimum;
    const auto align = [](std::uint32_t value) {
        value = std::max(2U, value);
        return value & ~1U;
    };
    const auto width = align(static_cast<std::uint32_t>(std::lround(m_output.width * scale)));
    const auto height = align(static_cast<std::uint32_t>(std::lround(m_output.height * scale)));
    return {
        std::clamp(width, std::min(m_settings.minimum.width, m_output.width), m_output.width),
        std::clamp(height, std::min(m_settings.minimum.height, m_output.height), m_output.height)
    };
}

RenderSize DynamicResolution::InternalSize() const noexcept {
    return ClampAndAlign(m_scale);
}

} // namespace petari::platform
