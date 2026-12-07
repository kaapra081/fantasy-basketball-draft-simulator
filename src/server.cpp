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

