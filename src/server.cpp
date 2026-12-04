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
    state.notice.clear();
    advanceComputers();
}

string renderRosterCards() {
    ostringstream out;
    for (int t = 0; t < NUM_TEAMS; ++t) {
        out << "<section class='team-card'><div class='team-head'><h3>"
            << htmlEscape(state.teams[t].name) << "</h3><small>"
            << state.teams[t].players_drafted << "/" << ROSTER_SIZE << "</small></div><ol class='roster'>";
        for (int slot = 0; slot < ROSTER_SIZE; ++slot) {
            int p = state.teams[t].player_index[slot];
            out << "<li><span class='slot'>" << htmlEscape(slot_name(slot)) << "</span>";
            if (p < 0) out << "<span class='muted'>—</span>";
            else out << "<span>" << htmlEscape(state.players[p].name) << " <small>" << state.players[p].pos1 << "/" << state.players[p].pos2 << "</small></span><b>" << fixed << setprecision(1) << state.players[p].projection << "</b>";
            out << "</li>";
        }
        out << "</ol><div class='total'>Projected total <b>" << fixed << setprecision(1) << total_projection(state.teams[t], state.players) << "</b></div></section>";
    }
    return out.str();
}

string renderDraftBoard() {
    ostringstream out;
    out << "<section class='panel'><div class='section-title'><h2>Draft</h2><span class='pill'>" << state.picksMade << " / " << NUM_TEAMS * ROSTER_SIZE << " picks</span></div>";
    if (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
        int team = currentTeamIndex();
        out << "<div class='next-pick'><strong>Round " << state.picksMade / NUM_TEAMS + 1 << " · " << htmlEscape(state.teams[team].name) << "</strong>";
        if (state.human[team] && hasLegalPick(team)) {
            out << "<form method='post' action='/pick'><label for='player_id'>Player</label><select id='player_id' name='player_id' required>";
            for (int i = 0; i < state.playerCount; ++i) {
                Player& p = state.players[i];
                if (!p.drafted && position_limit_ok(state.teams[team], p) && find_roster_slot(state.teams[team], p) != -1)
                    out << "<option value='" << i << "'>" << htmlEscape(p.name) << " · " << p.pos1 << "/" << p.pos2 << " · " << fixed << setprecision(1) << p.projection << " projected</option>";
            }
            out << "</select><button class='button' type='submit'>Draft player</button></form>";
        } else if (state.human[team]) out << "<p class='muted'>No legal picks are available for this team.</p>";
        else out << "<p class='muted'>Computer picks will run automatically.</p>";
        out << "</div>";
    } else out << "<div class='next-pick'><strong>Draft complete</strong></div>";
    out << "<details><summary>Draft order</summary><ol class='order'>";
    for (int i = 0; i < NUM_TEAMS; ++i) out << "<li>" << htmlEscape(state.teams[state.order[i]].name) << (state.human[state.order[i]] ? " <small>human</small>" : "") << "</li>";
    out << "</ol></details><details><summary>Recent picks</summary><ol class='history'>";
    size_t begin = state.history.size() > 12 ? state.history.size() - 12 : 0;
    for (size_t i = begin; i < state.history.size(); ++i) out << "<li><span>R" << state.history[i].round << "</span>" << htmlEscape(state.history[i].team) << " drafted " << htmlEscape(state.history[i].player) << "</li>";
    out << "</ol></details></section>";
    return out.str();
}

