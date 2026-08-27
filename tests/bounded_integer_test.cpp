#include "bounded_integer.hpp"

#include <gtest/gtest.h>
#include <compare>
#include <cstdint>
#include <limits>
#include <type_traits>

using Percent = BoundedInteger<int, 0, 100>;
using SignedRange = BoundedInteger<int, -10, 10>;
using UnsignedRange = BoundedInteger<unsigned int, 10U, 20U>;

using FullInt8 = BoundedInteger<std::int8_t, std::numeric_limits<std::int8_t>::min(), std::numeric_limits<std::int8_t>::max()>;
using FullUInt8 = BoundedInteger<std::uint8_t, std::numeric_limits<std::uint8_t>::min(), std::numeric_limits<std::uint8_t>::max()>;
using FullUInt64 = BoundedInteger<std::uint64_t, std::numeric_limits<std::uint64_t>::min(), std::numeric_limits<std::uint64_t>::max()>;

template<typename BoundedType>
[[nodiscard]] constexpr auto getLowerLimitOf() -> typename BoundedType::RepresentationType {
    return BoundedType(0).getLowerLimit();
}

template<typename BoundedType>
[[nodiscard]] constexpr auto getUpperLimitOf() -> typename BoundedType::RepresentationType {
    return BoundedType(0).getUpperLimit();
}

static constexpr auto s_percentLowerLimit = getLowerLimitOf<Percent>();
static constexpr auto s_percentUpperLimit = getUpperLimitOf<Percent>();

static constexpr auto s_signedLowerLimit = getLowerLimitOf<SignedRange>();
static constexpr auto s_signedUpperLimit = getUpperLimitOf<SignedRange>();

static constexpr auto s_unsignedLowerLimit = getLowerLimitOf<UnsignedRange>();
static constexpr auto s_unsignedUpperLimit = getUpperLimitOf<UnsignedRange>();

static constexpr auto s_int8LowerLimit = getLowerLimitOf<FullInt8>();
static constexpr auto s_int8UpperLimit = getUpperLimitOf<FullInt8>();

static constexpr auto s_uint8LowerLimit = getLowerLimitOf<FullUInt8>();
static constexpr auto s_uint8UpperLimit = getUpperLimitOf<FullUInt8>();

static constexpr auto s_uint64LowerLimit = getLowerLimitOf<FullUInt64>();
static constexpr auto s_uint64UpperLimit = getUpperLimitOf<FullUInt64>();

TEST(CBoundedIntegerRepresentationTest, AcceptsIntegralTypes) {
    static_assert(CBoundedIntegerRepresentation<int>);
    static_assert(CBoundedIntegerRepresentation<unsigned int>);
    static_assert(CBoundedIntegerRepresentation<signed char>);
}

TEST(CBoundedIntegerRepresentationTest, RejectsBoolAndNonIntegralTypes) {
    static_assert(!CBoundedIntegerRepresentation<bool>);
    static_assert(!CBoundedIntegerRepresentation<double>);
    static_assert(!CBoundedIntegerRepresentation<char*>);
}

TEST(BoundedIntegerLimitsTest, GettersReturnTheTemplateLimits) {
    const auto value = Percent(42);

    EXPECT_EQ(value.getLowerLimit(), 0);
    EXPECT_EQ(value.getUpperLimit(), 100);
    EXPECT_EQ(SignedRange(0).getLowerLimit(), -10);
    EXPECT_EQ(SignedRange(0).getUpperLimit(), 10);
}

TEST(BoundedIntegerLimitsTest, GettersAreIndependentOfTheStoredValue) {
    const auto atLowerLimit = Percent(s_percentLowerLimit);
    const auto atUpperLimit = Percent(s_percentUpperLimit);

    EXPECT_EQ(atLowerLimit.getLowerLimit(), atUpperLimit.getLowerLimit());
    EXPECT_EQ(atLowerLimit.getUpperLimit(), atUpperLimit.getUpperLimit());
}

TEST(BoundedIntegerLimitsTest, GettersAreUsableInConstantExpression) {
    static_assert(s_percentLowerLimit == 0);
    static_assert(s_percentUpperLimit == 100);
    static_assert(s_int8LowerLimit == std::numeric_limits<std::int8_t>::min());
    static_assert(s_uint64UpperLimit == std::numeric_limits<std::uint64_t>::max());
}

TEST(BoundedIntegerLimitsTest, GettersReturnTheRepresentationType) {
    static_assert(std::is_same_v<decltype(Percent(0).getLowerLimit()), int>);
    static_assert(std::is_same_v<decltype(FullUInt8(0).getUpperLimit()), std::uint8_t>);
}

