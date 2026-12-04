#include "draft_engine.hpp"
#include <arpa/inet.h>
#include <algorithm>
#include <csignal>
#include <iomanip>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <netinet/in.h>
#include <random>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

using namespace std;

struct PickRecord { int round; string team; string player; };
struct SimRecord { string team; string player; int points; int rebounds; int assists; int steals; int blocks; int turnovers; double score; };
struct AppState {
    Player players[MAX_PLAYERS]{};
    Team teams[NUM_TEAMS]{};
    int order[NUM_TEAMS]{};
    bool human[NUM_TEAMS]{};
    int playerCount = 0;
    int picksMade = 0;
    bool started = false;
    bool simulationDone = false;
    string notice;
    vector<PickRecord> history;
    vector<SimRecord> simulation;
    double teamScores[NUM_TEAMS]{};
};

AppState state;
mt19937 randomEngine(random_device{}());

string htmlEscape(const string& value) {
    string out;
    for (char c : value) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '\"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

string decodeFormValue(const string& value) {
    string out;
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '+') out += ' ';
        else if (value[i] == '%' && i + 2 < value.size()) {
            char hex[3] = {value[i + 1], value[i + 2], 0};
            char* end = nullptr;
            long number = strtol(hex, &end, 16);
            if (end && *end == 0) { out += static_cast<char>(number); i += 2; }
            else out += value[i];
        } else out += value[i];
    }
    return out;
}

map<string, string> parseForm(const string& body) {
    map<string, string> values;
    size_t start = 0;
    while (start <= body.size()) {
        size_t end = body.find('&', start);
        string field = body.substr(start, end == string::npos ? string::npos : end - start);
        size_t equals = field.find('=');
        string key = decodeFormValue(field.substr(0, equals));
        string value = equals == string::npos ? "" : decodeFormValue(field.substr(equals + 1));
        if (!key.empty()) values[key] = value;
        if (end == string::npos) break;
        start = end + 1;
    }
    return values;
}

string cleanTeamName(string name, int index) {
    string clean;
    for (unsigned char c : name) if (isprint(c) && clean.size() < 24) clean += static_cast<char>(c);
    while (!clean.empty() && isspace(static_cast<unsigned char>(clean.back()))) clean.pop_back();
    size_t first = clean.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "Team " + to_string(index + 1);
    clean = clean.substr(first);
    return clean;
}

// Alternate the order on every round to preserve the snake draft.
int currentTeamIndex() {
    int round = state.picksMade / NUM_TEAMS;
    int place = state.picksMade % NUM_TEAMS;
    return state.order[(round % 2 == 0) ? place : NUM_TEAMS - 1 - place];
}

bool hasLegalPick(int teamIndex) {
    for (int i = 0; i < state.playerCount; ++i)
        if (!state.players[i].drafted && position_limit_ok(state.teams[teamIndex], state.players[i]) &&
            find_roster_slot(state.teams[teamIndex], state.players[i]) != -1) return true;
    return false;
}

void recordPick(int teamIndex, int playerIndex) {
    add_player_to_team(state.teams[teamIndex], playerIndex, state.players);
    state.history.push_back({state.picksMade / NUM_TEAMS + 1, state.teams[teamIndex].name, state.players[playerIndex].name});
    ++state.picksMade;
}

// Run automated selections until a human turn or the end of the 52-pick draft.
void advanceComputers() {
    while (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
        int team = currentTeamIndex();
        if (state.human[team]) break;
        int choice = computer_pick(state.teams[team], state.players, state.playerCount);
        if (choice < 0) {
            for (int i = 0; i < state.playerCount; ++i) {
                if (!state.players[i].drafted && find_roster_slot(state.teams[team], state.players[i]) != -1) { choice = i; break; }
            }
        }
        if (choice < 0) { state.notice = "No legal picks remain. Reset the draft to try again."; return; }
        recordPick(team, choice);
    }
}