string renderPlayers() {
    ostringstream out;
    out << "<section><div class='table-wrap'><table><thead><tr><th>Player</th><th>Pos</th><th>PTS</th><th>REB</th><th>AST</th><th>Projection</th><th>Status</th></tr></thead><tbody>";
    for (int i = 0; i < state.playerCount; ++i) {
        Player& p = state.players[i];
        if (p.drafted) continue;
        bool legal = false;
        if (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
            int team = currentTeamIndex();
            legal = state.human[team] && position_limit_ok(state.teams[team], p) && find_roster_slot(state.teams[team], p) != -1;
        }
        out << "<tr><td>" << htmlEscape(p.name) << "</td><td>" << p.pos1 << "/" << p.pos2 << "</td><td>" << fixed << setprecision(1) << p.points << "</td><td>" << p.rebounds << "</td><td>" << p.assists << "</td><td>" << p.projection << "</td><td><span class='tag " << (legal ? "available" : "muted-tag") << "'>" << (legal ? "Eligible" : "Ineligible") << "</span></td></tr>";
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
    out << "<section class='panel'><div class='section-title'><h2>Game scores</h2></div><p class='muted'>Scoring: PTS + 1.2 × REB + 1.5 × AST + 3 × STL + 3 × BLK − TO.</p><div class='score-grid'>";
    for (int t = 0; t < NUM_TEAMS; ++t) out << "<div class='score-card'><span>" << htmlEscape(state.teams[t].name) << "</span><strong>" << fixed << setprecision(1) << state.teamScores[t] << "</strong></div>";
    out << "</div><details><summary>Player box scores</summary><div class='table-wrap'><table><thead><tr><th>Team</th><th>Player</th><th>PTS</th><th>REB</th><th>AST</th><th>STL</th><th>BLK</th><th>TO</th><th>Fantasy</th></tr></thead><tbody>";
    for (const auto& row : state.simulation) out << "<tr><td>" << htmlEscape(row.team) << "</td><td>" << htmlEscape(row.player) << "</td><td>" << row.points << "</td><td>" << row.rebounds << "</td><td>" << row.assists << "</td><td>" << row.steals << "</td><td>" << row.blocks << "</td><td>" << row.turnovers << "</td><td>" << fixed << setprecision(1) << row.score << "</td></tr>";
    out << "</tbody></table></div></details></section>";
    return out.str();
}

string page() {
    ostringstream out;
    out << R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Fantasy Draft Room</title><style>
* { box-sizing: border-box; }
body { margin: 0; color: #202222; background: #fff; font: 16px/1.45 -apple-system, BlinkMacSystemFont, Arial, sans-serif; }
main { max-width: 1180px; margin: auto; padding: 32px clamp(16px,4vw,48px) 64px; }
h1 { margin: 0 0 32px; padding-bottom: 16px; border-bottom: 2px solid; font-size: clamp(26px,4vw,38px); letter-spacing: -.04em; }
h2, h3 { margin: 0; line-height: 1.25; }
h2 { font-size: 21px; } h3 { font-size: 16px; }
form, section { min-width: 0; }
.setup { max-width: 420px; }
label { display: block; font-weight: 600; margin: 0 0 5px; }
input, select, button { border-radius: 0; font: inherit; color: inherit; }
input, select { width: 100%; padding: 9px 12px; background-color: white; border: 1px solid #8c9090; }
select { appearance: none; padding-right: 32px; background-image: linear-gradient(45deg,transparent 50%,#222 50%),linear-gradient(135deg,#222 50%,transparent 50%); background-position: calc(100% - 17px) 50%,calc(100% - 12px) 50%; background-size: 5px 5px; background-repeat: no-repeat; }
button { appearance: none; padding: 9px 17px; border: 1px solid #202222; background: #202222; color: #fff; cursor: pointer; }
button:hover { background: #424545; } .secondary { color: #202222; background: white; } .secondary:hover { background: #eee; }
:focus-visible { outline: 2px solid #1463a5; outline-offset: 2px; }
.setup details { margin: 18px 0; } .field { margin-top: 12px; }
summary { cursor: pointer; padding: 8px 0; }
.section-title, .team-head, .total { display: flex; justify-content: space-between; gap: 12px; align-items: baseline; }
.pill, small, .muted { color: #606464; }
.panel { margin-bottom: 28px; } .section-title { margin-bottom: 12px; }
.next-pick strong { display: block; margin-bottom: 12px; }
.next-pick form { display: grid; grid-template-columns: minmax(0,1fr) auto; gap: 6px 10px; margin: 12px 0; }
.next-pick label { grid-column: 1 / -1; }
.team-grid, .score-grid { display: grid; grid-template-columns: repeat(2,minmax(0,1fr)); gap: 24px; }
.team-head, .total, .score-card { border-top: 1px solid #777; padding: 8px 0; }
.roster { list-style: none; padding: 0; margin: 0; }
.roster li { display: grid; grid-template-columns: 48px 1fr auto; gap: 8px; }
.roster li, th, td { padding: 6px 2px; border-bottom: 1px solid #ddd; font-size: 14px; }
.table-wrap { overflow-x: auto; } table { width: 100%; border-collapse: collapse; }
th, td { text-align: right; padding: 7px 8px; white-space: nowrap; } th:first-child, td:first-child { text-align: left; }
table, .roster, .total { font-variant-numeric: tabular-nums; }
.history span { margin-right: 8px; } .note { margin: 0 0 16px; }
.score-card strong { display: block; font-size: 24px; }
@media (max-width: 640px) { .team-grid, .next-pick form { grid-template-columns: 1fr; } main { padding-top: 20px; } }
</style></head><body><main><h1>Fantasy Basketball Draft</h1>)HTML";
    if (!state.notice.empty())
        out << "<p class='note' role='status'>" << htmlEscape(state.notice) << "</p>";
    if (!state.started) {
        out << R"HTML(<form class="setup" method="post" action="/start">
<label for="human_count">Human teams</label>
<select id="human_count" name="human_count">
<option value="1">1 human, 3 computers</option><option value="2">2 humans, 2 computers</option>
<option value="3">3 humans, 1 computer</option><option value="4">4 humans</option></select>
<details><summary>Team names (optional)</summary>)HTML";
        for (int i = 0; i < NUM_TEAMS; ++i) {
            out << "<div class='field'><label for='team_" << i << "'>Team " << i + 1
                << "</label><input id='team_" << i << "' name='team_" << i << "' maxlength='24'></div>";
        }
        out << "</details><button>Start draft</button></form>";
    } else {
        out << renderDraftBoard();
        if (state.picksMade < NUM_TEAMS * ROSTER_SIZE) {
            out << "<details class='panel'><summary>Available players</summary>" << renderPlayers() << "</details>";
        } else {
            out << "<form class='panel' method='post' action='/simulate'><button>"
                << (state.simulationDone ? "Simulate again" : "Simulate game") << "</button></form>"
                << renderSimulation();
        }
        out << "<section class='panel'><h2 class='section-title'>Rosters</h2><div class='team-grid'>"
            << renderRosterCards() << "</div></section>"
            << "<form method='post' action='/reset'><button class='secondary'>New draft</button></form>";
    }
    out << "</main></body></html>";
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
                state.notice = "Drafted " + state.players[player].name + ".";
                advanceComputers();
            }
        }
    } else if (method == "POST" && path == "/simulate") {
        if (state.started && state.picksMade == NUM_TEAMS * ROSTER_SIZE) { simulateLeague(); state.notice.clear(); }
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