TEST(BoundedIntegerLimitsTest, ExposesRepresentationType) {
    static_assert(std::is_same_v<Percent::RepresentationType, int>);
    static_assert(std::is_same_v<UnsignedRange::RepresentationType, unsigned int>);
    static_assert(std::is_same_v<FullInt8::RepresentationType, std::int8_t>);
}

TEST(BoundedIntegerConstructionTest, KeepsValueInsideRange) {
    static constexpr auto s_input = 42;

    EXPECT_EQ(Percent(s_input).get(), s_input);
}

TEST(BoundedIntegerConstructionTest, ClampsValueBelowLowerLimit) {
    static constexpr auto s_input = -5;

    EXPECT_EQ(Percent(s_input).get(), s_percentLowerLimit);
}

TEST(BoundedIntegerConstructionTest, ClampsValueAboveUpperLimit) {
    static constexpr auto s_input = 150;

    EXPECT_EQ(Percent(s_input).get(), s_percentUpperLimit);
}

TEST(BoundedIntegerConstructionTest, ConstructsImplicitlyFromRepresentationType) {
    static constexpr auto s_input = 150;
    const Percent value = s_input;

    EXPECT_EQ(value.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerConstructionTest, IsUsableInConstantExpression) {
    static constexpr auto s_input = 150;
    static constexpr auto s_clamped = Percent(s_input);

    static_assert(s_clamped.get() == s_percentUpperLimit);

    EXPECT_EQ(s_clamped.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerGetTest, IsCallableOnConstObject) {
    static constexpr auto s_input = 42;
    const auto value = Percent(s_input);

    EXPECT_EQ(value.get(), s_input);
}

TEST(BoundedIntegerAssignmentTest, AssignsValueInsideRange) {
    static constexpr auto s_start = 10;
    static constexpr auto s_assigned = 42;
    auto value = Percent(s_start);

    value = s_assigned;

    EXPECT_EQ(value.get(), s_assigned);
}

TEST(BoundedIntegerAssignmentTest, ClampsValueAboveUpperLimit) {
    static constexpr auto s_assigned = 150;
    auto value = Percent(s_percentLowerLimit);

    value = s_assigned;

    EXPECT_EQ(value.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerAssignmentTest, ClampsValueBelowLowerLimit) {
    static constexpr auto s_start = 50;
    static constexpr auto s_assigned = -50;
    auto value = Percent(s_start);

    value = s_assigned;

    EXPECT_EQ(value.get(), s_percentLowerLimit);
}

TEST(BoundedIntegerAssignmentTest, CopyAssignmentKeepsValue) {
    static constexpr auto s_source = 42;
    const auto source = Percent(s_source);
    auto target = Percent(s_percentLowerLimit);

    target = source;

    EXPECT_EQ(target.get(), s_source);
}

TEST(BoundedIntegerAssignmentTest, IsUsableInConstantExpression) {
    static constexpr auto s_assigned = []() -> Percent {
        auto value = Percent(0);
        value = 150;

        return value;
    }();

    static_assert(s_assigned.get() == s_percentUpperLimit);

    EXPECT_EQ(s_assigned.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerAddAssignTest, KeepsResultInsideRange) {
    static constexpr auto s_start = 10;
    static constexpr auto s_addend = 20;
    auto value = Percent(s_start);

    value += s_addend;

    EXPECT_EQ(value.get(), s_start + s_addend);
}

TEST(BoundedIntegerAddAssignTest, SaturatesAtUpperLimit) {
    static constexpr auto s_start = 95;
    static constexpr auto s_addend = 20;
    auto value = Percent(s_start);

    value += s_addend;

    EXPECT_EQ(value.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerAddAssignTest, SaturatesAtLowerLimitForNegativeAddend) {
    static constexpr auto s_start = -5;
    static constexpr auto s_addend = -20;
    auto value = SignedRange(s_start);

    value += s_addend;

    EXPECT_EQ(value.get(), s_signedLowerLimit);
}

TEST(BoundedIntegerAddAssignTest, SaturatesAtUpperLimitForUnsignedRepresentation) {
    static constexpr auto s_start = 18U;
    static constexpr auto s_addend = 5U;
    auto value = UnsignedRange(s_start);

    value += s_addend;

    EXPECT_EQ(value.get(), s_unsignedUpperLimit);
}

TEST(BoundedIntegerSubtractAssignTest, KeepsResultInsideRange) {
    static constexpr auto s_start = 30;
    static constexpr auto s_subtrahend = 20;
    auto value = Percent(s_start);

    value -= s_subtrahend;

    EXPECT_EQ(value.get(), s_start - s_subtrahend);
}

TEST(BoundedIntegerSubtractAssignTest, SaturatesAtLowerLimit) {
    static constexpr auto s_start = 5;
    static constexpr auto s_subtrahend = 20;
    auto value = Percent(s_start);

    value -= s_subtrahend;

    EXPECT_EQ(value.get(), s_percentLowerLimit);
}

TEST(BoundedIntegerSubtractAssignTest, SaturatesAtUpperLimitForNegativeSubtrahend) {
    static constexpr auto s_start = 5;
    static constexpr auto s_subtrahend = -20;
    auto value = SignedRange(s_start);

    value -= s_subtrahend;

    EXPECT_EQ(value.get(), s_signedUpperLimit);
}

TEST(BoundedIntegerSubtractAssignTest, SaturatesAtLowerLimitForUnsignedRepresentation) {
    static constexpr auto s_start = 12U;
    static constexpr auto s_subtrahend = 5U;
    auto value = UnsignedRange(s_start);

    value -= s_subtrahend;

    EXPECT_EQ(value.get(), s_unsignedLowerLimit);
}

TEST(BoundedIntegerFullRangeTest, SignedAdditionSaturatesWithoutOverflowingTheRepresentation) {
    static constexpr auto s_start = std::int8_t{120};
    static constexpr auto s_addend = std::int8_t{100};
    auto value = FullInt8(s_start);

    value += s_addend;

    EXPECT_EQ(static_cast<int>(value.get()), static_cast<int>(s_int8UpperLimit));
}

TEST(BoundedIntegerFullRangeTest, SignedSubtractionSaturatesWithoutOverflowingTheRepresentation) {
    static constexpr auto s_start = std::int8_t{-120};
    static constexpr auto s_subtrahend = std::int8_t{100};
    auto value = FullInt8(s_start);

    value -= s_subtrahend;

    EXPECT_EQ(static_cast<int>(value.get()), static_cast<int>(s_int8LowerLimit));
}

TEST(BoundedIntegerFullRangeTest, SignedSaturationIsFreeOfOverflowInConstantExpression) {
    static constexpr auto s_saturatedUp = FullInt8(std::int8_t{120}) + std::int8_t{100};
    static constexpr auto s_saturatedDown = FullInt8(std::int8_t{-120}) - std::int8_t{100};

    static_assert(s_saturatedUp.get() == s_int8UpperLimit);
    static_assert(s_saturatedDown.get() == s_int8LowerLimit);

    EXPECT_EQ(static_cast<int>(s_saturatedUp.get()), static_cast<int>(s_int8UpperLimit));
    EXPECT_EQ(static_cast<int>(s_saturatedDown.get()), static_cast<int>(s_int8LowerLimit));
}

TEST(BoundedIntegerFullRangeTest, UnsignedSaturatesAtBothEndsOfTheRepresentation) {
    static constexpr auto s_step = std::uint8_t{10};
    auto atUpperLimit = FullUInt8(s_uint8UpperLimit);
    auto atLowerLimit = FullUInt8(s_uint8LowerLimit);

    atUpperLimit += s_step;
    atLowerLimit -= s_step;

    EXPECT_EQ(static_cast<unsigned>(atUpperLimit.get()), static_cast<unsigned>(s_uint8UpperLimit));
    EXPECT_EQ(static_cast<unsigned>(atLowerLimit.get()), static_cast<unsigned>(s_uint8LowerLimit));
}

TEST(BoundedIntegerFullRangeTest, UnsignedSaturatesWhenRepresentationIsAsWideAsTheWideningType) {
    auto atUpperLimit = FullUInt64(s_uint64UpperLimit);
    auto atLowerLimit = FullUInt64(s_uint64LowerLimit);

    ++atUpperLimit;
    --atLowerLimit;

    EXPECT_EQ(atUpperLimit.get(), s_uint64UpperLimit);
    EXPECT_EQ(atLowerLimit.get(), s_uint64LowerLimit);
}

TEST(BoundedIntegerArithmeticTest, PlusLeavesOperandUnchanged) {
    static constexpr auto s_start = 95;
    static constexpr auto s_addend = 20;
    const auto value = Percent(s_start);

    const auto sum = value + s_addend;

    EXPECT_EQ(value.get(), s_start);
    EXPECT_EQ(sum.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerArithmeticTest, MinusLeavesOperandUnchanged) {
    static constexpr auto s_start = 5;
    static constexpr auto s_subtrahend = 20;
    const auto value = Percent(s_start);

    const auto difference = value - s_subtrahend;

    EXPECT_EQ(value.get(), s_start);
    EXPECT_EQ(difference.get(), s_percentLowerLimit);
}

TEST(BoundedIntegerIncrementTest, PreIncrementAdvancesValue) {
    static constexpr auto s_start = 50;
    auto value = Percent(s_start);

    const auto incremented = ++value;

    EXPECT_EQ(value.get(), s_start + 1);
    EXPECT_EQ(incremented.get(), s_start + 1);
}

TEST(BoundedIntegerIncrementTest, PreIncrementSaturatesAtUpperLimit) {
    auto value = Percent(s_percentUpperLimit);

    ++value;

    EXPECT_EQ(value.get(), s_percentUpperLimit);
}

TEST(BoundedIntegerIncrementTest, PostIncrementReturnsPreviousValue) {
    static constexpr auto s_start = 50;
    auto value = Percent(s_start);

    const auto previous = value++;

    EXPECT_EQ(previous.get(), s_start);
    EXPECT_EQ(value.get(), s_start + 1);
}

TEST(BoundedIntegerDecrementTest, PreDecrementLowersValue) {
    static constexpr auto s_start = 50;
    auto value = Percent(s_start);

    const auto decremented = --value;

    EXPECT_EQ(value.get(), s_start - 1);
    EXPECT_EQ(decremented.get(), s_start - 1);
}

TEST(BoundedIntegerDecrementTest, PreDecrementSaturatesAtLowerLimit) {
    auto value = Percent(s_percentLowerLimit);

    --value;

    EXPECT_EQ(value.get(), s_percentLowerLimit);
}

TEST(BoundedIntegerDecrementTest, PostDecrementReturnsPreviousValue) {
    static constexpr auto s_start = 50;
    auto value = Percent(s_start);

    const auto previous = value--;

    EXPECT_EQ(previous.get(), s_start);
    EXPECT_EQ(value.get(), s_start - 1);
}

TEST(BoundedIntegerConversionTest, ExplicitConversionYieldsUnderlyingValue) {
    static constexpr auto s_input = 42;
    const auto value = Percent(s_input);

    EXPECT_EQ(static_cast<int>(value), s_input);
}

TEST(BoundedIntegerConversionTest, ConvertsImplicitlyToRepresentationType) {
    static constexpr auto s_input = 42;
    const auto value = Percent(s_input);

    const int converted = value;

    EXPECT_EQ(converted, s_input);
}

TEST(BoundedIntegerComparisonTest, ThreeWayComparisonYieldsStrongOrdering) {
    static constexpr auto s_low = 10;
    static constexpr auto s_high = 20;

    static_assert(std::is_same_v<decltype(Percent(s_low) <=> Percent(s_high)), std::strong_ordering>);

    EXPECT_TRUE((Percent(s_low) <=> Percent(s_high)) == std::strong_ordering::less);
    EXPECT_TRUE((Percent(s_high) <=> Percent(s_low)) == std::strong_ordering::greater);
    EXPECT_TRUE((Percent(s_low) <=> Percent(s_low)) == std::strong_ordering::equal);
}

TEST(BoundedIntegerComparisonTest, EqualityComparesUnderlyingValues) {
    static constexpr auto s_input = 42;

    EXPECT_TRUE(Percent(s_input) == Percent(s_input));
    EXPECT_FALSE(Percent(s_input) != Percent(s_input));
}

TEST(BoundedIntegerComparisonTest, InequalityComparesUnderlyingValues) {
    static constexpr auto s_low = 10;
    static constexpr auto s_high = 20;

    EXPECT_TRUE(Percent(s_low) != Percent(s_high));
    EXPECT_FALSE(Percent(s_low) == Percent(s_high));
}

TEST(BoundedIntegerComparisonTest, OrdersUnderlyingValues) {
    static constexpr auto s_low = 10;
    static constexpr auto s_high = 20;

    EXPECT_TRUE(Percent(s_low) < Percent(s_high));
    EXPECT_TRUE(Percent(s_low) <= Percent(s_high));
    EXPECT_TRUE(Percent(s_high) > Percent(s_low));
    EXPECT_TRUE(Percent(s_high) >= Percent(s_low));
}

TEST(BoundedIntegerComparisonTest, TreatsEqualValuesAsNotOrdered) {
    static constexpr auto s_input = 42;

    EXPECT_FALSE(Percent(s_input) < Percent(s_input));
    EXPECT_FALSE(Percent(s_input) > Percent(s_input));
    EXPECT_TRUE(Percent(s_input) <= Percent(s_input));
    EXPECT_TRUE(Percent(s_input) >= Percent(s_input));
}

TEST(BoundedIntegerComparisonTest, IsUsableInConstantExpression) {
    static constexpr auto s_low = 10;
    static constexpr auto s_high = 20;

    static_assert(Percent(s_low) < Percent(s_high));
    static_assert(Percent(s_low) == Percent(s_low));
    static_assert(Percent(s_low) != Percent(s_high));
}

TEST(BoundedIntegerComparisonTest, ClampedValuesCompareEqualToTheirLimit) {
    static constexpr auto s_aboveUpperLimit = 150;

    EXPECT_TRUE(Percent(s_aboveUpperLimit) == Percent(s_percentUpperLimit));
}