void startDraft(const map<string, string>& form) {
    state = AppState{};
    int humanCount = 1;
    auto count = form.find("human_count");
    if (count != form.end()) humanCount = atoi(count->second.c_str());
    if (humanCount < 1 || humanCount > NUM_TEAMS) humanCount = 1;
    load_players(state.players, state.playerCount);
    selection_sort_by_projection(state.players, state.playerCount);
    make_teams(state.teams);
    for (int i = 0; i < humanCount; ++i) {
        auto name = form.find("team_" + to_string(i));
        state.teams[i].name = cleanTeamName(name == form.end() ? "" : name->second, i);
        state.human[i] = true;
    }
    randomize_draft_order(state.order);
    state.started = true;
    state.notice = "Draft started. Computer teams pick automatically.";
    advanceComputers();
}

string renderRosterCards() {
    ostringstream out;
    for (int t = 0; t < NUM_TEAMS; ++t) {
        out << "<section class='team-card'><div class='team-head'><div><p class='eyebrow'>" << (state.human[t] ? "YOUR TEAM" : "COMPUTER")
            << "</p><h3>" << htmlEscape(state.teams[t].name) << "</h3></div><strong>" << state.teams[t].players_drafted << "/" << ROSTER_SIZE << "</strong></div><ol class='roster'>";
        for (int slot = 0; slot < ROSTER_SIZE; ++slot) {
            int p = state.teams[t].player_index[slot];
            out << "<li><span class='slot'>" << htmlEscape(slot_name(slot)) << "</span>";
            if (p < 0) out << "<span class='muted'>Open roster spot</span>";
            else out << "<span>" << htmlEscape(state.players[p].name) << " <small>" << state.players[p].pos1 << "/" << state.players[p].pos2 << "</small></span><b>" << fixed << setprecision(1) << state.players[p].projection << "</b>";
            out << "</li>";
        }
        out << "</ol><div class='total'>Projected total <b>" << fixed << setprecision(1) << total_projection(state.teams[t], state.players) << "</b></div></section>";
    }
    return out.str();
}

string renderDraftBoard() {
    ostringstream out;
    out << "<section class='panel'><div class='section-title'><div><p class='eyebrow'>LIVE DRAFT</p><h2>Pick tracker</h2></div><span class='pill'>" << state.picksMade << " / " << NUM_TEAMS * ROSTER_SIZE << " picks</span></div>";
    if (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
        int team = currentTeamIndex();
        out << "<div class='next-pick'><span>On the clock</span><strong>Round " << state.picksMade / NUM_TEAMS + 1 << " · " << htmlEscape(state.teams[team].name) << "</strong>";
        if (state.human[team] && hasLegalPick(team)) {
            out << "<form method='post' action='/pick'><label for='player_id'>Choose an available player</label><select id='player_id' name='player_id' required>";
            for (int i = 0; i < state.playerCount; ++i) {
                Player& p = state.players[i];
                if (!p.drafted && position_limit_ok(state.teams[team], p) && find_roster_slot(state.teams[team], p) != -1)
                    out << "<option value='" << i << "'>" << htmlEscape(p.name) << " · " << p.pos1 << "/" << p.pos2 << " · " << fixed << setprecision(1) << p.projection << " projected</option>";
            }
            out << "</select><button class='button' type='submit'>Draft player</button></form>";
        } else if (state.human[team]) out << "<p class='muted'>No legal picks are available for this team.</p>";
        else out << "<p class='muted'>Computer picks will run automatically.</p>";
        out << "</div>";
    } else out << "<div class='next-pick'><span>Draft complete</span><strong>All 52 players have been drafted.</strong><p class='muted'>Review projected rosters below or simulate a game.</p></div>";
    out << "<details><summary>Draft order</summary><ol class='order'>";
    for (int i = 0; i < NUM_TEAMS; ++i) out << "<li>" << htmlEscape(state.teams[state.order[i]].name) << (state.human[state.order[i]] ? " <small>human</small>" : "") << "</li>";
    out << "</ol></details><details><summary>Recent picks (" << state.history.size() << ")</summary><ol class='history'>";
    size_t begin = state.history.size() > 12 ? state.history.size() - 12 : 0;
    for (size_t i = begin; i < state.history.size(); ++i) out << "<li><span>R" << state.history[i].round << "</span>" << htmlEscape(state.history[i].team) << " drafted " << htmlEscape(state.history[i].player) << "</li>";
    out << "</ol></details></section>";
    return out.str();
}

