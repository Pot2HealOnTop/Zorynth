#ifndef __SKILL_DATA_SOURCE_KEYS
#define __SKILL_DATA_SOURCE_KEYS

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "data/DataSourceKey.h"
#include <SFML/Graphics/Rect.hpp>
#include <string>

namespace zorynth {
inline constexpr DataSourceKey<std::string> SkillOffer0Name{
    "skill_offer.0.name"};
inline constexpr DataSourceKey<std::string> SkillOffer0Description{
    "skill_offer.0.description"};
inline constexpr DataSourceKey<AssetHandle<TextureAsset>> SkillOffer0Icon{
    "skill_offer.0.icon"};
inline constexpr DataSourceKey<std::string> SkillOffer1Name{
    "skill_offer.1.name"};
inline constexpr DataSourceKey<std::string> SkillOffer1Description{
    "skill_offer.1.description"};
inline constexpr DataSourceKey<AssetHandle<TextureAsset>> SkillOffer1Icon{
    "skill_offer.1.icon"};
inline constexpr DataSourceKey<std::string> SkillOffer2Name{
    "skill_offer.2.name"};
inline constexpr DataSourceKey<std::string> SkillOffer2Description{
    "skill_offer.2.description"};
inline constexpr DataSourceKey<AssetHandle<TextureAsset>> SkillOffer2Icon{
    "skill_offer.2.icon"};
inline constexpr DataSourceKey<sf::IntRect> SkillOffer0IconArea{
    "skill_offer.0.icon_area"};
inline constexpr DataSourceKey<sf::IntRect> SkillOffer1IconArea{
    "skill_offer.1.icon_area"};
inline constexpr DataSourceKey<sf::IntRect> SkillOffer2IconArea{
    "skill_offer.2.icon_area"};
inline constexpr DataSourceKey<bool> SkillOffer0Visible{
    "skill_offer.0.visible"};
inline constexpr DataSourceKey<bool> SkillOffer1Visible{
    "skill_offer.1.visible"};
inline constexpr DataSourceKey<bool> SkillOffer2Visible{
    "skill_offer.2.visible"};
inline constexpr DataSourceKey<int> SkillOfferChosen{"skill_offer.chosen"};
} // namespace zorynth

#endif // __SKILL_DATA_SOURCE_KEYS
