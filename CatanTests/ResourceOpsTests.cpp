#include "economy/ResourceOps.h"

#include <gtest/gtest.h>

using namespace CatanGame;

namespace
{
// Every resource has a different amount, so a mixed-up field shows up in the assertions.
ResourceBundle Distinct()
{
    return ResourceBundle{1, 2, 3, 4, 5};
}
} // namespace

TEST(ResourceOpsTests, GetReturnsTheAmountOfTheRequestedType)
{
    const ResourceBundle bundle = Distinct();
    EXPECT_EQ(ResourceOps::Get(bundle, ResourceType::WOOD), 1);
    EXPECT_EQ(ResourceOps::Get(bundle, ResourceType::BRICK), 2);
    EXPECT_EQ(ResourceOps::Get(bundle, ResourceType::SHEEP), 3);
    EXPECT_EQ(ResourceOps::Get(bundle, ResourceType::WHEAT), 4);
    EXPECT_EQ(ResourceOps::Get(bundle, ResourceType::ORE), 5);
}

TEST(ResourceOpsTests, SingleFillsOnlyTheRequestedType)
{
    for (const ResourceType type : ALL_RESOURCE_TYPES)
    {
        const ResourceBundle bundle = ResourceOps::Single(type, 3);
        for (const ResourceType other : ALL_RESOURCE_TYPES)
            EXPECT_EQ(ResourceOps::Get(bundle, other), other == type ? 3 : 0)
                << ToString(type) << " / " << ToString(other);
    }
}

TEST(ResourceOpsTests, SingleDefaultsToOneCard)
{
    EXPECT_EQ(ResourceOps::Single(ResourceType::ORE), (ResourceBundle{0, 0, 0, 0, 1}));
}

TEST(ResourceOpsTests, AddSumsEachResourceSeparately)
{
    const ResourceBundle sum = ResourceOps::Add(Distinct(), ResourceBundle{10, 20, 30, 40, 50});
    EXPECT_EQ(sum, (ResourceBundle{11, 22, 33, 44, 55}));
}

TEST(ResourceOpsTests, AddingAnEmptyBundleChangesNothing)
{
    EXPECT_EQ(ResourceOps::Add(Distinct(), ResourceBundle{}), Distinct());
}

TEST(ResourceOpsTests, SubtractRemovesEachResourceSeparately)
{
    const ResourceBundle difference = ResourceOps::Subtract(ResourceBundle{11, 22, 33, 44, 55}, Distinct());
    EXPECT_EQ(difference, (ResourceBundle{10, 20, 30, 40, 50}));
}

TEST(ResourceOpsTests, SubtractingMoreThanOwnedGivesNegativeAmounts)
{
    const ResourceBundle difference =
        ResourceOps::Subtract(ResourceBundle{}, ResourceOps::Single(ResourceType::WHEAT, 2));
    EXPECT_EQ(difference.wheat, -2);
    EXPECT_TRUE(ResourceOps::HasNegative(difference));
}

TEST(ResourceOpsTests, ContainsIsTrueForExactlyTheSameBundle)
{
    EXPECT_TRUE(ResourceOps::Contains(Distinct(), Distinct()));
}

TEST(ResourceOpsTests, ContainsIsTrueWhenEveryResourceIsCovered)
{
    EXPECT_TRUE(ResourceOps::Contains(ResourceBundle{2, 3, 4, 5, 6}, Distinct()));
}

TEST(ResourceOpsTests, ContainsIsTrueForAnEmptyNeed)
{
    EXPECT_TRUE(ResourceOps::Contains(ResourceBundle{}, ResourceBundle{}));
    EXPECT_TRUE(ResourceOps::Contains(Distinct(), ResourceBundle{}));
}

TEST(ResourceOpsTests, ContainsIsFalseWhenAnySingleResourceIsShortByOne)
{
    // Missing one card of any one type is enough to fail, no matter how much of the others there is.
    for (const ResourceType type : ALL_RESOURCE_TYPES)
    {
        ResourceBundle have{50, 50, 50, 50, 50};
        const ResourceBundle need = ResourceOps::Single(type, 51);
        EXPECT_FALSE(ResourceOps::Contains(have, need)) << ToString(type);
    }
}

TEST(ResourceOpsTests, TotalCountsAllCards)
{
    EXPECT_EQ(ResourceOps::Total(Distinct()), 15);
    EXPECT_EQ(ResourceOps::Total(ResourceBundle{}), 0);
}

TEST(ResourceOpsTests, IsEmptyOnlyForAnAllZeroBundle)
{
    EXPECT_TRUE(ResourceOps::IsEmpty(ResourceBundle{}));
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_FALSE(ResourceOps::IsEmpty(ResourceOps::Single(type))) << ToString(type);
}

TEST(ResourceOpsTests, HasNegativeDetectsANegativeAmountInAnyField)
{
    EXPECT_FALSE(ResourceOps::HasNegative(Distinct()));
    EXPECT_FALSE(ResourceOps::HasNegative(ResourceBundle{}));
    for (const ResourceType type : ALL_RESOURCE_TYPES)
        EXPECT_TRUE(ResourceOps::HasNegative(ResourceOps::Single(type, -1))) << ToString(type);
}

TEST(ResourceOpsTests, ToStringNamesEveryResourceType)
{
    EXPECT_EQ(ToString(ResourceType::WOOD), "WOOD");
    EXPECT_EQ(ToString(ResourceType::BRICK), "BRICK");
    EXPECT_EQ(ToString(ResourceType::SHEEP), "SHEEP");
    EXPECT_EQ(ToString(ResourceType::WHEAT), "WHEAT");
    EXPECT_EQ(ToString(ResourceType::ORE), "ORE");
}
