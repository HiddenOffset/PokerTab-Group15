// ============================================================================
// dashboard.cpp — Dear ImGui drawing and use case handlers
// ============================================================================
#include "dashboard.hpp"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>

#include "pokertab/money.hpp"
#include "pokertab/session_store.hpp"

namespace fs = std::filesystem;

namespace pokertab {

    namespace {
        const ImVec4 kErrorRed(0.85f, 0.25f, 0.25f, 1); //Red values
        const ImVec4 kPositiveGreen(0.20f, 0.75f, 0.35f, 1); //This is added for the green color

        //This is going to be for the ... when the name is too long
        std::string displayNameForColumn(const std::string& name, float maxWidth) {
            if (ImGui::CalcTextSize(name.c_str()).x <= maxWidth) {
                return name;
            }
            //This will remove the last character until it can be ...
            std::string shortened = name;

            while (shortened.size() > 3) {
                shortened.pop_back();
                //This will check for the name shortened and make it to an ...
                const std::string candidate = shortened + "...";
                if (ImGui::CalcTextSize(candidate.c_str()).x <= maxWidth) {
                    return candidate;
                }
            }
            return "...";
        }
    }
    //end of the ... for the name column

    Dashboard::Dashboard() { refreshRecent(); }

    // ---- helpers ---------------------------------------------------------------

    void Dashboard::showStatus(std::string text) {
        status_ = std::move(text);
        statusUntil_ = now_ + 3.0;
    }

    void Dashboard::persist() {
        try {
            session_->settled = isSettled();
            SessionStore::save(*session_, sessionPath_);
        }
        catch (const std::exception& e) {
            showStatus(std::string("Save failed: ") + e.what());
        }
    }

