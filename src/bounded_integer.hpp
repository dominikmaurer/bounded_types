#ifndef BOUNDED_INTEGER_HPP_
#define BOUNDED_INTEGER_HPP_

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <type_traits>

template<typename T>
concept CBoundedIntegerRepresentation = std::integral<T> && (!std::same_as<T, bool>);

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
class BoundedInteger {
    static_assert(lowerLimit <= upperLimit, "lowerLimit must not be greater than upperLimit");

public:
    using RepresentationType = T;

    constexpr BoundedInteger(T value);

    [[nodiscard]] constexpr auto get() const -> T;

    constexpr auto operator=(T value) -> BoundedInteger&;
    constexpr auto operator+=(T value) -> BoundedInteger&;
    constexpr auto operator-=(T value) -> BoundedInteger&;

    [[nodiscard]] constexpr auto operator+(T value) const -> BoundedInteger;
    [[nodiscard]] constexpr auto operator-(T value) const -> BoundedInteger;

    constexpr auto operator++() -> BoundedInteger&;
    constexpr auto operator++(int) -> BoundedInteger;
    constexpr auto operator--() -> BoundedInteger&;
    constexpr auto operator--(int) -> BoundedInteger;

    [[nodiscard]] constexpr operator T() const;
    [[nodiscard]] constexpr auto operator<=>(const BoundedInteger&) const = default;

    [[nodiscard]] constexpr auto getLowerLimit() const -> T;
    [[nodiscard]] constexpr auto getUpperLimit() const -> T;

private:
    T m_value;
};

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr BoundedInteger<T, lowerLimit, upperLimit>::BoundedInteger(T value)
    : m_value(std::clamp(value, lowerLimit, upperLimit)) {
    // Nothing to do here
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::get() const -> T {
    return m_value;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator=(T value) -> BoundedInteger& {
    m_value = std::clamp(value, lowerLimit, upperLimit);

    return *this;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator+=(T value) -> BoundedInteger& {
    if constexpr (std::is_unsigned_v<T>) {
        const auto currentValue = static_cast<std::uintmax_t>(m_value);
        const auto addValue = static_cast<std::uintmax_t>(value);
        const auto upperBound = static_cast<std::uintmax_t>(upperLimit);

        if(addValue > (upperBound - currentValue)) {
            m_value = upperLimit;
        } else {
            m_value = static_cast<T>(currentValue + addValue);
        }
    } else {
        const auto currentValue = static_cast<std::intmax_t>(m_value);
        const auto addValue = static_cast<std::intmax_t>(value);
        const auto lowerBound = static_cast<std::intmax_t>(lowerLimit);
        const auto upperBound = static_cast<std::intmax_t>(upperLimit);

        if(addValue > 0 && currentValue > (upperBound - addValue)) {
            m_value = upperLimit;
        }
        else if(addValue < 0 && currentValue < (lowerBound - addValue)) {
            m_value = lowerLimit;
        } else {
            m_value = static_cast<T>(currentValue + addValue);
        }
    }

    return *this;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator-=(T value) -> BoundedInteger& {
    if constexpr (std::is_unsigned_v<T>) {
        const auto currentValue = static_cast<std::uintmax_t>(m_value);
        const auto subtractValue = static_cast<std::uintmax_t>(value);
        const auto lowerBound = static_cast<std::uintmax_t>(lowerLimit);

        if(subtractValue > (currentValue - lowerBound)) {
            m_value = lowerLimit;
        } else {
            m_value = static_cast<T>(currentValue - subtractValue);
        }
    } else {
        const auto currentValue = static_cast<std::intmax_t>(m_value);
        const auto subtractValue = static_cast<std::intmax_t>(value);
        const auto lowerBound = static_cast<std::intmax_t>(lowerLimit);
        const auto upperBound = static_cast<std::intmax_t>(upperLimit);

        if (subtractValue > 0 && currentValue < (lowerBound + subtractValue)) {
            m_value = lowerLimit;
        } else if(subtractValue < 0 && currentValue > (upperBound + subtractValue)) {
            m_value = upperLimit;
        } else {
            m_value = static_cast<T>(currentValue - subtractValue);
        }
    }

    return *this;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator+(T value) const -> BoundedInteger {
    BoundedInteger result(*this);
    result += value;

    return result;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator-(T value) const -> BoundedInteger {
    BoundedInteger result(*this);
    result -= value;

    return result;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator++() -> BoundedInteger& {
    *this += static_cast<T>(1);

    return *this;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator++(int) -> BoundedInteger {
    BoundedInteger result(*this);
    ++(*this);

    return result;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator--() -> BoundedInteger& {
    *this -= static_cast<T>(1);

    return *this;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::operator--(int) -> BoundedInteger {
    BoundedInteger result(*this);
    --(*this);

    return result;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr BoundedInteger<T, lowerLimit, upperLimit>::operator T() const {
    return m_value;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::getLowerLimit() const -> T {
    return lowerLimit;
}

template<typename T, T lowerLimit, T upperLimit> requires CBoundedIntegerRepresentation<T>
constexpr auto BoundedInteger<T, lowerLimit, upperLimit>::getUpperLimit() const -> T {
    return upperLimit;
}

#endif /* BOUNDED_INTEGER_HPP_ */