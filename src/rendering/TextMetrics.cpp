#include "auralis/rendering/TextMetrics.hpp"

namespace auralis {

namespace {

constexpr float kDefaultAdvanceRatio = 0.55f;
constexpr float kDefaultLineHeightRatio = 1.25f;

} // namespace

TextMetrics::MeasureFn& TextMetrics::measureFn()
{
    static MeasureFn fn;
    return fn;
}

void TextMetrics::setMeasureFn(MeasureFn fn)
{
    measureFn() = std::move(fn);
}

Size TextMetrics::measure(const std::string& text, const TextStyle& style)
{
    const MeasureFn& fn = measureFn();
    if (fn) {
        return fn(text, style);
    }
    const auto glyphs = static_cast<float>(text.size());
    return Size{glyphs * style.fontSize * kDefaultAdvanceRatio, style.fontSize * kDefaultLineHeightRatio};
}

} // namespace auralis
