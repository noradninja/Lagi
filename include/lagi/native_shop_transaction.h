#pragma once
#include "lagi/native_shop_catalog.h"
#include <algorithm>

namespace lagi::shop {
enum class Direction { Buy, Sell };
constexpr unsigned maxInventory = 99;
constexpr unsigned maxQuantity = 9;
constexpr std::uint32_t maxDyne = 9999999;

// A quote is computed against the live inventory and wallet at confirmation,
// not a previously displayed balance. No mutation occurs on rejection.
struct Balance {
    int count = 0;
    std::uint32_t dyne = 0;
};
enum class TradeStatus { Accepted, NotListed, InvalidBalance, InvalidQuantity,
                         InsufficientDyne, InventoryFull, InsufficientStock };
struct Trade {
    TradeStatus status;
    Balance after;
    std::uint32_t amount = 0; // actual amount charged/credited after wallet cap
};
inline bool listed(const Catalog& catalog, Category category, ItemId id) {
    if (!valid_id(id, category)) return false;
    const auto& ids = category == Category::Item ? catalog.items : catalog.gunParts;
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}
inline Trade quote(const Catalog& catalog, Category category, Direction direction,
                   ItemId id, Price price, unsigned quantity, Balance before) {
    if (!listed(catalog, category, id)) return {TradeStatus::NotListed, before};
    if (before.count < 0 || before.count > int(maxInventory) || before.dyne > maxDyne)
        return {TradeStatus::InvalidBalance, before};
    if (quantity == 0 || quantity > maxQuantity) return {TradeStatus::InvalidQuantity, before};
    if (direction == Direction::Buy) {
        if (quantity > maxInventory - unsigned(before.count)) return {TradeStatus::InventoryFull, before};
        const auto cost = std::uint32_t(price.buy) * quantity;
        if (cost > before.dyne) return {TradeStatus::InsufficientDyne, before};
        return {TradeStatus::Accepted, {before.count + int(quantity), before.dyne - cost}, cost};
    }
    if (quantity > unsigned(before.count)) return {TradeStatus::InsufficientStock, before};
    // Native halves the unit price before multiplying by the quantity.
    const auto proceeds = std::uint32_t(price.sell()) * quantity;
    const auto credit = std::min(proceeds, maxDyne - before.dyne);
    return {TradeStatus::Accepted, {before.count - int(quantity), before.dyne + credit}, credit};
}

// Native shop Delete clears a nonzero equipped weapon whose last copy has
// been sold. Keep this at owner retirement, not in every sale. The caller
// validates the weapon ID before reading its inventory count.
inline ItemId weapon_after_close(ItemId equipped, int owned) {
    return owned > 0 ? equipped : ItemId(0);
}
} // namespace lagi::shop
