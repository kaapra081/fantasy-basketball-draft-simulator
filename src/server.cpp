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

