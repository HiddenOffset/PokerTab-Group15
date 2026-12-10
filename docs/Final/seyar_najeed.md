
# Seyar Najeed -- Team 1

## What I Built

I worked on the part of Settle Up that disables the buttons on the dashboard after a session is finished. The changes I made were in `app/dashboard.cpp` so that users can't add or remove players or make any more buy-ins and cash-outs after settling up.

[Issue #123](https://github.com/HiddenOffset/PokerTab-Group15/issues/123)

## My Code

[Settle Up PR (#135)](https://github.com/HiddenOffset/PokerTab-Group15/pull/135)

## My Tests

Both of my tests were done manually and check the third acceptance criterion: After the Settle-Up feature is used, the session goes into a "read-only" mode where no new players, buy-ins, cash-outs, or removals can happen.

### Test 1 - Adding and removing players

This test was to check if the user could still add or remove players after clicking Settle Up. Both buttons should be disabled.

### Test 2 - Buy-ins and cash-outs

This test was to check if the user could still make changes to buy-ins or cash-outs after clicking Settle Up. These buttons should also be disabled.

Before: ![Before](screenshots/seyar_najeed_test_before.png)

After: ![After](screenshots/seyar_najeed_test_after.png)

## Full Suite

I ran the tests on main and did not get any failures.

![](screenshots/seyar_najeed_full_suite.png)

## My Risk

The risks I had were Risk 1 and Risk 2 in `docs/PR5/risk_register.md`. The trigger for Risk 1 did not go off since I didn't end up having to redo my code because of changes to session.cpp. For Risk 2, I made sure I could still use the buttons normally before clicking Settle Up. Neither risk became an issue and I marked both as closed.

## AI Disclosure Note

I used claude for help with understanding some parts of the code in `app/dashboard.cpp` and to locate where each function is tied together that were confusing to me. 
