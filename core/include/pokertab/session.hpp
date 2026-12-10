// ============================================================================
// session.hpp — one poker session: players and their money
// ----------------------------------------------------------------------------
// Owner: David Martindale (naming contract).
// Implements REQ-1 (create session) and REQ-5 / REQ-6 (add player, reject
// duplicates). Buy-ins and cash-outs land in later REQs; the
// data shape for them (Appendix B) is already here so those PRs only add
// methods.
// ============================================================================
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "pokertab/money.hpp"
#include "pokertab/player.hpp"

namespace pokertab {

    enum class AddPlayerError { EmptyName, DuplicateName };


    enum class RemovePlayerError {
        PlayerNotFound,
        HasTransactions

    };

    //report an unsuccessful buy-in without changing the session
    enum class BuyInError
    {
        AlreadyCashedOut,
        PlayerNotFound,
        InvalidAmount,
        AmountTooLarge
    };

    //report an unsuccessful cash-out without changing the session
    enum class CashOutError
    {
        AlreadyCashedOut,
        PlayerNotFound,
        InvalidAmount,
        AmountTooLarge
    };

    //report why a session cannot be settled
    enum class SettleUpError
    {
        NotAllCashedOut,  // a player who bought in has not cashed out yet
        Unbalanced        // total buy-ins != total cash-outs
    };

    //one transfer in the settle-up result: fromPlayerId pays toPlayerId
    struct Payment
    {
        int fromPlayerId = 0;
        int toPlayerId = 0;
        Cents amountCents = 0;
    };

    class Session {
    public:
        bool settled = false;
        // REQ-1: new empty session with a user-supplied name and the current date.
        static Session create(std::string name);
        // Same, with an explicit YYYY-MM-DD date (tests, reloads).
        static Session create(std::string name, std::string date);

        const std::string& name() const { return name_; }
        const std::string& date() const { return date_; }
        Cents defaultBuyInCents() const { return defaultBuyInCents_; }
        void setDefaultBuyInCents(Cents c) { defaultBuyInCents_ = c; }

        const std::vector<Player>& players() const { return players_; }
        std::vector<Player>& players() { return players_; }

        // REQ-5 / REQ-6: add a player by name. Names are trimmed; comparison is
        // case-insensitive. Returns std::nullopt on success (the player is
        // players().back()), or the reason it was rejected.
        std::optional<AddPlayerError> addPlayer(std::string_view name);

        std::optional<RemovePlayerError> removePlayer(int playerId);

        const Player* findPlayer(int id) const;
        Player* findPlayer(int id);

        //record an initial buy-in or re-buy using the same validated operation
        //return std::nullopt on success or an error without adding a transaction
        std::optional<BuyInError> recordBuyIn(int playerId, std::string_view amount);

        // REQ-26: sum of every buy-in in the session
        Cents potCents() const;

        //mock for the tests, will be fixed later
        std::optional<CashOutError> recordCashOut(int playerId, std::string_view amount);

        //work out who pays whom so every loser pays exactly what they lost and
        //every winner receives exactly what they won. Fills `payments` and
        //returns std::nullopt on success, or an error and leaves `payments` empty.
        //players who never bought in are skipped; anyone else must have cashed out
        std::optional<SettleUpError> recordSettleUp(std::vector<Payment>& payments);

        // Next ids handed out by the session; persisted so reloads stay unique.
        int nextPlayerId() const { return nextPlayerId_; }
        int nextTransactionId() const { return nextTransactionId_; }

    private:
        friend class SessionStore;
        std::string name_;
        std::string date_;
        Cents defaultBuyInCents_ = 2000;
        std::vector<Player> players_;
        int nextPlayerId_ = 1;
        int nextTransactionId_ = 1;
    };

    // YYYY-MM-DD in local time
    std::string todayIsoDate();
    // trims leading/trailing whitespace
    std::string trimmed(std::string_view s);

}  // namespace pokertab
