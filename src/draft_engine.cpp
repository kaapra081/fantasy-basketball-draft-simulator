#include "draft_engine.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace std;

void load_players(Player players[], int& n)
{

    
    n = 52;
    set_player(players, 0, "Luka Doncic", "PG", "SG", 33.5, 7.7, 8.3, 1.6, 0.5, 4.0);
    set_player(players, 1, "Shai Gilgeous-Alexander", "PG", "SG", 31.1, 4.3, 6.6, 1.4, 0.8, 2.2);
    set_player(players, 2, "Nikola Jokic", "C", "PF", 27.7, 12.9, 10.7, 1.4, 0.8, 3.7);
    set_player(players, 3, "Victor Wembanyama", "C", "PF", 25.0, 11.5, 3.1, 1.0, 3.1, 2.4);
    set_player(players, 4, "Giannis Antetokounmpo", "PF", "C", 28.5, 12.9, 5.1, 0.9, 1.2, 3.2);
    set_player(players, 5, "Anthony Edwards", "SG", "SF", 28.8, 5.8, 4.8, 1.3, 0.6, 3.2);
    set_player(players, 6, "Jayson Tatum", "SF", "PF", 26.7, 6.9, 6.7, 0.9, 0.7, 3.3);
    set_player(players, 7, "Cade Cunningham", "PG", "SG", 24.2, 5.1, 8.3, 1.3, 0.9, 3.3);
    set_player(players, 8, "Karl-Anthony Towns", "C", "PF", 24.5, 11.9, 3.1, 0.8, 0.7, 2.7);
    set_player(players, 9, "Trae Young", "PG", "SG", 24.0, 3.2, 8.8, 1.2, 0.2, 4.0);
    set_player(players, 10, "Donovan Mitchell", "SG", "PG", 27.9, 4.5, 5.7, 1.5, 0.3, 2.8);
    set_player(players, 11, "Kevin Durant", "SF", "PF", 26.0, 5.5, 4.8, 0.8, 0.9, 3.2);
    set_player(players, 12, "LeBron James", "SF", "PF", 24.4, 7.2, 7.2, 1.1, 0.6, 3.4);
    set_player(players, 13, "Stephen Curry", "PG", "SG", 25.3, 4.4, 6.0, 1.1, 0.4, 2.9);
    set_player(players, 14, "Jalen Brunson", "PG", "SG", 26.0, 3.3, 6.8, 0.8, 0.1, 2.4);
    set_player(players, 15, "Tyrese Maxey", "PG", "SG", 28.3, 3.7, 6.1, 1.0, 0.4, 2.8);
    set_player(players, 16, "Domantas Sabonis", "C", "PF", 20.4, 13.2, 6.4, 0.8, 0.5, 3.1);
    set_player(players, 17, "Devin Booker", "SG", "PG", 26.1, 3.9, 6.0, 0.8, 0.3, 3.1);
    set_player(players, 18, "Jalen Johnson", "PF", "SF", 21.0, 10.3, 7.9, 1.6, 0.8, 3.1);
    set_player(players, 19, "Scottie Barnes", "SF", "PF", 27.5, 6.6, 5.2, 1.7, 1.2, 3.0);
    set_player(players, 20, "Jamal Murray", "PG", "SG", 25.4, 4.6, 5.2, 1.3, 0.9, 2.4);
    set_player(players, 21, "Bam Adebayo", "C", "PF", 20.1, 10.0, 4.4, 1.1, 0.8, 2.5);
    set_player(players, 22, "Chet Holmgren", "C", "PF", 18.5, 8.9, 2.2, 0.8, 2.3, 1.7);
    set_player(players, 23, "Evan Mobley", "PF", "C", 18.6, 9.3, 3.3, 0.9, 1.6, 1.9);
    set_player(players, 24, "Alperen Sengun", "C", "PF", 20.4, 9.1, 6.2, 1.1, 0.8, 2.9);
    set_player(players, 25, "James Harden", "PG", "SG", 22.0, 5.8, 8.0, 1.4, 0.6, 3.5);
    set_player(players, 26, "Tyrese Haliburton", "PG", "SG", 19.0, 3.9, 9.2, 1.5, 0.6, 2.1);
    set_player(players, 27, "Paolo Banchero", "PF", "SF", 25.0, 7.8, 4.8, 0.9, 0.6, 2.7);
    set_player(players, 28, "Franz Wagner", "SF", "PF", 24.6, 7.1, 4.4, 1.1, 0.4, 2.5);
    set_player(players, 29, "Jaylen Brown", "SG", "SF", 28.7, 6.1, 4.7, 1.2, 0.5, 2.9);
    set_player(players, 30, "Kawhi Leonard", "SF", "PF", 27.9, 5.6, 3.8, 1.7, 0.7, 1.9);
    set_player(players, 31, "Pascal Siakam", "PF", "SF", 24.0, 7.2, 4.1, 0.9, 0.5, 2.0);
    set_player(players, 32, "Deni Avdija", "SF", "PF", 24.2, 7.5, 6.7, 1.0, 0.6, 2.6);
    set_player(players, 33, "Zion Williamson", "PF", "C", 24.6, 7.2, 5.3, 1.1, 0.6, 3.0);
    set_player(players, 34, "LaMelo Ball", "PG", "SG", 25.2, 5.5, 7.4, 1.4, 0.3, 3.9);
    set_player(players, 35, "De'Aaron Fox", "PG", "SG", 23.0, 4.6, 6.1, 1.5, 0.4, 2.5);
    set_player(players, 36, "Kyrie Irving", "PG", "SG", 24.7, 4.6, 5.1, 1.3, 0.4, 2.1);
    set_player(players, 37, "Joel Embiid", "C", "PF", 27.0, 8.2, 4.5, 0.9, 1.4, 3.3);
    set_player(players, 38, "Rudy Gobert", "C", "PF", 12.0, 11.5, 1.8, 0.7, 1.7, 1.6);
    set_player(players, 39, "Josh Giddey", "PG", "SG", 17.0, 7.4, 9.2, 1.0, 0.6, 3.2);
    set_player(players, 40, "Brandon Ingram", "SF", "PF", 22.0, 5.5, 5.2, 0.8, 0.4, 2.6);
    set_player(players, 41, "Jaren Jackson Jr.", "PF", "C", 22.0, 5.7, 2.3, 1.1, 1.8, 2.1);
    set_player(players, 42, "Lauri Markkanen", "PF", "SF", 20.0, 7.2, 2.2, 0.8, 0.5, 1.8);
    set_player(players, 43, "Mikal Bridges", "SF", "SG", 19.0, 4.5, 3.6, 1.1, 0.5, 1.6);
    set_player(players, 44, "Jarrett Allen", "C", "PF", 14.0, 9.7, 2.5, 0.8, 1.2, 1.6);
    set_player(players, 45, "Jalen Williams", "SF", "SG", 21.0, 5.6, 5.1, 1.6, 0.7, 2.2);
    set_player(players, 46, "Derrick White", "SG", "PG", 16.0, 4.2, 4.5, 1.0, 1.1, 1.4);
    set_player(players, 47, "Ausar Thompson", "SF", "SG", 13.0, 8.0, 3.5, 1.7, 0.9, 1.7);
    set_player(players, 48, "Jrue Holiday", "PG", "SG", 12.0, 4.4, 5.1, 1.1, 0.5, 1.8);
    set_player(players, 49, "OG Anunoby", "SF", "PF", 18.0, 4.8, 2.2, 1.4, 0.7, 1.5);
    set_player(players, 50, "Myles Turner", "C", "PF", 15.0, 6.5, 1.6, 0.7, 1.9, 1.4);
    set_player(players, 51, "Amen Thompson", "PG", "SF", 15.0, 8.0, 5.0, 1.3, 0.8, 2.1);
}



