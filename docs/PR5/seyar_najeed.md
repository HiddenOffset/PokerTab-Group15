# Seyar Najeed

## Risk 1

Given that my part of the feature involves connecting dashboard.cpp to session.cpp, then there is concern that the information being displayed on the dashboard may not match the actual amount each player owes.

- **Category:** Technical
- **Probability:** 0.4
- **Impact:** 2 Critical
- **Cost in days:** 3 Days
- **Exposure:** 0.4 * 3 = 1.2

## Risk 2

Given that my part of Settle Up depends on the work being done in session.cpp, then there is concern that I may have to redo some of my code if changes are made to the functions I am using.

- **Category:** Project
- **Probability:** 0.5
- **Impact:** 2 Critical
- **Cost in days:** 4 Days
- **Exposure:** 0.5 * 4 = 2.0

## RMMM

Owned Risk: Given that Settle Up is a feature that signal the end of a session with no further actions that should be made at the end of it, there is concern that the disabling functionality that Settle Up should have bugs out and makes the system unusable before the accountant uses the Settle Up feature.
