#pragma once

#include <functional>
#include <string>

#include "auralis/layout/LayoutTypes.hpp"
#include "auralis/styling/TextStyle.hpp"

namespace auralis {

/**
 * Text measurement used during the layout pass, where no renderer is available.
 * A backend installs its own measurer; until then a deterministic monospace
 * approximation is used so that layout stays testable headless.
 */
class TextMetrics {
public:
    using MeasureFn = std::function<Size(const std::string&, const TextStyle&)>;

    static void setMeasureFn(MeasureFn fn);
    static Size measure(const std::string& text, const TextStyle& style);

private:
    static MeasureFn& measureFn();
};

} // namespace auralis