void set_player(Player players[], int index, string name, string pos1, string pos2,
                double points, double rebounds, double assists, double steals,
                double blocks, double turnovers)
{
    players[index].name = name;
    players[index].pos1 = pos1;
    players[index].pos2 = pos2;
    players[index].points = points;
    players[index].rebounds = rebounds;
    players[index].assists = assists;
    players[index].steals = steals;
    players[index].blocks = blocks;
    players[index].turnovers = turnovers;
    players[index].projection = points + rebounds * 1.2 + assists * 1.5 +
                                steals * 3 + blocks * 3 - turnovers;
    players[index].drafted = false;
}

void make_teams(Team teams[])
{

    for (int i = 0; i < NUM_TEAMS; i++)
    {
        if (i == 0) teams[i].name = "Computer Team 1";
        if (i == 1) teams[i].name = "Computer Team 2";
        if (i == 2) teams[i].name = "Computer Team 3";
        if (i == 3) teams[i].name = "Computer Team 4";
        teams[i].players_drafted = 0;
        teams[i].pg_count = teams[i].sg_count = teams[i].sf_count = 0;
        teams[i].pf_count = teams[i].c_count = 0;
        for (int j = 0; j < ROSTER_SIZE; j++)
        {
            teams[i].player_index[j] = -1;
            teams[i].roster_slot[j] = "";
        }
    }
}

void randomize_draft_order(int order[])
{


    
    for (int i = 0; i < NUM_TEAMS; i++) order[i] = i;
    for (int i = 0; i < NUM_TEAMS; i++)
    {
        int other = rand() % NUM_TEAMS;
        int temp = order[i];
        order[i] = order[other];
        order[other] = temp;
    }
}

