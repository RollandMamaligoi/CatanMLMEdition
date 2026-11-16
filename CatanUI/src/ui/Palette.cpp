#include "ui/Palette.h"

namespace catan::ui::palette
{

namespace
{

constexpr Color kMissingColor{255, 0, 255};
constexpr Color kGenericHarbor{240, 232, 212};

} // namespace

Color ForTerrain(Terrain terrain)
{
    switch (terrain)
    {
    case Terrain::Hills:
        return {196, 104, 66};
    case Terrain::Forest:
        return {52, 124, 66};
    case Terrain::Pasture:
        return {142, 198, 96};
    case Terrain::Fields:
        return {232, 198, 86};
    case Terrain::Mountains:
        return {142, 148, 158};
    case Terrain::Desert:
        return {226, 206, 154};
    }
    return kMissingColor;
}

Color ForTerrainMotif(Terrain terrain)
{
    switch (terrain)
    {
    case Terrain::Hills:
        return {138, 58, 38};
    case Terrain::Forest:
        return {24, 78, 40};
    case Terrain::Pasture:
        return {246, 246, 240};
    case Terrain::Fields:
        return {168, 118, 30};
    case Terrain::Mountains:
        return {92, 96, 108};
    case Terrain::Desert:
        return {198, 170, 110};
    }
    return kMissingColor;
}

Color ForResource(Resource resource)
{
    switch (resource)
    {
    case Resource::Brick:
        return {178, 80, 48};
    case Resource::Lumber:
        return {40, 112, 58};
    case Resource::Wool:
        return {150, 206, 112};
    case Resource::Grain:
        return {230, 190, 64};
    case Resource::Ore:
        return {118, 126, 142};
    }
    return kMissingColor;
}

Color ForPlayer(PlayerColor color)
{
    switch (color)
    {
    case PlayerColor::Red:
        return {214, 52, 52};
    case PlayerColor::Blue:
        return {44, 104, 220};
    case PlayerColor::White:
        return {238, 238, 238};
    case PlayerColor::Orange:
        return {242, 142, 32};
    }
    return kMissingColor;
}

Color ForHarbor(HarborKind harbor)
{
    switch (harbor)
    {
    case HarborKind::Generic:
        return kGenericHarbor;
    case HarborKind::Brick:
        return ForResource(Resource::Brick);
    case HarborKind::Lumber:
        return ForResource(Resource::Lumber);
    case HarborKind::Wool:
        return ForResource(Resource::Wool);
    case HarborKind::Grain:
        return ForResource(Resource::Grain);
    case HarborKind::Ore:
        return ForResource(Resource::Ore);
    }
    return kMissingColor;
}

Color TextOn(Color background)
{
    return background.Luminance() > 0.6f ? Color{28, 28, 28} : Color{250, 250, 250};
}

} // namespace catan::ui::palette
