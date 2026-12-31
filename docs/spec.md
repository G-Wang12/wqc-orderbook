# Order book specification

**Status:** draft for team review. Nothing here is built yet.

## Purpose

A reusable C++23 order book and matching engine for one product.

Orders go in; trades and book changes come out. The book has no threads, clocks,
networking, storage or randomness. The same commands in the same order always
give the same result, so a book can be tested exactly and rebuilt from a log.

## Terms

| Term | Meaning |
| --- | --- |
| Bid / ask | An order to buy / an order to sell |
| Resting order | An order waiting on the book |
| Incoming order | The order being placed now |
| Level | All resting orders on one side at one price |
| Fill | One trade between the incoming order and one resting order |
| Tick | The smallest price step for a product |

## What belongs where

| The library | The exchange using it |
| --- | --- |
| Matching orders and choosing who is filled | Creating order IDs and owner IDs |
| Cancelling and reducing resting orders | Accounts, cash, positions and position limits |
| Preventing trades with yourself | Converting money to ticks |
| Reporting every fill and book change | Logging, networking and storage |
| Answering questions about the book | Threads, order pacing and trading hours |

## Basic types

- **Price:** a signed 64-bit whole number of ticks. Never a decimal, which would
  bring rounding errors. Zero and negative prices are allowed; an exchange that
  doesn't want them must reject them.
- **Quantity:** an unsigned 64-bit whole number.
- **Order ID:** an unsigned 64-bit number chosen by the exchange. It must never be
  reused. The book can only detect reuse while the original order is still
  resting.
- **Owner ID:** a 128-bit value chosen by the exchange, so a UUID fits directly.
  The book only checks whether two owner IDs are equal.

## Version 0.1

Everything the competition needs, with FIFO matching.

### Placing an order

An order has an ID, owner, side, quantity and one of these types:

| Type | Trades at | Unfilled quantity |
| --- | --- | --- |
| Limit, good till cancelled (GTC) | Its limit price or better | Rests on the book |
| Limit, immediate or cancel (IOC) | Its limit price or better | Discarded |
| Market | Any price | Discarded |

Matching rules:

1. The best opposite price trades first: the lowest ask or the highest bid.
2. Within a level, the matching method decides who is filled. In 0.1 that is
   always FIFO: the earliest order first.
3. Every fill happens at the resting order's price.
4. Matching stops when the incoming order is filled, no remaining price is
   acceptable, or self-trade prevention applies.

The result contains the fills in order, the book changes, and one outcome:

| Outcome | Meaning |
| --- | --- |
| Filled | Nothing is left |
| Rested | The rest is on the book |
| Discarded | The rest of an IOC or market order was dropped |
| Self-trade | Matching stopped at the owner's own order; the rest was dropped |
| No liquidity | A market order found nothing to trade with |

### Self-trade prevention

An owner never trades with themselves. When the next order in the queue has the
same owner as the incoming order, matching stops and the rest of the incoming
order is dropped. Earlier fills stand and the resting order is untouched. This is
commonly called "cancel newest".

### Cancelling

- **Cancel one order,** given its ID and owner. The whole remaining quantity
  leaves the book, and the result reports how much was cancelled.
- **Cancel all of an owner's orders** on this book. The result lists each order
  and its cancelled quantity. Finding none is a success, not an error.

Fills that already happened are never undone. An order that is already filled or
cancelled is reported as unknown.

### Reducing an order

An order's remaining quantity can be lowered without losing its place in the
queue. The new quantity must be above zero and below the current one. To increase
the quantity or change the price, cancel and place a new order, which goes to the
back of the queue.

### Rejected commands

A rejected command returns an error and leaves the book unchanged.

| Error | Applies to |
| --- | --- |
| Quantity is zero | Place, reduce |
| Order ID is already resting | Place |
| Level's total quantity would exceed 64 bits | Place |
| No resting order with this ID | Cancel one, reduce |
| Order belongs to another owner | Cancel one, reduce |
| New quantity is not smaller | Reduce |

### Book changes

Each successful command reports its changes to resting orders, in order: **added**,
**quantity changed** or **removed**. Applying them in sequence to an empty copy
reproduces the book, which is how an exchange can feed price displays and logs.

### Viewing the book

- Best bid and best ask, each with its total quantity
- Total quantity per level, for the best N levels on each side
- Every resting order, in queue order within each level
- One resting order by ID

### Rules that must always hold

- The best bid is below the best ask.
- Every resting order has a quantity above zero and appears exactly once.
- No level is empty.
- A level's total equals the sum of its orders.
- An incoming order's fills never exceed its quantity.
- Quantity is conserved: every unit placed is filled, resting, cancelled or
  discarded.

### Threads

One thread may use a book at a time. The library does no locking. Separate books
are independent and can run on separate threads.

## Matching methods

Better prices always trade first. Methods differ only in how they share an
incoming order among the orders **within one level**.