void show_draft_order(Team teams[], int order[], bool human_teams[])
{
    cout << "\nDraft order (13 rounds, snake format):\n";
    for (int i = 0; i < NUM_TEAMS; i++)
    {
        cout << i + 1 << ". " << teams[order[i]].name;
        if (human_teams[order[i]]) cout << "  <-- Human player";
        cout << "\n";
    }
    cout << "\nRoster slots: PG, SG, SF, PF, C, G, F, UTIL, UTIL, UTIL, BENCH, BENCH, BENCH\n";
}

void selection_sort_by_projection(Player players[], int n)
{

    
    for (int i = 0; i < n - 1; i++)
    {
        int largest = i;
        for (int j = i + 1; j < n; j++)
            if (players[j].projection > players[largest].projection)
                largest = j;
        swap_players(players[i], players[largest]);
    }
}

void swap_players(Player& first, Player& second)
{
    Player temp = first;
    first = second;
    second = temp;
}

void show_available_players(Player players[], int n)
{
    cout << "\nAvailable players (enter the number at the left):\n";
    cout << left << setw(4) << "#" << setw(18) << "Name" << setw(9) << "Position"
         << setw(9) << "Pts" << setw(9) << "Reb" << setw(9) << "Ast" << "Projection\n";
    for (int i = 0; i < n; i++)
        if (!players[i].drafted)
            cout << left << setw(4) << i + 1 << setw(18) << players[i].name
                 << setw(9) << players[i].pos1 + "/" + players[i].pos2
                 << setw(9) << fixed << setprecision(1) << players[i].points
                 << setw(9) << players[i].rebounds << setw(9) << players[i].assists
                 << fixed << setprecision(1) << players[i].projection << "\n";
}



int find_roster_slot(Team team, Player player)
{

    
    string slots[ROSTER_SIZE] = {"PG", "SG", "SF", "PF", "C", "G", "F", "UTIL", "UTIL", "UTIL", "BENCH", "BENCH", "BENCH"};
    for (int i = 0; i < ROSTER_SIZE; i++)
    {
        if (team.player_index[i] != -1) continue;
        if (slots[i] == player.pos1 || slots[i] == player.pos2) return i;
        if (slots[i] == "G" && (player.pos1 == "PG" || player.pos1 == "SG" || player.pos2 == "PG" || player.pos2 == "SG")) return i;
        if (slots[i] == "F" && (player.pos1 == "SF" || player.pos1 == "PF" || player.pos2 == "SF" || player.pos2 == "PF")) return i;
        if (slots[i] == "UTIL" || slots[i] == "BENCH") return i;
    }
    return -1;
}

bool position_limit_ok(Team team, Player player)
{

    
    if (player.pos1 == "PG" && team.pg_count < 3) return true;
    if (player.pos1 == "SG" && team.sg_count < 3) return true;
    if (player.pos1 == "SF" && team.sf_count < 3) return true;
    if (player.pos1 == "PF" && team.pf_count < 3) return true;
    if (player.pos1 == "C" && team.c_count < 3) return true;
    if (player.pos2 == "PG" && team.pg_count < 3) return true;
    if (player.pos2 == "SG" && team.sg_count < 3) return true;
    if (player.pos2 == "SF" && team.sf_count < 3) return true;
    if (player.pos2 == "PF" && team.pf_count < 3) return true;
    if (player.pos2 == "C" && team.c_count < 3) return true;
    return false;
}

void add_player_to_team(Team& team, int player_number, Player players[])
{

    
    int slot = find_roster_slot(team, players[player_number]);
    team.player_index[slot] = player_number;
    team.roster_slot[slot] = slot_name(slot);
    team.players_drafted++;
    players[player_number].drafted = true;

    if (players[player_number].pos1 == "PG") team.pg_count++;
    if (players[player_number].pos1 == "SG") team.sg_count++;
    if (players[player_number].pos1 == "SF") team.sf_count++;
    if (players[player_number].pos1 == "PF") team.pf_count++;
    if (players[player_number].pos1 == "C") team.c_count++;
}

int computer_pick(Team team, Player players[], int n)
{
    for (int i = 0; i < n; i++)
        if (!players[i].drafted && position_limit_ok(team, players[i]) && find_roster_slot(team, players[i]) != -1)
            return i;
    return -1;
}

