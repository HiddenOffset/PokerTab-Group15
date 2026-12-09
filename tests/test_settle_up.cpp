// Settle Up tests. Session::settleUp is still a stub, so both cases are
// expected to FAIL (without crashing) until the feature is implemented.
#include <catch_amalgamated.hpp>

#include <map>
#include <string>

#include "pokertab/session.hpp"

using namespace pokertab;

namespace {
    // add a player, buy in once, cash out once; ids are handed out 1, 2, 3...
    void play(Session& s, const std::string& name, const char* in, const char* out) {
        REQUIRE_FALSE(s.addPlayer(name).has_value());
        const int id = s.players().back().id;
        REQUIRE_FALSE(s.recordBuyIn(id, in).has_value());
        REQUIRE_FALSE(s.recordCashOut(id, out).has_value());
    }
}

TEST_CASE("Settle Up rejects a session whose buy-ins and cash-outs do not match",
          "[settle-up][negative]") {
    Session s = Session::create("Test", "2026-12-07");
    play(s, "Alice", "50.00", "20.00");
    play(s, "Bob", "50.00", "60.00");

    // $100.00 in, $80.00 out: $20.00 is unaccounted for
    REQUIRE(s.potCents() == 2000);

    std::vector<Payment> payments;
    CHECK(s.recordSettleUp(payments) == SettleUpError::Unbalanced);
    CHECK(payments.empty());
}

TEST_CASE("Settle Up has every loser pay exactly what they lost and every winner receive exactly what they won",
          "[settle-up][acceptance]") {
    Session s = Session::create("Test", "2026-12-07");
    play(s, "Alice", "50.00", "10.00");  // -40.00: must pay more than one winner
    play(s, "Bob",   "30.00", "10.00");  // -20.00
    play(s, "Cara",  "20.00", "50.00");  // +30.00
    play(s, "Dan",   "20.00", "50.00");  // +30.00
    play(s, "Eve",   "20.00", "20.00");  //   0.00: pays and receives nothing
    REQUIRE(s.potCents() == 0);

    std::vector<Payment> payments;
    REQUIRE_FALSE(s.recordSettleUp(payments).has_value());
    CHECK_FALSE(payments.empty());

    std::map<int, Cents> paid;
    std::map<int, Cents> received;
    for (const Payment& p : payments) {
        CHECK(p.amountCents > 0);
        CHECK(p.fromPlayerId != p.toPlayerId);
        CHECK(s.findPlayer(p.fromPlayerId) != nullptr);
        CHECK(s.findPlayer(p.toPlayerId) != nullptr);
        paid[p.fromPlayerId] += p.amountCents;
        received[p.toPlayerId] += p.amountCents;
    }

    for (const Player& player : s.players()) {
        INFO(player.name << " net " << formatCents(player.netCents()));
        const Cents net = player.netCents();
        CHECK(paid[player.id] == (net < 0 ? -net : 0));
        CHECK(received[player.id] == (net > 0 ? net : 0));
        CHECK(net - received[player.id] + paid[player.id] == 0);
    }
}
