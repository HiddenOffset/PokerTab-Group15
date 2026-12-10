// ============================================================================
// dashboard.hpp — the one screen of Poker Tab (boundary class)
// ----------------------------------------------------------------------------
// Owner: Nishanth Mahendran (naming contract).
// Holds the current session and draws the New Session dialog or the
// dashboard each frame. Every change goes through core and is saved at
// once (REQ-2, REQ-4). Handlers map to use cases:
//   onCreateSession  Create Session   (REQ-1)
//   onOpenRecent     Create Session   (REQ-3)
//   onAddPlayer      Add Player       (REQ-5, REQ-6)
//req-9, req-10 and req-11: record and validate player buy-ins
//   onCashOut        Record Cash-out  (REQ-14)  planned
//   onUndo           Corrections      (REQ-22)  planned
// ============================================================================
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "pokertab/session.hpp"

namespace pokertab {

    class Dashboard {
    public:
        Dashboard();

        // Called once per frame inside an ImGui window with a menu bar.
        void draw(double nowSeconds);

        // ---- use case handlers -------------------------------------------------
        void onCreateSession(const std::string& name, const std::string& defaultBuyIn);
        void onOpenRecent(const std::filesystem::path& path);
        void onAddPlayer(const std::string& name);
        void onRemovePlayer(int playerId);
        void onBuyIn(int playerId, const std::string& amount);
        void onCashOut(int playerId, const std::string& amount);  // planned
        //this will handle the settlemnt action for the dashboard
        void onSettleUp();
        //End of handler declaration 
        void onUndo();                                            // planned

        bool hasSession() const { return session_.has_value(); }
		//This will return if it has been settled
        bool isSettled() const { return settled_; }
        //ending addition
    private:
        void persist();
        void showStatus(std::string text);
        void refreshRecent();

        void drawNewSessionDialog();
        void drawHeader();
        void drawRoster();
        void drawSidePanel();

        std::optional<Session> session_;
        std::filesystem::path sessionPath_;
       //Bennging of settle up
        bool settled_ = false; //Tracking if the settle has been done properly
		std::vector<Payment> payments_; // vector to hold the payments for the settle up
		//Ending of settle up
       
        // new-session dialog
        std::string newName_;
        std::string newDefaultBuyIn_ = "20.00";
        std::string newError_;
        std::vector<std::filesystem::path> recent_;

        // dashboard
        std::string playerInput_;
        std::string playerError_;
        //track the selected player and editable amount across frames
        int selectedPlayerId_ = 0;
        std::string buyInAmount_ = "20.00";
        std::string buyInError_;
        std::string cashOutAmount_; // related to REQ-14
        std::string cashOutError_;
        std::string status_;        // confirmation strip (REQ-21)
        double statusUntil_ = 0;    // clock time when the strip clears
        double now_ = 0;
        bool focusPlayerInput_ = false;
    };

}  // namespace pokertab