string renderPlayers() {
    ostringstream out;
    out << "<section class='panel'><div class='section-title'><div><p class='eyebrow'>PLAYER POOL</p><h2>Available players</h2></div><span class='muted'>Sorted by projection</span></div><div class='table-wrap'><table><thead><tr><th>Player</th><th>Pos</th><th>PTS</th><th>REB</th><th>AST</th><th>Projection</th><th>Status</th></tr></thead><tbody>";
    for (int i = 0; i < state.playerCount; ++i) {
        Player& p = state.players[i];
        if (p.drafted) continue;
        bool legal = false;
        if (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
            int team = currentTeamIndex();
            legal = state.human[team] && position_limit_ok(state.teams[team], p) && find_roster_slot(state.teams[team], p) != -1;
        }
        out << "<tr><td>" << htmlEscape(p.name) << "</td><td>" << p.pos1 << "/" << p.pos2 << "</td><td>" << fixed << setprecision(1) << p.points << "</td><td>" << p.rebounds << "</td><td>" << p.assists << "</td><td>" << p.projection << "</td><td><span class='tag " << (legal ? "available" : "muted-tag") << "'>" << (legal ? "Pickable" : "Available") << "</span></td></tr>";
    }
    out << "</tbody></table></div></section>";
    return out.str();
}

void simulateLeague() {
    state.simulation.clear();
    fill(begin(state.teamScores), end(state.teamScores), 0.0);
    uniform_int_distribution<int> pointsExtra(0, 15), reboundsExtra(0, 6), assistsExtra(0, 5), smallStat(0, 3), turnoversExtra(0, 5);
    for (int t = 0; t < NUM_TEAMS; ++t) {
        for (int slot = 0; slot < ROSTER_SIZE; ++slot) {
            int index = state.teams[t].player_index[slot];
            if (index < 0) continue;
            Player& p = state.players[index];
            SimRecord row;
            row.team = state.teams[t].name; row.player = p.name;
            row.points = static_cast<int>(p.points * .7) + pointsExtra(randomEngine);
            row.rebounds = static_cast<int>(p.rebounds * .6) + reboundsExtra(randomEngine);
            row.assists = static_cast<int>(p.assists * .5) + assistsExtra(randomEngine);
            row.steals = smallStat(randomEngine); row.blocks = smallStat(randomEngine); row.turnovers = turnoversExtra(randomEngine);
            row.score = calculate_fantasy_points(row.points, row.rebounds, row.assists, row.steals, row.blocks, row.turnovers);
            state.teamScores[t] += row.score;
            state.simulation.push_back(row);
        }
    }
    state.simulationDone = true;
}

string renderSimulation() {
    if (!state.simulationDone) return "";
    ostringstream out;
    out << "<section class='panel'><div class='section-title'><div><p class='eyebrow'>SAMPLE GAME</p><h2>Simulated team scores</h2></div><span class='pill'>Randomized box scores</span></div><p class='muted'>Scoring: PTS + 1.2 × REB + 1.5 × AST + 3 × STL + 3 × BLK − TO.</p><div class='score-grid'>";
    for (int t = 0; t < NUM_TEAMS; ++t) out << "<div class='score-card'><span>" << htmlEscape(state.teams[t].name) << "</span><strong>" << fixed << setprecision(1) << state.teamScores[t] << "</strong></div>";
    out << "</div><details><summary>Player box scores</summary><div class='table-wrap'><table><thead><tr><th>Team</th><th>Player</th><th>PTS</th><th>REB</th><th>AST</th><th>STL</th><th>BLK</th><th>TO</th><th>Fantasy</th></tr></thead><tbody>";
    for (const auto& row : state.simulation) out << "<tr><td>" << htmlEscape(row.team) << "</td><td>" << htmlEscape(row.player) << "</td><td>" << row.points << "</td><td>" << row.rebounds << "</td><td>" << row.assists << "</td><td>" << row.steals << "</td><td>" << row.blocks << "</td><td>" << row.turnovers << "</td><td>" << fixed << setprecision(1) << row.score << "</td></tr>";
    out << "</tbody></table></div></details></section>";
    return out.str();
}

