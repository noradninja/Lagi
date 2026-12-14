#pragma once
#include <cstdint>
#include <utility>
#include <vector>

namespace lagi::shop {
// The native shop receives a pair of EAs to signed halfword ID lists,
// each terminated by -1. Keep authored order and separate item/gun lists.
enum class Category { Item, GunPart };
using ItemId = std::uint16_t;
struct Catalog {
    std::vector<ItemId> items;
    std::vector<ItemId> gunParts;
};
inline bool valid_id(ItemId id, Category category) {
    return category == Category::Item ? id >= 1 && id <= 0x38
                                      : id >= 0x3a && id <= 0x41;
}

template<class Read16, class Valid>
bool read_list(std::uint32_t address, Category category, Read16 read16,
               Valid valid, std::vector<ItemId>& out) {
    if (!address || (address & 1u)) return false;
    std::vector<ItemId> next;
    // Bound traversal even if a malformed file contains no terminator.
    const unsigned limit = category == Category::Item ? 0x38u : 8u;
    for (unsigned i = 0; i <= limit; ++i) {
        if (!valid(address, 2)) return false;
        const auto id = static_cast<ItemId>(read16(address));
        if (id == 0xffffu) { out = std::move(next); return true; }
        if (i == limit || !valid_id(id, category) || address > 0xfffffffdu)
            return false;
        next.push_back(id);
        address += 2;
    }
    return false;
}

template<class Read16, class Read32, class Valid>
bool read_buy_catalog(std::uint32_t descriptor, Read16 read16, Read32 read32,
                      Valid valid, Catalog& out) {
    if (!descriptor || (descriptor & 3u) || descriptor > 0xfffffff8u ||
        !valid(descriptor, 8)) return false;
    Catalog next;
    if (!read_list(read32(descriptor), Category::Item, read16, valid, next.items) ||
        !read_list(read32(descriptor + 4), Category::GunPart, read16, valid, next.gunParts))
        return false;
    out = std::move(next);
    return true;
}

// COMMON's shop sale-order pointer table. Slots 0 and 3 correspond to
// consumables and gun parts; slots 1/2 are not shop merchandise.
template<class Read16, class Read32, class Valid>
bool read_sell_catalog(Read16 read16, Read32 read32, Valid valid, Catalog& out) {
    constexpr std::uint32_t table = 0x20efbc;
    if (!valid(table, 16)) return false;
    Catalog next;
    if (!read_list(read32(table), Category::Item, read16, valid, next.items) ||
        !read_list(read32(table + 12), Category::GunPart, read16, valid, next.gunParts))
        return false;
    out = std::move(next);
    return true;
}

// Native item record at COMMON 20C3F4, stride 12: +2 is the big-endian
// unsigned buy price for shop items. Sale proceeds are truncated half-price.
// Do not use the two signed bytes of sObjectListEntry as a price, or apply
// this interpretation to non-shop records (e.g. berserk BP costs).
struct Price {
    std::uint16_t buy = 0;
    std::uint16_t sell() const { return buy >> 1; }
};
template<class Read16, class Valid>
bool read_price(ItemId id, Category category, Read16 read16, Valid valid, Price& out) {
    if (!valid_id(id, category)) return false;
    const std::uint32_t address = 0x20c3f6u + 12u * id;
    if (!valid(address, 2)) return false;
    out.buy = static_cast<std::uint16_t>(read16(address));
    return true;
}
} // namespace lagi::shop
