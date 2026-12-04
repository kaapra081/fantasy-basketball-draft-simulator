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

