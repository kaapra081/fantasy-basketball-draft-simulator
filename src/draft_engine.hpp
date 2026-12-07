#pragma once
#include <string>

const int MAX_PLAYERS = 60;
const int NUM_TEAMS = 4;
const int ROSTER_SIZE = 13;

struct Player {
    std::string name;
    std::string pos1;
    std::string pos2;
    double points;
    double rebounds;
    double assists;
    double steals;
    double blocks;
    double turnovers;
    double projection;
    bool drafted;
};

struct Team {
    std::string name;
    int player_index[ROSTER_SIZE];
    std::string roster_slot[ROSTER_SIZE];
    int players_drafted;
    int pg_count;
    int sg_count;
    int sf_count;
    int pf_count;
    int c_count;
};

void load_players(Player players[], int& number_of_players);
void set_player(Player players[], int index, std::string name, std::string pos1, std::string pos2,
                double points, double rebounds, double assists, double steals,
                double blocks, double turnovers);
void make_teams(Team teams[]);
void randomize_draft_order(int order[]);
void show_draft_order(Team teams[], int order[], bool human_teams[]);
void show_available_players(Player players[], int number_of_players);
void selection_sort_by_projection(Player players[], int number_of_players);
void swap_players(Player& first, Player& second);
int find_roster_slot(Team team, Player player);
bool position_limit_ok(Team team, Player player);
void add_player_to_team(Team& team, int player_number, Player players[]);
int computer_pick(Team team, Player players[], int number_of_players);
int get_user_pick(Team team, Player players[], int number_of_players);
void show_roster_progress(Team team, Player players[]);
void run_snake_draft(Team teams[], int order[], bool human_teams[], Player players[], int number_of_players);
void show_final_roster(Team team, Player players[]);
double total_projection(Team team, Player players[]);
double calculate_fantasy_points(int points, int rebounds, int assists, int steals, int blocks, int turnovers);
void simulate_game(Team team, Player players[]);
std::string slot_name(int slot);
