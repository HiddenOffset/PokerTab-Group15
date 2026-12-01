# PR5 Team Report

Group 1: Eric, Mason, Russell, Seyar

## Feature Scope

**As a bookkeeper responsible for keeping track of the players' finances in the poker match, I want an easy and accurate way to have the losers pay their losses to the winners, so that no players in the session end up feeling ripped off.**

Acceptance Criterion 1: If buy-ins total $200 and cash-outs total $195, the Settle-Up functionality is disabled and a message reads "$5.00 unaccounted for".

Acceptance Criterion 2: For any balanced session, applying every listed payment leaves all nets at $0.00.

Acceptance Criterion 3: After the Settle-Up feature is used, the session goes into a "read-only" mode where no new players, buy-ins, cash-outs, or removals can happen.

In Scope:

Out of Scope:

## Top Risks

[COMPLETE AFTER risk_register.md]

## Change Control

[In 3 to 5 sentences, explain how your team handles a change request: written down, priced in days, decided by the team, register updated. Make one GitHub Issue per piece of the feature, each with an owner, all in Todo. Save the board screenshot as board.png.]

## Board Snapshot

## Build Plan

Eric: How Settle-Up is saved within the JSON files

Mason: How Settle-Up is displayed within the GUI

Russell: How Settle-Up calculates and distributes payments

Seyar: How Settle-Up disables the functionality of other features
