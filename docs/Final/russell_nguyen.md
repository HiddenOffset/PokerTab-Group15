# Russell Nguyen -- Team 1

## What I Built

The part of the feature that I built is the `recordSettleUp()` function found within `core/src/session.cpp`. This part of the feature is the algorithm that determines which losers pay to which winners and how much each loser pays to each winner. There can be multiple losers paying the same winner and multiple winners being paid from the same loser, and there are guards against trying to Settle Up when there are people who are still not cashed out or when the total buy-in amount does not match the total cash-out amount.

## My Code

[Settle-Up tests PR (#128)](https://github.com/HiddenOffset/PokerTab-Group15/pull/128)

[recordSettleUp() implementation PR (#130)](https://github.com/HiddenOffset/PokerTab-Group15/pull/130)

## My Tests

The [tests](../../tests/test_settle_up.cpp) that I created were "Settle Up rejects a session whose buy-ins and cash-outs do not match", which checks the first acceptance criterion: If buy-ins total $200 and cash-outs total $195, the Settle-Up functionality is disabled and a message reads "$5.00 unaccounted for", and "Settle Up has every loser pay exactly what they lost and every winner receive exactly what they won", which checks the second acceptance criterion: For any balanced session, applying every listed payment leaves all nets at $0.00.

Before: ![Before](screenshots/russell_nguyen_test_before.png)

After: ![After](screenshots/russell_nguyen_test_after.png)

## Full Suite

![](screenshots/russell_nguyen_full_suite.png)

## My Risk

The risk I had was Risk 4 in `docs/PR5/risk_register.md`. The trigger did fire and I did escalate the issue, worried that there was not enough time to both communicate what is needed and for the teammates concerned to do their part of the project. However, there has been some progress made in getting some teammates who were areas for concern contributing to the project thorugh their delegated task, so this issue is still being watched carefully as the deadline nears. A new clearly communicated deadline has been set for the end of the day on 12/9/2026, so if the monitored teammates do not contribute by then, then the risk will be escalated again and work will be redistributed as needed.

## AI Disclosure Note

Claude Opus 5.5 assisted me in implementing the tests in `tests/test_settle_up.cpp` and `recordSettleUp()` inside of `core/src/session.cpp`.
