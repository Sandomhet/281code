#ifndef DEALS_H
#define DEALS_H

// EECS 281 LAB 10: DYNAMIC PROGRAMMING
// Identifier: D7E20F91029D0CB08715A2C54A782E0E8DF829BF

// Your favorite restaurant has a customer loyalty program. It works like this: whenever you buy a
// meal, you can add one holepunch to your punchcard. Once you have 5 punches, you can turn in the
// card for a free meal (and a new, unmarked punchcard).

// For example, if your meals cost [3, 3, 3, 3, 3, 3, 3, 120] then you should earn hole punches
// from the first 5 meals ($15), pay normally for the next two, and then turn in the punchcard
// so that the $120 meal is free! The total cost would be $21 (or with coupons [see below] $19).

// However, you ALSO have a lot of coupons to this restaurant. In fact, you have enough coupons
// that you can apply one to any and every meal! If you apply a coupon, you get a 25% discount
// on that meal. HOWEVER, you don't get to add a holepunch to your card if you use a coupon!

// For example, if your meals cost [2, 2, 2, 2, 1000, 100], then if you use the first 5 meals to
// earn holepunches, you'll need to spend $1008. Then you'll get $100 free. It would be much better
// to just apply the 25% discount to each item, so that you pay a total of $829.

// There are, however, many cases where it makes sense to use a mixture of punchcard discounts and
// discounting coupons. This is where your program comes in!

// You will be given a list of meal prices. For the given meal prices, find the LEAST POSSIBLE
// cost needed to pay for all the meals using the holepunch loyalty program and coupons.

// Notes/Clarifications/Hints:
// * use the "discounted" function below to compute discount
//    (so that you round the same way as the instructor solution).
// * you should always EITHER use a coupon, or apply the punchcard
// * you have an unlimited number of coupons
// * your program should be able to run in linear time.
// * greedy solutions will not work
// * use dynamic programming

#include <iostream>
#include <vector>
#include <functional>
#include <limits>

#include <algorithm>
#include <array>

// This is a type synonym.
using cost = long long;

// How much you pay for a discounted (25% off) meal.
cost discounted(cost full_price) {
    return full_price * 3 / 4;
}

// dp[s] = cheapest cost so far that leaves s punches on the card (0..5).
// Only the previous meal's row is needed, so this is O(n) time, O(1) space.
cost best_price(const std::vector<cost>& prices) {
    const cost INF = std::numeric_limits<cost>::max() / 4;
    std::array<cost, 6> dp;
    dp.fill(INF);
    dp[0] = 0;

    for (cost p : prices) {
        std::array<cost, 6> next;
        next.fill(INF);
        for (int s = 0; s <= 5; ++s) {
            next[s] = std::min(next[s], dp[s] + discounted(p));      // coupon: no punch
            if (s < 5)
                next[s + 1] = std::min(next[s + 1], dp[s] + p);      // pay full, add a punch
            else
                next[0] = std::min(next[0], dp[s]);                  // full card: free meal
        }
        dp = next;
    }
    // leftover punches are simply unused
    return *std::min_element(dp.begin(), dp.end());
}

#endif
