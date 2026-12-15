#include "auralis/styling/Color.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace auralis {

namespace {

int hexDigit(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    if (lower >= 'a' && lower <= 'f') {
        return lower - 'a' + 10;
    }
    throw std::invalid_argument("Color: invalid hex digit");
}

float channelFromByte(int value)
{
    return static_cast<float>(value) / 255.0f;
}

int byteAt(std::string_view digits, std::size_t index)
{
    return hexDigit(digits[index]) * 16 + hexDigit(digits[index + 1]);
}

float mix(float from, float to, float amount)
{
    return from + (to - from) * std::clamp(amount, 0.0f, 1.0f);
}

} // namespace

const Color Color::White{1.0f, 1.0f, 1.0f, 1.0f};
const Color Color::Black{0.0f, 0.0f, 0.0f, 1.0f};
const Color Color::Transparent{0.0f, 0.0f, 0.0f, 0.0f};
const Color Color::Red{1.0f, 0.0f, 0.0f, 1.0f};
const Color Color::Green{0.0f, 1.0f, 0.0f, 1.0f};
const Color Color::Blue{0.0f, 0.0f, 1.0f, 1.0f};

Color::Color(std::string_view hex)
{
    if (!hex.empty() && hex.front() == '#') {
        hex.remove_prefix(1);
    }
    if (hex.size() != 6 && hex.size() != 8) {
        throw std::invalid_argument("Color: expected #RRGGBB or #RRGGBBAA");
    }
    r = channelFromByte(byteAt(hex, 0));
    g = channelFromByte(byteAt(hex, 2));
    b = channelFromByte(byteAt(hex, 4));
    a = hex.size() == 8 ? channelFromByte(byteAt(hex, 6)) : 1.0f;
}

Color Color::fromHex(std::string_view hex)
{
    return Color{hex};
}

Color Color::lerp(const Color& from, const Color& to, float t)
{
    const float amount = std::clamp(t, 0.0f, 1.0f);
    return Color{mix(from.r, to.r, amount),
                 mix(from.g, to.g, amount),
                 mix(from.b, to.b, amount),
                 mix(from.a, to.a, amount)};
}

Color Color::lighter(float amount) const
{
    return Color{mix(r, 1.0f, amount), mix(g, 1.0f, amount), mix(b, 1.0f, amount), a};
}

Color Color::darker(float amount) const
{
    return Color{mix(r, 0.0f, amount), mix(g, 0.0f, amount), mix(b, 0.0f, amount), a};
}

} // namespace auralis