    void Dashboard::refreshRecent() {
        recent_.clear();
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(SessionStore::defaultSessionsDir(), ec)) {
            const auto filename = entry.path().filename().string();
            if (entry.is_regular_file() && filename.size() >= std::string(SessionStore::kFileExtension).size() && filename.compare(filename.size() - std::string(SessionStore::kFileExtension).size(), std::string(SessionStore::kFileExtension).size(), SessionStore::kFileExtension) == 0)
                recent_.push_back(entry.path());
        }
        std::sort(recent_.begin(), recent_.end(), [](const fs::path& a, const fs::path& b) {
            return a.filename().string() > b.filename().string();  // date prefix => newest first
            });
        if (recent_.size() > 8) recent_.resize(8);
    }

    // ---- use case handlers -----------------------------------------------------

    // Create Session (REQ-1, REQ-2)
    void Dashboard::onCreateSession(const std::string& rawName, const std::string& defaultBuyIn) {
        const std::string name = trimmed(rawName);
        const auto buyIn = parseCents(defaultBuyIn);
        if (name.empty()) {
            newError_ = "Enter a session name.";
            return;
        }
        if (!buyIn || *buyIn <= 0) {
            newError_ = "Default buy-in must be a positive dollar amount, e.g. 20.00";
            return;
        }
        Session s = Session::create(name);  // today's date
        s.setDefaultBuyInCents(*buyIn);
        sessionPath_ = SessionStore::pathFor(s);
        session_ = std::move(s);
        // Reset settlement status for a new session
        settled_ = false;
        payments_.clear();
        //reset buy-in controls for this session
        selectedPlayerId_ = 0;
        buyInAmount_ = formatCents(*buyIn).substr(1);
        buyInError_.clear();
        cashOutError_.clear();
        newError_.clear();
        persist();
        showStatus("Created session \"" + name + "\"");
        focusPlayerInput_ = true;
    }

    // Create Session, open an existing file (REQ-3)
    void Dashboard::onOpenRecent(const fs::path& path) {
        try {
            session_ = SessionStore::load(path);
            sessionPath_ = path;
            payments_.clear();
            settled_ = session_->settled && !session_->recordSettleUp(payments_).has_value();
            //restore buy-in controls when opening a saved session
            selectedPlayerId_ = session_->players().empty() ? 0 : session_->players().front().id;
            buyInAmount_ = formatCents(session_->defaultBuyInCents()).substr(1);
            buyInError_.clear();
            cashOutError_.clear();
            newError_.clear();
            showStatus("Opened " + path.filename().string());
        }
        catch (const std::exception& e) {
            newError_ = e.what();
        }
    }

    // Add Player (REQ-5, REQ-6)
    void Dashboard::onAddPlayer(const std::string& rawName) {
        const std::string name = trimmed(rawName);
        if (auto err = session_->addPlayer(name)) {
            playerError_ = *err == AddPlayerError::EmptyName ? "Enter a player name."
                : "\"" + name + "\" is already on the roster.";
            return;
        }
        playerError_.clear();
        playerInput_.clear();
        //select the first player automatically
        if (selectedPlayerId_ == 0)
        {
            selectedPlayerId_ = session_->players().back().id;
        }
        persist();
        showStatus("Added " + name + " to the roster");
        focusPlayerInput_ = true;
    }
    // Remove Player (REQ-7)
    void Dashboard::onRemovePlayer(int playerId) {
        if (!session_) {
            return;
        }

        const Player* player = session_->findPlayer(playerId);
        if (player == nullptr) {
            showStatus("Player not found.");
            return;
        }

        const std::string playerName = player->name;

        if (auto error = session_->removePlayer(playerId)) {
            if (*error == RemovePlayerError::HasTransactions) {
                showStatus("Cannot remove " + playerName + " because they have buy-ins.");
            }
            else {
                showStatus("Player not found.");
            }
            return;
        }

        if (selectedPlayerId_ == playerId) {
            selectedPlayerId_ = session_->players().empty()
                ? 0
                : session_->players().front().id;
        }

        persist();
        showStatus("Removed " + playerName + " from the roster.");
    }

    //REQ-9 record the initial buy-in or an additional re-buy for a player
    void Dashboard::onBuyIn(int playerId, const std::string& amount)
    {
        if (!session_)
        {
            buyInError_ = "Create or open a session first.";
            return;
        }

        const auto error = session_->recordBuyIn(playerId, amount);
        if (error)
        {
            switch (*error)
            {
            case BuyInError::AlreadyCashedOut:
                buyInError_ = "Player has already cashed out and can no longer buy-in.";
                break;
            case BuyInError::PlayerNotFound:
                buyInError_ = "Select a valid player.";
                break;
            case BuyInError::InvalidAmount:
                buyInError_ = "Enter a positive dollar amount with at most two decimal places.";
                break;
            case BuyInError::AmountTooLarge:
                buyInError_ = "Buy-in is too large for this session.";
                break;
            }
            return;
        }

        selectedPlayerId_ = playerId;
        buyInError_.clear();
        const Player* player = session_->findPlayer(playerId);
        showStatus("Recorded " + formatCents(player->transactions.back().amountCents) +
            " buy-in for " + player->name);
        persist();
    }
    void Dashboard::onCashOut(int playerId, const std::string& amount) {    // REQ-14, planned
        // not even sure if this is reachable but onBuyIn does the same thing soooo
        if (!session_)
        {
            cashOutError_ = "Create or open a session first.";
            return;
        }

        const auto error = session_->recordCashOut(playerId, amount);
        if (error) {
            switch (*error)
            {
            case CashOutError::AlreadyCashedOut:
                cashOutError_ = "Player has already cashed out.";
                break;
            case CashOutError::PlayerNotFound:
                cashOutError_ = "Select a valid player.";
                break;
            case CashOutError::InvalidAmount:
                cashOutError_ = "Enter a positive dollar amount with at most two decimal places.";
                break;
            case CashOutError::AmountTooLarge:
                cashOutError_ = "Cash-out is too large for this session.";
                break;
            }
            return;
        }


        selectedPlayerId_ = playerId;
        cashOutError_.clear();
        const Player* player = session_->findPlayer(playerId);
        showStatus("Recorded " + formatCents(player->transactions.back().amountCents) +
            " cash-out for " + player->name);
        persist();
    }
    //Addition of the settle up funciton
    //this is going to settle the running session and stores the payment results/ Any of the errors are put on the dashboard
    void Dashboard::onSettleUp() {
        if (!session_) {
            showStatus("Create or open a session first.");
            return;
        }
		payments_.clear(); // Clear previous payments/or any attempt results

        //This keeps records and fill payments when it is good
        if (auto error = session_->recordSettleUp(payments_)) {
            payments_.clear(); //clears
            
            if (*error == SettleUpError::NotAllCashedOut) {
                showStatus("Must cash out all before settling up.");
            }
            else if (*error == SettleUpError::Unbalanced) {
                showStatus("Buy-Ins and cash-outs are not balanced. Check.");
            }
            return;
        }
        //Will only wokr if thesessuib after record settle up has passed
		settled_ = true;
        persist();
		showStatus("Everything has been settle up!.");
    }
    