int get_user_pick(Team team, Player players[], int n)
{
    if (computer_pick(team, players, n) < 0) return -1;
    int choice;
    while (true)
    {
        show_available_players(players, n);
        cout << "\nChoose a player number: ";
        if (!(cin >> choice)) {
            if (cin.eof()) return -1;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        if (choice <= 0 || choice > n) continue;
        choice--;
        if (choice < 0 || choice >= n) cout << "That number is not in the player list.\n";
        else if (players[choice].drafted) cout << "That player was already drafted.\n";
        else if (!position_limit_ok(team, players[choice])) cout << "You already have three players at this player's positions.\n";
        else if (find_roster_slot(team, players[choice]) == -1) cout << "That player cannot fit an open roster slot.\n";
        else return choice;
    }
}

void show_roster_progress(Team team, Player players[])
{
    cout << "\n" << team.name << " roster so far:\n";
    for (int i = 0; i < ROSTER_SIZE; i++)
    {
        cout << slot_name(i) << ": ";
        if (team.player_index[i] == -1) cout << "open";
        else cout << players[team.player_index[i]].name;
        cout << "\n";
    }
}

void run_snake_draft(Team teams[], int order[], bool human_teams[], Player players[], int n)
{

    
    for (int round = 0; round < ROSTER_SIZE; round++)
    {
        cout << "\nRound " << round + 1 << "\n";
        for (int turn = 0; turn < NUM_TEAMS; turn++)
        {
            int place;
            if (round % 2 == 0)
                place = turn;
            else
                place = NUM_TEAMS - 1 - turn;
            int team_number = order[place];
            int choice;
            if (human_teams[team_number])
            {
                cout << "\nHuman turn: " << teams[team_number].name << "\n";
                choice = get_user_pick(teams[team_number], players, n);
            }
            else choice = computer_pick(teams[team_number], players, n);

            if (choice != -1)
            {
                add_player_to_team(teams[team_number], choice, players);
                if (human_teams[team_number])
                {
                    cout << "\nYou drafted " << players[choice].name << " ("
                         << players[choice].pos1 << "/" << players[choice].pos2 << ").\n";
                    show_roster_progress(teams[team_number], players);
                }
                else
                {
                    cout << teams[team_number].name << " drafted " << players[choice].name << " ("
                         << players[choice].pos1 << "/" << players[choice].pos2 << ").\n";
                }
            }
        }
    }
}

double total_projection(Team team, Player players[])
{
    double total = 0;
    for (int i = 0; i < ROSTER_SIZE; i++)
        if (team.player_index[i] != -1) total += players[team.player_index[i]].projection;
    return total;
}

void show_final_roster(Team team, Player players[])
{

    
    cout << "\n" << team.name << " Final Roster\n";
    cout << left << setw(9) << "Slot" << setw(20) << "Player" << setw(10) << "Position" << "Projection\n";
    for (int i = 0; i < ROSTER_SIZE; i++)
    {
        int p = team.player_index[i];
        if (p < 0) continue;
        cout << left << setw(9) << team.roster_slot[i] << setw(20) << players[p].name
             << setw(10) << players[p].pos1 + "/" + players[p].pos2
             << fixed << setprecision(1) << players[p].projection << "\n";
    }
    cout << "Total projected fantasy points: " << fixed << setprecision(1)
         << total_projection(team, players) << "\n";
}

double calculate_fantasy_points(int points, int rebounds, int assists, int steals, int blocks, int turnovers)
{
    
    return points + rebounds * 1.2 + assists * 1.5 + steals * 3 + blocks * 3 - turnovers;
}

void simulate_game(Team team, Player players[])
{


    
    double team_score = 0;
    cout << "\nGame Simulation\n";
    cout << "Scoring: PTS + 1.2*REB + 1.5*AST + 3*STL + 3*BLK - TO\n\n";
    for (int i = 0; i < ROSTER_SIZE; i++)
    {
        if (team.player_index[i] < 0) continue;
        Player p = players[team.player_index[i]];
        int points = (int)(p.points * 0.7) + rand() % 16;
        int rebounds = (int)(p.rebounds * 0.6) + rand() % 7;
        int assists = (int)(p.assists * 0.5) + rand() % 6;
        int steals = rand() % 4;
        int blocks = rand() % 4;
        int turnovers = rand() % 6;
        double score = calculate_fantasy_points(points, rebounds, assists, steals, blocks, turnovers);
        team_score += score;
        cout << left << setw(20) << p.name << " PTS " << setw(2) << points << " REB " << setw(2) << rebounds
             << " AST " << setw(2) << assists << " STL " << steals << " BLK " << blocks << " TO " << turnovers
             << "  Fantasy: " << fixed << setprecision(1) << score << "\n";
    }
    cout << "\nFinal simulated team score: " << fixed << setprecision(1) << team_score << "\n";
}



string slot_name(int slot)
{
    if (slot == 0) return "PG";
    if (slot == 1) return "SG";
    if (slot == 2) return "SF";
    if (slot == 3) return "PF";
    if (slot == 4) return "C";
    if (slot == 5) return "G";
    if (slot == 6) return "F";
    if (slot < 10) return "UTIL";
    return "BENCH";
}