Exchanges commonly describe their methods as steps run in sequence, each sharing
out what the previous one left ([CME's steps][cme-steps]). We should do the same:
a method is a list of small steps, so new methods mostly reuse existing ones.

| Step | What it does |
| --- | --- |
| FIFO | Fills the earliest order first |
| Pro-rata | Shares by order size, rounding down |
| Top order | Fills the order that first set the current best price |
| Priority group | Gives a chosen group its share first |

Rounding down in pro-rata can leave some quantity over, so a method containing it
must end with FIFO. That gives leftovers to the earliest orders. This is
[CME's approach][cme-steps]. Eurex instead goes from the largest order to the
smallest, rounding each share up ([T7 reference][t7], 7.4.2).

### Methods to support

| Method | Steps | Used by | Version |
| --- | --- | --- | --- |
| **FIFO** (price-time) | FIFO | [CME][cme-list], [Eurex][eurex] | 0.1 |
| **Pro-rata** | Pro-rata, FIFO | [CME][cme-list]; [Eurex][eurex] rounds differently | 0.2 |
| **Threshold pro-rata** | Pro-rata ignoring shares below a minimum, FIFO | [CME][cme-list] | 0.2 |
| **Split FIFO / pro-rata** | FIFO for a set percentage, pro-rata, FIFO | [CME][cme-tt] | 0.3 |
| **Top order + pro-rata** | Top order, pro-rata, FIFO | [CME][cme-steps] | 0.3 |
| **Market maker share** | Priority group for a set percentage, then FIFO or pro-rata | [CME][cme-steps] | 0.4 |
| **Customer priority** | Priority group first, then FIFO or pro-rata | [NYSE American Options][nyse], [Nasdaq NTX][ntx] | 0.4 |

Considered, but only if a project asks:

- **Time-pro-rata** ([Eurex][eurex]): like pro-rata, but earlier orders get a
  larger share. Needs its exact formula from Eurex's reference documents.
- **Broker preference** ([TSX][tsx]): orders from the same broker as the incoming
  order go first. Priority groups can't express it directly, because who goes
  first depends on the incoming order.

### Self-trades outside FIFO

FIFO checks for a self-trade one order at a time. Any method that isn't pure FIFO
fills a level as a group, so it checks the whole level **before** sharing anything
out. If the owner has an order anywhere in that level, nothing trades there and
the rest of the incoming order is dropped. Fills at better prices stand.

This is Eurex's "cancel aggressive" rule ([T7 reference][t7], 7.6.1). CME also
checks the level as a group, but its version cancels the entire incoming order,
including what could have traded at better prices ([CME][cme-smp]).

### Keeping a place in the queue

The rule is the same for every method: reducing an order keeps its place. CME and
Eurex both move an order to the back only when its quantity goes up or its price
changes, along with a few cases that don't apply here ([CME][cme-steps],
[T7 reference][t7], 4.2.2). Neither documents a different rule for pro-rata.

### Examples

A rests 20, then B rests 60, then C rests 20, all at one price. An incoming order
for 50 arrives:

| Method | A | B | C |
| --- | --- | --- | --- |
| FIFO | 20 | 30 | 0 |
| Pro-rata | 10 | 30 | 10 |
| Split, 40% FIFO | 20 | 23 | 7 |

In the split, FIFO shares out 20, all to A. The other 30 is shared pro-rata between
B and C as 22.5 and 7.5, rounded down to 22 and 7. The 1 left over goes to B, the
earliest order still open.

Leftovers alone: three orders of 10 share an incoming 10. Each gets 3, and the
earliest gets the 1 left over, giving 4, 3 and 3.

## Settings

Options are chosen when a book is created and never change afterwards. They are
ordinary values rather than C++ template choices, so one exchange can load each
product's settings from a file and mix methods.

| Setting | 0.1 | Later |
| --- | --- | --- |
| Matching method | FIFO | The methods above |
| Self-trade prevention | Cancel newest | Cancel oldest, cancel both, decrement |

Invalid settings, such as a percentage above 100, are rejected on creation.

## Roadmap

| Version | Adds |
| --- | --- |
| **0.1** | Limit and market orders, cancel, reduce, FIFO, cancel-newest, viewing |
| **0.2** | Pro-rata and threshold pro-rata |
| **0.3** | Split and top-order methods; fill-or-kill and post-only orders |
| **0.4** | Priority groups; more self-trade prevention modes |
| **Later** | Custom matching steps written by users; hidden and iceberg orders |

- **Fill-or-kill:** trade the full quantity immediately, or do nothing.
- **Post-only:** rest on the book, or be rejected if it would trade immediately.

Before 1.0, any version may change the interface.

### Not planned

- **Stop orders and expiry times.** They need market triggers or a clock. An
  exchange can build them on top using place and cancel.
- **Auctions and batch matching.** They collect orders and trade them together at
  one price, so they are a different kind of engine.

## Testing

- Every rule and example here has a test.
- Random commands run against both the real book and a slow, simple version, and
  the results must match. The rules that must always hold are checked throughout.
- Replaying the reported changes must reproduce the book.
- All tests run under the memory and data race checkers in CI.

## Performance

Correctness comes first. Two goals shape the design from the start:

- Cancelling one order should not slow down as its level gets longer.
- Reading the best price should not slow down as the book grows.

Benchmarks come with 0.1. We make no speed claims until they exist.

[cme-list]: https://cmegroupclientsite.atlassian.net/wiki/spaces/EPICSANDBOX/pages/457218479/Supported+Matching+Algorithms
[cme-steps]: https://cmegroupclientsite.atlassian.net/wiki/spaces/EPICSANDBOX/pages/457218521/CME+Globex+Matching+Algorithm+Steps
[cme-smp]: https://cmegroupclientsite.atlassian.net/wiki/spaces/EPICSANDBOX/pages/457640025
[cme-tt]: https://library.tradingtechnologies.com/user-setup/cme-overview.html
[eurex]: https://www.eurex.com/ex-en/trade/order-book-trading/matching-principles
[nyse]: https://www.nyse.com/publicdocs/nyse/markets/amex-options/Trading_Priority_Information.pdf
[ntx]: https://www.nasdaq.com/solutions/nasdaq-tx-options
[t7]: https://www.nodalexchange.com/wp-content/uploads/T7_Release_15.0_-_Functional_Reference-Part_1_Version_1.pdf
[tsx]: https://www.tsx.com/ebooks/en/order-types-guide/12