//end of addition 

    void Dashboard::onUndo() {  // REQ-22, planned
        //look at the last session transactionId, see if it's buyIn or cashOut,
        //then do the opposite with the amount from that transaction
    }

    // ---- frame -----------------------------------------------------------------

    void Dashboard::draw(double nowSeconds) {
        now_ = nowSeconds;
        if (session_) {
            if (ImGui::BeginMenuBar()) {
                if (ImGui::BeginMenu("Session")) {
                    if (ImGui::MenuItem("New session...")) {
                        session_.reset();
                        selectedPlayerId_ = 0;
                        buyInError_.clear();
                        cashOutError_.clear();
                        newName_.clear();
                        refreshRecent();
                    }
                    ImGui::Separator();
                    ImGui::TextDisabled("%s", sessionPath_.string().c_str());
                    ImGui::EndMenu();
                }
                ImGui::EndMenuBar();
            }
            if (!session_) return;  // reset inside the menu this frame

            drawHeader();
            ImGui::Spacing();

            const float side = 300;
            ImGui::BeginChild("left", ImVec2(ImGui::GetContentRegionAvail().x - side - 12, 0));
            drawRoster();
            ImGui::EndChild();

            ImGui::SameLine();
            ImGui::BeginChild("right", ImVec2(side, 0));
            drawSidePanel();
            ImGui::EndChild();
        }
        else {
            drawNewSessionDialog();
        }
    }

    // ---- New Session dialog (REQ-1, REQ-3) ------------------------------------

    void Dashboard::drawNewSessionDialog() {
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(560, 0));
        if (!ImGui::IsPopupOpen("New session")) ImGui::OpenPopup("New session");

        if (!ImGui::BeginPopupModal("New session", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) return;

        ImGui::TextUnformatted("Session name");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        bool submit = ImGui::InputTextWithHint("##name", "Friday night", &newName_, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextDisabled("Required. Used as the file name.");
        ImGui::Spacing();

        ImGui::Columns(2, nullptr, false);
        ImGui::TextUnformatted("Date");
        ImGui::BeginDisabled();
        std::string today = todayIsoDate();
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##date", &today, ImGuiInputTextFlags_ReadOnly);
        ImGui::EndDisabled();
        ImGui::TextDisabled("Set automatically to today.");
        ImGui::NextColumn();
        ImGui::TextUnformatted("Default buy-in");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##buyin", &newDefaultBuyIn_);
        ImGui::TextDisabled("Pre-fills every buy-in.");
        ImGui::Columns(1);
        ImGui::Spacing();

        if (!recent_.empty()) {
            ImGui::SeparatorText("Or open a recent session");
            for (const auto& p : recent_) {
                ImGui::TextUnformatted(p.filename().string().c_str());
                ImGui::SameLine(ImGui::GetWindowWidth() - 70);
                ImGui::PushID(p.string().c_str());
                if (ImGui::SmallButton("Open")) {
                    onOpenRecent(p);
                    if (session_) ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
            }
            ImGui::Spacing();
        }

        if (!newError_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, kErrorRed);
            ImGui::TextWrapped("%s", newError_.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::Separator();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - 160);
        if (ImGui::Button("Create session", ImVec2(160, 36)) || submit) {
            onCreateSession(newName_, newDefaultBuyIn_);
            if (session_) ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // ---- Dashboard (REQ-5, REQ-24, REQ-25, REQ-26) -----------------------------

    void Dashboard::drawHeader() {
        const Session& s = *session_;
        ImGui::BeginChild("header", ImVec2(0, 78), ImGuiChildFlags_Borders);
        ImGui::TextDisabled("SESSION");
        ImGui::SetWindowFontScale(1.6f);
        ImGui::TextUnformatted(s.name().c_str());
        ImGui::SetWindowFontScale(1.0f);

        ImGui::SameLine(320);
        ImGui::BeginGroup();
        ImGui::TextDisabled("DATE");
        ImGui::TextUnformatted(s.date().c_str());
        ImGui::EndGroup();

        ImGui::SameLine(480);
        ImGui::BeginGroup();
        ImGui::TextDisabled("PLAYERS");
        ImGui::Text("%zu", s.players().size());
        ImGui::EndGroup();

        ImGui::SameLine(ImGui::GetWindowWidth() - 180);
        ImGui::BeginGroup();
        ImGui::TextDisabled("TOTAL POT");
        ImGui::SetWindowFontScale(1.6f);
        ImGui::TextUnformatted(formatCents(s.potCents()).c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::EndGroup();
        ImGui::EndChild();
    }

    void Dashboard::drawRoster() {
        const Session& s = *session_;
        ImGui::TextDisabled("ROSTER");
        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
        const float tableHeight = ImGui::GetContentRegionAvail().y - 110;
        if (ImGui::BeginTable("roster", 7, flags, ImVec2(0, tableHeight))) {
            ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 220.0f); //changed the stretch to fixed and then change 2.0 to 220.0f to make the name column wider
            ImGui::TableSetupColumn("Buy-ins");
            ImGui::TableSetupColumn("Re-buys");
            ImGui::TableSetupColumn("Total in");
            ImGui::TableSetupColumn("Cash-out");
            ImGui::TableSetupColumn("Net");
            ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthStretch, 2.4f);
            ImGui::TableHeadersRow();

            int playerToRemove = 0;

            for (const Player& p : s.players()) {
                ImGui::TableNextRow();

                //This is still for the ... for the name column
				//This is so it can be showed in the table and not be too long
                ImGui::TableNextColumn();

                //This will shorten name for the table if it becomes too wide
                const std::string displayName =
                    displayNameForColumn(p.name, ImGui::GetContentRegionAvail().x);

                //This will show the name
                ImGui::TextUnformatted(displayName.c_str());
                //end of fixed code

                ImGui::TableNextColumn(); ImGui::Text("%d", p.buyInCount());
                //only transactions after the first count as re-buys
                ImGui::TableNextColumn(); ImGui::Text("%d", std::max(0, p.buyInCount() - 1));
                ImGui::TableNextColumn(); ImGui::TextUnformatted(formatCents(p.totalInCents()).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(p.cashedOut() ? formatCents(*p.cashOutCents).c_str() : "-");

                //This will be working on the color coded changes
                ImGui::TableNextColumn();

                const Cents net = p.netCents(); //Calculate the cash-out and total buy-ins

                if (net > 0) {
                    ImGui::PushStyleColor(ImGuiCol_Text, kPositiveGreen); //If the player got money it will be green
                }
                else if (net < 0) {
                    ImGui::PushStyleColor(ImGuiCol_Text, kErrorRed); //player loses money it will become red
                }
                ImGui::TextUnformatted(formatCents(net).c_str());

                if (net != 0) {
					ImGui::PopStyleColor(); //This will put it into netural colors when drawing a nonzero value. So no color here
                }
				//End of color coded changes

                ImGui::PushID(p.id);

                // Disable player actions after settle up
                ImGui::BeginDisabled(settled_);

                if (ImGui::SmallButton("Buy-in"))
                {
                    onBuyIn(p.id, buyInAmount_);
                }

                ImGui::SameLine();
                ImGui::BeginDisabled();
                ImGui::SmallButton("Cash-out");
                ImGui::EndDisabled();

                ImGui::SameLine();
                ImGui::BeginDisabled(!p.transactions.empty());

                if (ImGui::SmallButton("Remove"))
                {
                    playerToRemove = p.id;
                }

                ImGui::EndDisabled();

                ImGui::EndDisabled();
                ImGui::PopID();

            }

            if (playerToRemove != 0) {
                onRemovePlayer(playerToRemove);
            }

            if (s.players().empty()) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("No players yet. Add the first one below.");
            }
            ImGui::EndTable();
        }

        // REQ-5: add player
        // Disable adding players after settle up
        ImGui::BeginDisabled(settled_);
        ImGui::Spacing();
        ImGui::TextUnformatted("Add player");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(260);
        if (focusPlayerInput_) {
            ImGui::SetKeyboardFocusHere();
            focusPlayerInput_ = false;
        }
        const bool enter = ImGui::InputTextWithHint("##player", "Name", &playerInput_, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Add Player", ImVec2(120, 0)) || enter) onAddPlayer(playerInput_);
        ImGui::EndDisabled();
        if (!playerError_.empty()) {
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Text, kErrorRed);
            ImGui::TextUnformatted(playerError_.c_str());
            ImGui::PopStyleColor();
        }

        // REQ-21 confirmation strip + undo placeholder
        ImGui::Spacing();
        ImGui::BeginChild("status", ImVec2(0, 40), ImGuiChildFlags_Borders);
        if (now_ < statusUntil_) ImGui::TextUnformatted(status_.c_str());
        else ImGui::TextDisabled("Confirmations appear here for 3 seconds.");
        ImGui::SameLine(ImGui::GetWindowWidth() - 100);
        ImGui::BeginDisabled();
        ImGui::Button("Undo last");
        ImGui::EndDisabled();
        ImGui::EndChild();
    }

    void Dashboard::drawSidePanel() {
        const Session& s = *session_;
        ImGui::TextDisabled("BUY-IN");
        ImGui::BeginChild("amount", ImVec2(0, 210), ImGuiChildFlags_Borders);
        // Disable transactions after settle up
        ImGui::BeginDisabled(settled_);
        //choose which player receives the transaction
        const Player* selectedPlayer = s.findPlayer(selectedPlayerId_);
        ImGui::TextUnformatted("Player");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("##buyinplayer", selectedPlayer ? selectedPlayer->name.c_str() : "Select a player"))
        {
            for (const Player& player : s.players())
            {
                const bool selected = player.id == selectedPlayerId_;
                ImGui::PushID(player.id);
                if (ImGui::Selectable(player.name.c_str(), selected))
                {
                    selectedPlayerId_ = player.id;
                    buyInError_.clear();
                }
                if (selected)
                {
                    ImGui::SetItemDefaultFocus();
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }

        ImGui::TextUnformatted("Amount ($)");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##amount", &buyInAmount_);

        ImGui::BeginDisabled(selectedPlayerId_ == 0 || s.findPlayer(selectedPlayerId_) == nullptr);
        if (ImGui::Button("Buy-in", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f - 4, 40)))
        {
            onBuyIn(selectedPlayerId_, buyInAmount_);
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(selectedPlayerId_ == 0 || s.findPlayer(selectedPlayerId_) == nullptr);
        if (ImGui::Button("Cash-out", ImVec2(-1, 40)))
        {
            onCashOut(selectedPlayerId_, buyInAmount_);
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled(); // End of disabled transactions
        //Making the settle up button 
        ImGui::Spacing();

        // Disable the settle up button once the session is settled
        ImGui::BeginDisabled(settled_);

        if (ImGui::Button("Settle Up", ImVec2(-1, 40))) {
            onSettleUp();
        }

        ImGui::EndDisabled();

        ImGui::TextWrapped(
            "When the game is finished click settle up to figure out who owes who." //What the function does
        );
        //End of the settle up button


        if (!buyInError_.empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, kErrorRed);
            ImGui::TextWrapped("%s", buyInError_.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::EndChild();

        // ImGui::Dummy(ImVec2(0, ImGui::GetContentRegionAvail().y - 150));
        //Button/pannel for the settle up feature
        ImGui::BeginChild("Finish Up", ImVec2(0, 150), ImGuiChildFlags_Borders);

        ImGui::TextDisabled("Finish Up");
        ImGui::Spacing();
        //display eveything in the finish up pannel 
        if (payments_.empty()) {
            ImGui::TextDisabled("No payments to display.");
        }
        else {
            //Will display every payment returned
            for (const Payment& payment : payments_) {
                const Player* payer = s.findPlayer(payment.fromPlayerId); //Won
                const Player* payee = s.findPlayer(payment.toPlayerId); //Lost

                if (payer != nullptr && payee != nullptr) {
                    ImGui::TextWrapped(
                        "%s owes %s %s",
                        payer->name.c_str(),
                        payee->name.c_str(),
                        formatCents(payment.amountCents).c_str()
                    );
                }
            }
        }

        ImGui::EndChild();

        //End of additon

        ImGui::BeginChild("potInfo", ImVec2(0, 0), ImGuiChildFlags_Borders);
        ImGui::Text("Buy-ins      %s", formatCents(s.potCents()).c_str());
        Cents cashOuts = 0;
        for (const auto& p : s.players()) if (p.cashOutCents) cashOuts += *p.cashOutCents;
        ImGui::Text("Cash-outs    %s", formatCents(cashOuts).c_str());
        ImGui::Text("Unaccounted  %s", formatCents(s.potCents() - cashOuts).c_str());
        ImGui::BeginDisabled();
        ImGui::EndDisabled();
        ImGui::TextDisabled("Enabled when unaccounted = $0.00 (REQ-16).");

        ImGui::Spacing();
        ImGui::TextWrapped("24/7 confidential national hotline for gambling 1-800-697-3738."); //Ethics to get help

        ImGui::EndChild();
    }

}  // namespace pokertab
