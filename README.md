# ICPC-2026-Online-Challenge-2-powered-by-Huawei

# Multi-Agent Collaboration Routing

A C++17 heuristic solver for the **Multi-Agent Collaboration Routing** optimization problem (openJiuwen LLM agent platform).

## Problem

Given `N ≤ 500` agents, choose an execution order (a permutation) that maximizes

```
Points = 100 · (Q + G) / U · exp(−Cost / B) · exp(−0.002 · E)
```

where

- `Q` is the sum of capability scores (constant),
- `G` is the sum of collaboration gains `S[π_k][π_{k+1}]` over consecutive agents,
- `E` is the sum of error-propagation risks `R[π_k][π_{k+1}]` over consecutive agents,
- `Cost` is the total token cost, where each agent pays for the original request plus all earlier outputs,
- `U = Q + 100(N − 1)`.

The order must also satisfy precedence constraints (`u → v`), per-agent position intervals `[l_i, r_i]`, and the budget `Cost ≤ B`. Any invalid order scores 0.

## Approach

1. **Window tightening.** Position intervals are propagated along the precedence DAG (`l_v ≥ l_u + 1`, `r_u ≤ r_v − 1`). After this, any order that respects the tightened intervals also respects the precedence constraints, which keeps the feasibility checks simple.
2. **Feasible greedy starts.** Several orders are built forward and backward. Each step picks the best candidate for the chosen key (cost ratio `O/p_in` or collaboration gain) that still leaves the rest schedulable. The schedulability check is an EDF (earliest deadline first) test on the tightened windows.
3. **Simulated annealing** on the exact log-objective `ln(Q+G) − Cost/B − 0.002·E`:
   - Main move: swap two adjacent blocks. This relocates a segment without reversing it, which suits the directed `S` and `R` matrices.
   - Secondary move: swap two non-adjacent agents.
   - Block-swap proposals are guided by per-agent candidate lists (the best successors by gain and risk).
   - The change in `G`, `E` and `Cost` is computed in `O(1)` using prefix sums. The window and precedence checks run only for moves that pass the acceptance test.
   - Going over budget is allowed during the search with a penalty that grows over the run. Only orders with `Cost ≤ B` are recorded as the best answer.

## Build and run

```bash
g++ -O2 -std=c++17 solution.cpp -o solution
./solution < input.txt > output.txt
```

The input and output formats are those of the problem statement. The output is `N` agent indices, one execution order.

To check an output, compile the problem's official scorer and run `./local_scorer INSTANCE OUTPUT`.

## Tuning

The search parameters are macros at the top of `solution.cpp`. Override them at compile time if needed:

| Macro | Default | Meaning |
|-------|---------|---------|
| `ENDT` | `4.65` | Wall-clock seconds at which the search stops (limit is 5 s) |
| `TSV`  | `40.0` | Start temperature, in units of one gain point |
| `TEV`  | `0.1`  | End temperature, in units of one gain point |
| `L0V`  | `1.0`  | Initial over-budget penalty weight |
| `L1V`  | `300.0`| Final over-budget penalty weight |

Example:

```bash
g++ -O2 -std=c++17 -DENDT=4.0 -DTSV=40.0 -DTEV=0.1 -DL0V=1.0 -DL1V=300.0 solution.cpp -o solution
```

Lower `ENDT` if the judge machine is slower than expected.

## Results

On the 25-test preliminary set, an earlier version of this solver scored a total of about 881.8 points (an average of about 35 per test). The current version differs only in a slightly longer time limit. In my own tests, running the search for 25 s instead of about 4.5 s gained only 2–4%, so the search is close to converged.

## Notes

- Single file, standard library only, no external dependencies.
- Input is read with a custom buffered parser, because the two `N × N` matrices can hold up to 500,000 real numbers.
- The search is randomized with a fixed seed (`12345`), but the stopping point depends on wall-clock time, so results can vary slightly between runs and machines.
