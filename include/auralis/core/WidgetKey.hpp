#pragma once

#include <string>
#include <string_view>

namespace auralis {

/** Optional explicit identity supplied by the builder, e.g. `.key("dialog.confirm")`. */
class WidgetKey {
public:
    WidgetKey() = default;
    WidgetKey(std::string_view value) : value_(value) {}
    WidgetKey(const char* value) : value_(value) {}

    const std::string& value() const { return value_; }
    bool empty() const { return value_.empty(); }
    explicit operator bool() const { return !empty(); }

    bool operator==(const WidgetKey&) const = default;
    auto operator<=>(const WidgetKey&) const = default;

private:
    std::string value_;
};

} // namespace auralis
