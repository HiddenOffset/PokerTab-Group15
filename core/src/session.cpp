// ============================================================================
// session.cpp
// ============================================================================
#include "pokertab/session.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <limits>
#include <regex>

namespace pokertab {

    // ---- helpers ---------------------------------------------------------------

    std::string trimmed(std::string_view s) {
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
        return std::string(s);
    }

    static bool equalsIgnoreCase(std::string_view a, std::string_view b) {
        return a.size() == b.size() &&
            std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
            return std::tolower(static_cast<unsigned char>(x)) ==
                std::tolower(static_cast<unsigned char>(y));
                });
    }

    std::string todayIsoDate() {
        const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        char buf[11];
        std::strftime(buf, sizeof buf, "%Y-%m-%d", &local);
        return buf;
    }

    //get the local timestamp for each recorded transaction
    static std::string currentTimestamp()
    {
        const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        char buffer[20];
        std::strftime(buffer, sizeof buffer, "%Y-%m-%dT%H:%M:%S", &local);
        return buffer;
    }

    // ---- Player ----------------------------------------------------------------

    Cents Player::totalInCents() const {
        Cents total = 0;
        for (const auto& t : transactions) total += t.amountCents;
        return total;
    }

    Cents Player::netCents() const {
        return cashOutCents ? *cashOutCents - totalInCents() : 0;
    }

    // ---- Session ---------------------------------------------------------------

    Session Session::create(std::string name) {
        return create(std::move(name), todayIsoDate());
    }

    Session Session::create(std::string name, std::string date) {
        Session s;
        s.name_ = trimmed(name);
        s.date_ = std::move(date);
        return s;
    }

    std::optional<AddPlayerError> Session::addPlayer(std::string_view rawName) {
        const std::string name = trimmed(rawName);
        if (name.empty()) return AddPlayerError::EmptyName;
        for (const auto& p : players_) {
            if (equalsIgnoreCase(p.name, name)) return AddPlayerError::DuplicateName;
        }
        Player p;
        p.id = nextPlayerId_++;
        p.name = name;
        players_.push_back(std::move(p));
        return std::nullopt;
    }

    std::optional<RemovePlayerError> Session::removePlayer(int playerId) {
        auto playerIt = std::find_if(
            players_.begin(),
            players_.end(),
            [playerId](const Player& player) {
                return player.id == playerId;
            }
        );

        if (playerIt == players_.end()) {
            return RemovePlayerError::PlayerNotFound;
        }

        if (!playerIt->transactions.empty()) {
            return RemovePlayerError::HasTransactions;
        }

        players_.erase(playerIt);
        return std::nullopt;
    }

    const Player* Session::findPlayer(int id) const {
        for (const auto& p : players_) if (p.id == id) return &p;
        return nullptr;
    }

    Player* Session::findPlayer(int id) {
        for (auto& p : players_) if (p.id == id) return &p;
        return nullptr;
    }

    //validate before updating the transaction history or its next id
    std::optional<BuyInError> Session::recordBuyIn(int playerId, std::string_view amount)
    {
        Player* player = findPlayer(playerId);
        if (player == nullptr)
        {
            return BuyInError::PlayerNotFound;
        }

        if (player->cashedOut())
        {
            return BuyInError::AlreadyCashedOut;
        }

        const auto cents = parseCents(amount);

        // i have to check whether the overflow guard in money.cpp's parseCents is triggered or not through regex
        // although it might be better to simply just get rid of parseCents and lean on regex
        // that's a refactor question though
        if (!cents)
        {
            static const std::regex dollarFormat(
                R"(\$?([0-9]+(\.[0-9]{0,2})?|\.[0-9]{1,2}))");

            return std::regex_match(trimmed(amount), dollarFormat)
                ? BuyInError::AmountTooLarge
                : BuyInError::InvalidAmount;
        }

        if (*cents <= 0)
        {
            return BuyInError::InvalidAmount;
        }

        //prevent integer overflow when totals are recalculated
        const Cents maxCents = std::numeric_limits<Cents>::max();
        if (*cents > maxCents - player->totalInCents() ||
            *cents > maxCents - potCents())
        {
            return BuyInError::AmountTooLarge;
        }

        const Transaction transaction{ nextTransactionId_, currentTimestamp(), *cents };
        player->transactions.push_back(transaction);
        ++nextTransactionId_;
        return std::nullopt;
    }

    Cents Session::potCents() const {
        Cents pot = 0;
        for (const auto& p : players_) {
            pot += p.totalInCents();
            if (p.cashedOut()) {
                pot -= p.totalOutCents();
            }
        }
        return pot;
    }

    std::optional<CashOutError> Session::recordCashOut(int playerId, std::string_view amount) {
        Player* player = findPlayer(playerId);
        if (player == nullptr) {
            return CashOutError::PlayerNotFound;
        }

        if (player->cashedOut()) {
            return CashOutError::AlreadyCashedOut;
        }

        const auto cents = parseCents(amount);

        // same guard as recordBuyIn
        if (!cents) {
            static const std::regex dollarFormat(
                R"(\$?([0-9]+(\.[0-9]{0,2})?|\.[0-9]{1,2}))");

            return std::regex_match(trimmed(amount), dollarFormat)
                ? CashOutError::AmountTooLarge
                : CashOutError::InvalidAmount;
        }

        if (*cents <= 0) {
            return CashOutError::InvalidAmount;
        }

        if (*cents > potCents()) {
            return CashOutError::AmountTooLarge;
        }

        player->cashOutCents = *cents;
        return std::nullopt;
    }

    //match losers to winners greedily in player order: each payment fully
    //settles a loser or a winner, so there are at most players - 1 payments
    std::optional<SettleUpError> Session::recordSettleUp(std::vector<Payment>& payments) {
        payments.clear(); // just in case payments, which should be empty, gets passed through w stuff inside

        struct Balance { int playerId; Cents cents; };
        std::vector<Balance> losers;
        std::vector<Balance> winners;
        for (const auto& p : players_) {
            if (!p.cashedOut()) {
                if (p.transactions.empty()) continue;  // never played
                return SettleUpError::NotAllCashedOut;
            }
            const Cents net = p.netCents();
            if (net < 0) losers.push_back({ p.id, -net });
            else if (net > 0) winners.push_back({ p.id, net });
        }

        // everyone left has cashed out, so a non-empty pot means money is missing or extra
        if (potCents() != 0) {
            return SettleUpError::Unbalanced;
        }

        std::size_t l = 0;
        std::size_t w = 0;
        while (l < losers.size() && w < winners.size()) {
            const Cents amount = std::min(losers[l].cents, winners[w].cents);
            payments.push_back({ losers[l].playerId, winners[w].playerId, amount });
            losers[l].cents -= amount;
            winners[w].cents -= amount;
            if (losers[l].cents == 0) ++l;
            if (winners[w].cents == 0) ++w;
        }
        return std::nullopt;
    }

}  // namespace pokertab
