# Design and rubric notes

## Goal

Run a small fantasy basketball draft in a browser while keeping the application logic in C++. The uploaded source supplies 52 player projections, four teams, 13 roster slots per team, position eligibility, snake order, and a sample scoring formula.

## Structure

- draft_engine.hpp defines Player and Team records, fixed-size arrays, and function declarations.
- draft_engine.cpp contains the player data and draft calculations adapted from the uploaded source.
- server.cpp handles a local browser session, validates form submissions, renders HTML/CSS, and simulates a game.
- run.sh invokes the system C++ compiler and starts the server.

The server binds to 127.0.0.1. Each browser action submits an ordinary HTML form; the server processes it and returns a fresh page. No JavaScript runs in the browser.

## Rubric mapping

- Decision statements: validate form values and legal picks; route human and computer turns differently.
- Loops: process requests, advance computer picks, fill rosters, filter players, and render tables.
- Input/output: read browser form values in C++; return status, rosters, projections, and box scores as HTML.
- Functions and modularity: separate player setup, draft rules, request parsing, validation, page rendering, and simulation.
- Arrays: fixed-size arrays hold up to 60 players, four teams, 13 roster slots per team, and the draft order.
- Files: persistent save files are not needed for one-session play. Draft state stays in memory; local save/load is a possible extension.
- C++ share: server, draft rules, validation, simulation, and page generation are C++. The browser receives HTML/CSS markup emitted by C++, with no JavaScript.
- Comments: add comments where they explain the snake turn, validation, and local-only server boundary; straightforward render helpers use descriptive names.

## Draft flow

1. Name one or more human teams.
2. Shuffle the four-team order.
3. Traverse forward, then backward on alternating rounds.
4. Computer teams choose the highest-projection eligible player. Human teams choose from eligible undrafted players.
5. After 52 picks, show projected rosters and allow a simulated game.

Projection: points + 1.2 × rebounds + 1.5 × assists + 3 × steals + 3 × blocks − turnovers. The sample game uses this scoring formula with randomized player stats.

## Suggested 5–10 minute presentation

- 0:00–0:45 — Introduce the group and project goal.
- 0:45–2:15 — Demonstrate a human pick, computer picks, and the snake order.
- 2:15–5:30 — Explain Player/Team data, position checks, computer selection, and page rendering.
- 5:30–7:00 — Simulate a game and explain the scoring formula.
- 7:00–8:30 — Discuss a challenge and a possible enhancement.
- Leave time for questions. Ensure every group member speaks, the screen is readable, HDMI works, and signed notes follow the teacher's instructions.

## Limits

One draft is held in memory and clears when the server restarts. One shared session is intended at a time. Player projections and league size are fixed in this version.


## Ohlone CS-102 walkthrough

Start with one pick. The browser sends the selected player's number. The draft engine uses that number as an array index, checks the team's slots, and records the pick. The next page shows the changed roster.

| Concept | Example to trace |
|---|---|
| Arithmetic in a function | In `calculate_fantasy_points`, 10 points, 5 rebounds, 2 assists, 1 steal, 0 blocks and 2 turnovers give 10 + 6 + 3 + 3 − 2 = **20 fantasy points**. |
| Nested loops | For projections 12, 18, 15, `selection_sort_by_projection` first moves 18 to index 0, then moves 15 to index 1. The computer can scan this sorted array from the front. |
| Decisions and array indexes | `find_roster_slot` skips occupied slots. With PG open, a PG/SG player fits slot 0. The returned index identifies exactly which roster entry to update. |
| Structs and references | `Player` groups one player's data. Passing `Team&` to `add_player_to_team` updates the stored team so the next turn sees its new roster. |
| Vectors | Each pick appends a record to `history`. A team has a fixed array of 13 slots, while the history vector grows from zero to one entry per pick. |
| Integer division and remainder | With order A, B, C, D, picks 4 and 5 both belong to D. For pick 5, four picks have been made. Division by 4 gives round index 1, and the remainder 0 becomes slot 3 in the reversed order. |

Canvas lists programming assignments for chapters 4–6 and a chapter 7 linked-list program. Earlier exercises included merging sorted vectors and finding a maximum by traversing pointers. A linked list is useful when nodes need to be inserted or removed. Here a roster slot has a fixed index throughout the draft, so an array is a natural fit.

The browser layer adds HTTP, operating-system sockets and HTML/CSS. These are project extensions. For a class walkthrough, start in `draft_engine.cpp` and follow one pick before opening `server.cpp`.

One rule needs review. If the computer finds no fully eligible player, its fallback checks for an open slot but skips the position-limit check. Issue #10 tracks that difference.
