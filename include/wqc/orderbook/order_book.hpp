#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <variant>
#include <vector>

#include "wqc/orderbook/types.hpp"

namespace wqc::orderbook {

// The earliest order in a level is filled first.
struct Fifo {
    bool operator==(const Fifo&) const = default;
};

// A variant, so later methods can bring their own settings, such as a percentage.
using MatchingMethod = std::variant<Fifo>;

enum class SelfTradePrevention : std::uint8_t {
    CancelNewest,  // Stop matching and drop the rest of the incoming order.
};

struct Settings {
    MatchingMethod matching = Fifo{};
    SelfTradePrevention self_trade_prevention = SelfTradePrevention::CancelNewest;

    bool operator==(const Settings&) const = default;
};

// DRAFT: declared for review, not implemented yet.
//
// An order book and matching engine for one product. The same commands in the
// same order always give the same results.
//
// A rejected command returns an Error and leaves the book unchanged. One thread
// may use a book at a time; separate books are independent.
class OrderBook {
  public:
    // Settings never change afterwards. Throws std::invalid_argument if they are
    // invalid.
    explicit OrderBook(const Settings& settings = {});
    ~OrderBook();

    // Movable but not copyable. A moved-from book may only be destroyed or
    // assigned to.
    OrderBook(OrderBook&&) noexcept;
    OrderBook& operator=(OrderBook&&) noexcept;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    // ---- Commands ----
    //
    // Lists returned by place and cancel_all are views into memory the book
    // reuses. Any later command may overwrite them, even a rejected one, so copy
    // what you need to keep. Viewing the book doesn't affect them.

    // Matches the order, then rests or drops what is left.
    // Errors: ZeroQuantity, DuplicateOrderId, LevelQuantityOverflow.
    [[nodiscard]] std::expected<PlaceResult, Error> place(const NewOrder& order);

    // Takes one order off the book. The result's quantity is what was cancelled.
    // Errors: UnknownOrder, WrongOwner.
    [[nodiscard]] std::expected<Removed, Error> cancel(OrderId id, const OwnerId& owner);

    // Takes all of an owner's orders off the book, earliest placed first. Empty
    // if there were none.
    [[nodiscard]] std::span<const Removed> cancel_all(const OwnerId& owner);

    // Lowers an order's remaining quantity to `new_quantity`. It keeps its place
    // in the queue.
    // Errors: ZeroQuantity, UnknownOrder, WrongOwner, QuantityNotSmaller.
    [[nodiscard]] std::expected<QuantityChanged, Error> reduce(OrderId id, const OwnerId& owner,
                                                               Quantity new_quantity);

    // ---- Viewing the book ----
    //
    // These return copies, which later commands don't affect.

    // Empty if that side has no orders.
    [[nodiscard]] std::optional<Level> best_bid() const;
    [[nodiscard]] std::optional<Level> best_ask() const;

    // Up to `max_levels` levels on one side, best price first.
    [[nodiscard]] std::vector<Level> levels(Side side, std::size_t max_levels) const;

    // Every resting order on one side: best price first, then queue order.
    [[nodiscard]] std::vector<RestingOrder> orders(Side side) const;

    // Empty if no resting order has this ID.
    [[nodiscard]] std::optional<RestingOrder> find(OrderId id) const;

  private:
    // Keeps the data structures out of this header, so they can change freely.
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace wqc::orderbook