string page() {
    ostringstream out;
    out << R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Fantasy Draft Room</title><style>
:root{--ink:#14231f;--muted:#65746e;--paper:#f4f6f2;--card:#fff;--green:#1e6b51;--lime:#c7ef69;--line:#e1e8e1;--shadow:0 12px 35px #153c2e12}*{box-sizing:border-box}body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.5 -apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}.top{background:#123c30;color:#fff;padding:26px max(22px,calc((100% - 1180px)/2))}.brand{font-size:13px;letter-spacing:.16em;text-transform:uppercase;color:#c7ef69;font-weight:800}.hero{max-width:1180px;margin:0 auto;padding:50px 22px 38px}.hero-wrap{max-width:1180px;margin:auto}.hero h1{font-size:clamp(34px,5vw,58px);line-height:1.05;letter-spacing:-.04em;max-width:730px;margin:9px 0 15px}.hero p{max-width:700px;color:#d4e2dc;margin:0}.layout{max-width:1180px;margin:0 auto;padding:0 22px 56px}.cols{display:grid;grid-template-columns:1.1fr .9fr;gap:20px}.panel,.team-card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:22px;box-shadow:var(--shadow);margin-bottom:20px}.section-title,.team-head{display:flex;align-items:center;justify-content:space-between;gap:12px}.section-title h2,.team-head h3{margin:0;font-size:22px;letter-spacing:-.02em}.eyebrow{font-size:11px;letter-spacing:.13em;text-transform:uppercase;color:var(--green);font-weight:800;margin:0 0 4px}.pill,.tag{display:inline-block;border-radius:999px;background:#edf6e5;color:#315c38;padding:5px 10px;font-size:12px;font-weight:700}.muted{color:var(--muted)}.setup-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}.field label,.next-pick label{display:block;font-size:13px;font-weight:700;margin:0 0 6px}.field input,.field select,.next-pick select{width:100%;border:1px solid #cad6ce;border-radius:10px;padding:12px;background:#fff;color:var(--ink);font:inherit}.button{display:inline-block;border:0;border-radius:10px;background:var(--green);color:#fff;padding:12px 18px;font:inherit;font-weight:800;cursor:pointer;margin-top:12px}.button:hover{background:#174f3d}.button.secondary{background:#e9efeb;color:#244236}.note{padding:12px 14px;background:#f0f7e6;border-radius:10px;margin:12px 0}.next-pick{margin:18px 0;padding:17px;background:#f3f7ef;border:1px solid var(--line);border-radius:14px}.next-pick>span{display:block;color:var(--muted);font-size:12px;text-transform:uppercase;letter-spacing:.1em}.next-pick>strong{display:block;font-size:22px;margin:3px 0 12px}.next-pick form{display:grid;grid-template-columns:1fr auto;align-items:end;gap:12px}.next-pick form .button{margin:0}.team-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}.team-card{margin:0;padding:18px}.team-head{margin-bottom:12px}.team-head strong{font-size:13px;color:var(--green)}.roster{list-style:none;margin:0;padding:0}.roster li{display:grid;grid-template-columns:48px 1fr auto;gap:8px;padding:8px 0;border-top:1px solid var(--line);font-size:13px}.slot{font-weight:800;color:var(--green)}.roster small{color:var(--muted);margin-left:3px}.total{display:flex;justify-content:space-between;border-top:2px solid var(--line);padding-top:10px;margin-top:6px}.table-wrap{overflow:auto;margin-top:12px}table{width:100%;border-collapse:collapse;min-width:650px;font-size:13px}th,td{text-align:left;padding:10px 9px;border-bottom:1px solid var(--line)}th{font-size:11px;text-transform:uppercase;letter-spacing:.08em;color:var(--muted)}.muted-tag{background:#f0f2f1;color:#75817b}.order,.history{margin-bottom:0}.order li,.history li{padding:5px 0}.history span{display:inline-block;background:#edf6e5;color:#315c38;border-radius:6px;padding:1px 6px;margin-right:8px;font-size:12px}.history li{font-size:13px}details{border-top:1px solid var(--line);padding:13px 0 2px}summary{font-weight:750;cursor:pointer}.score-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:16px 0}.score-card{background:#f3f7ef;padding:14px;border-radius:12px}.score-card span,.score-card strong{display:block}.score-card span{font-size:12px;color:var(--muted)}.score-card strong{font-size:24px;color:var(--green)}.footer{color:var(--muted);font-size:12px;text-align:center;padding:8px 0 30px}@media(max-width:780px){.cols{grid-template-columns:1fr}.team-grid{grid-template-columns:1fr}.score-grid{grid-template-columns:repeat(2,1fr)}}@media(max-width:520px){.setup-grid{grid-template-columns:1fr}.next-pick form{grid-template-columns:1fr}.section-title{align-items:flex-start;flex-direction:column}.hero{padding-top:36px}}
</style></head><body><header class="top"><div class="brand">Courtside · Fantasy Basketball</div></header><section class="hero"><div class="hero-wrap"><p class="eyebrow" style="color:#c7ef69">Build your lineup</p><h1>Fantasy Draft Room</h1><p>Run a 4-team snake draft, make your picks, and compare projected rosters. Computer teams fill their picks automatically.</p></div></section><main class="layout">)HTML";
    if (!state.notice.empty()) out << "<div class='note'>" << htmlEscape(state.notice) << "</div>";
    if (!state.started) {
        out << "<section class='panel'><div class='section-title'><div><p class='eyebrow'>NEW LEAGUE</p><h2>Set up your draft</h2></div><span class='pill'>4 teams · 13 players each</span></div><p class='muted'>Choose how many people are playing. Give the first human team or teams a name; blank names become Team 1, Team 2, and so on.</p><form method='post' action='/start'><div class='setup-grid'><div class='field'><label for='human_count'>Number of human players</label><select id='human_count' name='human_count'><option value='1'>1 human + 3 computers</option><option value='2'>2 humans + 2 computers</option><option value='3'>3 humans + 1 computer</option><option value='4'>4 human teams</option></select></div>";
        for (int i = 0; i < NUM_TEAMS; ++i) out << "<div class='field'><label for='team_" << i << "'>" << (i == 0 ? "First human team" : "Human team " + to_string(i + 1)) << " name</label><input id='team_" << i << "' name='team_" << i << "' maxlength='24' placeholder='" << (i == 0 ? "My Team" : "Optional") << "'></div>";
        out << "</div><button class='button' type='submit'>Start draft</button></form></section><section class='panel'><p class='eyebrow'>HOW IT WORKS</p><h2>One pick at a time</h2><p class='muted'>Choose an eligible player when your team is on the clock. Computer teams draft by projection. The roster follows PG, SG, SF, PF, C, G, F, three UTIL, and three BENCH slots.</p></section>";
    } else {
        out << "<div class='cols'><div>" << renderDraftBoard() << "<section class='panel'><div class='section-title'><div><p class='eyebrow'>LEAGUE ROSTERS</p><h2>Projected lineup</h2></div><span class='muted'>Projection formula from the source project</span></div><div class='team-grid'>" << renderRosterCards() << "</div></section></div><div>" << renderPlayers();
        if (state.picksMade == NUM_TEAMS * ROSTER_SIZE) {
            out << "<section class='panel'><p class='eyebrow'>NEXT STEP</p><h2>Play a sample game</h2><p class='muted'>Generate randomized player stat lines and compare the four team scores.</p><form method='post' action='/simulate'><button class='button' type='submit'>" << (state.simulationDone ? "Simulate another game" : "Simulate game") << "</button></form></section>" << renderSimulation();
        }
        out << "</div></div><form method='post' action='/reset'><button class='button secondary' type='submit'>Start a new draft</button></form>";
    }
    out << "<p class='footer'>Runs only on this Mac at 127.0.0.1 · C++ server · No JavaScript</p></main></body></html>";
    return out.str();
}

