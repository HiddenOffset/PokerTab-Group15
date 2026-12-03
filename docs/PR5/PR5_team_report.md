# PR5 Team Report

Group 1: Eric, Mason, Russell, Seyar

## Feature Scope

**As a bookkeeper responsible for keeping track of the players' finances in the poker match, I want an easy and accurate way to have the losers pay their losses to the winners, so that no players in the session end up feeling ripped off.**

Acceptance Criterion 1: If buy-ins total $200 and cash-outs total $195, the Settle-Up functionality is disabled and a message reads "$5.00 unaccounted for".

Acceptance Criterion 2: For any balanced session, applying every listed payment leaves all nets at $0.00.

Acceptance Criterion 3: After the Settle-Up feature is used, the session goes into a "read-only" mode where no new players, buy-ins, cash-outs, or removals can happen.

In Scope: Changing how the sessions are saved, changing the dashboard to accomodate for the Settle-Up buttons, creating a way for the program to display which players pay out which other players, disabling the functionality of other features once Settle-Up has been used.

Out of Scope: Fixing Cash-Out, fixing bugs unrelated to the Settle-Up feature, improving session features that are utilized by Settle-Up.

## Top Risks

The top risks of the project come with how dependent on other features the Settle-Up feature is, making sure it disables every other feature (buy-in, cash-out, removing players, adding players, itself) only after it is utilized the first time, and the inclusion of Settle-Up in the GUI could displace the other buttons and make those displaced buttons unusable. 

The reason why Settle-Up being dependent on other functions is a top risk is because any changes to any other functions could trigger a rewrite for the whole Settle-Up feature, wasting a lot of time and resetting progress back to zero. 

The reason why ensuring Settle-Up disabling features at the wrong time is a top risk is because Settle-Up is intended to be a final feature, ending sessions as it tells who pays out who. If Settle-Up bugs and disables the functionality of a session before it is triggered, it leads to the entire application being useless for the problem it is supposed to solve as no one can interact with it to do anything meaningful.

The reason that Settle-Up potentially displacing elements already on the GUI is a top risk is because these elements may get moved into an inconvenient place, discouraging users to use the program that is purported to help solve a problem they have, not make another big issue. This will also take time from the team to ensure that the GUI is restructured into a more user-friendly way, wasting more time that could go into making the Settle-Up feature itself more user-friendly on its functionality.

## Change Control

Our team will handle a change request by coming to the team with a plan on what needs to be changed, which peoples' features and responsibilities the change affects, and what risks may occur if this change request gets approved. They need a solid explanation on why this needs to change when they present their plan, along with majority approval from the regularly contributing team members. Once the team approves this change, the risks of the change are all owned by the person who put forward the change request and it is their job to either ensure the tasks of the change request are successfully delegated or done by them if no one else has the bandwidth to do so.

## Board Snapshot

![](board.png)

## Build Plan

Eric: How Settle-Up is saved within the JSON files

Mason: How Settle-Up is displayed within the GUI

Russell: How Settle-Up calculates and distributes payments

Seyar: How Settle-Up disables the functionality of other features
