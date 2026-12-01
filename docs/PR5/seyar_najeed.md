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

### Risk 1

- **Response word:** Mitigate
- **Mitigation:** Use different amounts for each player when testing Settle Up.
- **Monitoring:** Check for any payments shown on the dashboard that do not add up correctly.
- **Management:** Find where the values are being passed incorrectly and fix that part of the code.
- **Status:** Open
- **Owner:** Seyar Najeed

### Risk 2

- **Response word:** Mitigate
- **Mitigation:** Go over the functions with Russell before I start working on my part.
- **Monitoring:** Keep track of any changes Russell makes to the functions I am using.
- **Management:** Update my code based on the changes made in session.cpp and make sure both parts still work.
- **Status:** Open
- **Owner:** Seyar Najeed