string readRequest(int client) {
    string request;
    char buffer[4096];
    size_t expected = 0;
    while (request.size() < 65536) {
        ssize_t received = recv(client, buffer, sizeof(buffer), 0);
        if (received <= 0) break;
        request.append(buffer, static_cast<size_t>(received));
        size_t split = request.find("\r\n\r\n");
        if (split != string::npos) {
            string headers = request.substr(0, split);
            size_t at = headers.find("Content-Length:");
            if (at != string::npos) expected = static_cast<size_t>(strtoul(headers.c_str() + at + 15, nullptr, 10));
            if (request.size() >= split + 4 + expected) break;
        }
    }
    return request;
}

void sendResponse(int client, const string& body) {
    string response = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: " + to_string(body.size()) + "\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n" + body;
    size_t sent = 0;
    while (sent < response.size()) {
        ssize_t count = send(client, response.data() + sent, response.size() - sent, 0);
        if (count <= 0) break;
        sent += static_cast<size_t>(count);
    }
}

// The listener is bound to loopback in main, so browser requests stay on this Mac.
void handleClient(int client) {
    string raw = readRequest(client);
    size_t firstEnd = raw.find("\r\n");
    size_t split = raw.find("\r\n\r\n");
    if (firstEnd == string::npos || split == string::npos) { sendResponse(client, page()); return; }
    istringstream line(raw.substr(0, firstEnd));
    string method, path, version;
    line >> method >> path >> version;
    string body = raw.substr(split + 4);
    map<string, string> form = parseForm(body);
    if (method == "POST" && path == "/start") startDraft(form);
    else if (method == "POST" && path == "/pick") {
        if (!state.started || state.picksMade >= NUM_TEAMS * ROSTER_SIZE) state.notice = "Start a draft before choosing a player.";
        else {
            int team = currentTeamIndex();
            int player = form.count("player_id") ? atoi(form["player_id"].c_str()) : -1;
            if (!state.human[team]) state.notice = "It is not a human team's turn yet.";
            else if (player < 0 || player >= state.playerCount || state.players[player].drafted ||
                     !position_limit_ok(state.teams[team], state.players[player]) || find_roster_slot(state.teams[team], state.players[player]) < 0)
                state.notice = "That player is no longer an eligible pick. Please choose again.";
            else {
                recordPick(team, player);
                state.notice = state.picksMade == NUM_TEAMS * ROSTER_SIZE ? "Draft complete. Review the four rosters below." : "Pick saved. Computer teams have drafted through their next turn.";
                advanceComputers();
            }
        }
    } else if (method == "POST" && path == "/simulate") {
        if (state.started && state.picksMade == NUM_TEAMS * ROSTER_SIZE) { simulateLeague(); state.notice = "Sample game simulated."; }
        else state.notice = "Finish the draft before simulating a game.";
    } else if (method == "POST" && path == "/reset") state = AppState{};
    sendResponse(client, page());
}

int main(int argc, char* argv[]) {
    int port = argc > 1 ? atoi(argv[1]) : 8080;
    if (port < 1024 || port > 65535) { cerr << "Choose a port between 1024 and 65535.\n"; return 1; }
    signal(SIGPIPE, SIG_IGN);
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { cerr << "Could not create the local server socket.\n"; return 1; }
    int reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(port));
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
    if (::bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 || listen(server, 10) < 0) {
        cerr << "Could not open 127.0.0.1:" << port << ". Try another port, for example ./run.sh 8081.\n";
        close(server); return 1;
    }
    cout << "Fantasy Draft Room is ready at http://127.0.0.1:" << port << "\nPress Control-C to stop.\n";
    while (true) {
        int client = accept(server, nullptr, nullptr);
        if (client < 0) continue;
        handleClient(client);
        close(client);
    }
}
