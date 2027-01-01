#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <variant>

// The values that go into and come out of an OrderBook. See docs/spec.md.

namespace wqc::orderbook {

// A whole number of ticks. May be zero or negative.
using Price = std::int64_t;

using Quantity = std::uint64_t;

// Chosen by the exchange and never reused. A distinct type, so it can't be
// mixed up with a quantity. Write OrderId{42}.
enum class OrderId : std::uint64_t {};

// Chosen by the exchange. Sized to hold a UUID; only ever compared for equality.
struct OwnerId {
    std::array<std::uint8_t, 16> bytes;

    bool operator==(const OwnerId&) const = default;
};

enum class Side : std::uint8_t { Bid, Ask };

// ---- Placing an order ----

enum class TimeInForce : std::uint8_t {
    GoodTillCancelled,  // Unfilled quantity rests on the book.
    ImmediateOrCancel,  // Unfilled quantity is discarded.
};

// Trades at `price` or better.
struct Limit {
    Price price;
    TimeInForce time_in_force = TimeInForce::GoodTillCancelled;

    bool operator==(const Limit&) const = default;
};

// Trades at any price. Unfilled quantity is discarded.
struct Market {
    bool operator==(const Market&) const = default;
};

// A variant, so a market order can't carry a price that would be ignored.
using OrderType = std::variant<Limit, Market>;

struct NewOrder {
    OrderId id;
    OwnerId owner;
    Side side;
    Quantity quantity;
    OrderType type;

    bool operator==(const NewOrder&) const = default;
};

// ---- What is on the book ----

struct RestingOrder {
    OrderId id;
    OwnerId owner;
    Side side;
    Price price;
    Quantity quantity;  // What remains, not the original size.

    bool operator==(const RestingOrder&) const = default;
};

// All resting orders on one side at one price.
struct Level {
    Price price;
    Quantity quantity;  // The sum of its orders.

    bool operator==(const Level&) const = default;
};

// ---- Book changes ----
//
// Applying every change in sequence to an empty copy reproduces the book. Each
// one carries its side and price, so a price display can be kept up to date
// without looking orders up.

// Joined the back of the queue at its price.
struct Added {
    RestingOrder order;

    bool operator==(const Added&) const = default;
};

// Partly filled or reduced. Keeps its place in the queue.
struct QuantityChanged {
    OrderId id;
    Side side;
    Price price;
    Quantity old_quantity;
    Quantity new_quantity;  // Above zero and below old_quantity.

    bool operator==(const QuantityChanged&) const = default;
};

// Fully filled or cancelled.
struct Removed {
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;  // What was left just before removal.

    bool operator==(const Removed&) const = default;
};

using BookChange = std::variant<Added, QuantityChanged, Removed>;

// ---- Results ----

// One trade between the incoming order and one resting order.
struct Fill {
    OrderId resting_order;
    OwnerId resting_owner;
    Price price;  // Always the resting order's price.
    Quantity quantity;

    bool operator==(const Fill&) const = default;
};

enum class Outcome : std::uint8_t {
    Filled,       // Nothing is left.
    Rested,       // The rest is on the book.
    Discarded,    // The rest of an IOC or market order was dropped.
    SelfTrade,    // Stopped at the owner's own order; the rest was dropped.
    NoLiquidity,  // A market order found nothing to trade with.
};

// The lists are views into memory the book reuses. They are valid until the next
// command on that book, or until it is destroyed. Copy anything you need longer.
struct PlaceResult {
    Outcome outcome;
    Quantity unfilled;                    // Resting if the outcome is Rested, otherwise dropped.
    std::span<const Fill> fills;          // In the order they happened.
    std::span<const BookChange> changes;  // In the order they happened.
};

// Why a command was rejected. If several reasons apply, the first in this list
// is returned.
enum class Error : std::uint8_t {
    ZeroQuantity,           // Place, reduce.
    DuplicateOrderId,       // Place: an order with this ID is resting.
    LevelQuantityOverflow,  // Place: the level's total would exceed 64 bits.
    UnknownOrder,           // Cancel, reduce: no resting order has this ID.
    WrongOwner,             // Cancel, reduce: the order belongs to someone else.
    QuantityNotSmaller,     // Reduce.
};

}  // namespace wqc::orderbook
