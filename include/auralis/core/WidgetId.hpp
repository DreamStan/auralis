#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

namespace auralis {

/**
 * Stable widget identity. Generated once per widget instance and never derived
 * from text or other mutable content.
 */
class WidgetId {
public:
    using Value = std::uint64_t;

    constexpr WidgetId() = default;
    explicit constexpr WidgetId(Value value) : value_(value) {}

    static WidgetId generate();

    constexpr Value value() const { return value_; }
    constexpr bool isValid() const { return value_ != 0; }
    explicit constexpr operator bool() const { return isValid(); }

    friend bool operator==(const WidgetId&, const WidgetId&) = default;
    friend auto operator<=>(const WidgetId& left, const WidgetId& right)
    {
        return left.value_ <=> right.value_;
    }

private:
    Value value_ = 0;
};

} // namespace auralis

template<>
struct std::hash<auralis::WidgetId> {
    std::size_t operator()(const auralis::WidgetId& id) const noexcept
    {
        return std::hash<auralis::WidgetId::Value>{}(id.value());
    }
};
