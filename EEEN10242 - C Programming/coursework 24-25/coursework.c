// -----------------------------------------------------------------------------
// Program: Maze Solver
// Description: This program simulates Theseus navigating a 12x12 maze. It uses
//              a left-turn strategy to find the exit and calculates the optimal
//              number of steps. The results, including Theseus' starting
//              position, total steps, and optimal steps, are output in JSON format.
// Author: @koukaku01
// Date: April 15, 2025
// Version: 1.3.0
// -----------------------------------------------------------------------------

#include <stdio.h>
#include <string.h>

// Constants
#define NUMROWS 12                                  // Number of rows in the maze
#define NUMCOLS 12                                  // Number of columns in the maze
#define MAX_CELLS (NUMROWS * NUMCOLS)               // Total number of cells in the maze
#define MAX_STEPS (3 * MAX_CELLS)                   // Maximum steps Theseus can take
#define MAX_ENTRIES ((NUMROWS - 1) * (NUMCOLS - 1)) // Maximum size of node and match lists

// Struct Definitions
typedef enum
{
    EAST = 1,  // Facing East
    SOUTH = 2, // Facing South
    WEST = 3,  // Facing West
    NORTH = 4  // Facing North
} Direction;
typedef struct
{
    int row, col; // Row and Column index of the position
} Position;

typedef Position Junction;        // Alias for maze junctions (nodes)
typedef Position HistoryPosition; // Alias for positions in Theseus' history path
typedef struct
{
    int first_index, last_index; // First and Last occurrence index in the path
} NodeMatch;

// Function Prototypes
static void find_char_position(const char map[NUMROWS][NUMCOLS], char ch, Position *current_position);
static void turn(int *direction, int is_left);
static void move_forward(int *direction, Position *current_position);
static char get_char(const char map[NUMROWS][NUMCOLS], Position *current_position, int *direction, int is_front);
static void get_nodes(const char map[NUMROWS][NUMCOLS], Junction *junction_positions);
static int count_positions(Position list[MAX_ENTRIES]);
static void remove_enclosed_matches(NodeMatch node_matches[MAX_ENTRIES]);
static void print_json_output(Position start, int steps, int optimal_steps, const int directions[MAX_STEPS]);

int main(void)
{
    // Variables
    char map[NUMROWS][NUMCOLS] = {0};         // Maze map
    int direction = SOUTH;                    // Initial facing direction (South)
    Position theseus_start;                   // Starting position of Theseus
    Position current_position;                // Current position of Theseus
    int directions_sequence[MAX_STEPS] = {0}; // Sequence of directions taken

    Junction junction_positions[MAX_ENTRIES] = {0};       // List of junctions (nodes) in the maze
    HistoryPosition history_positions[MAX_ENTRIES] = {0}; // History of Theseus' path
    NodeMatch node_matches[MAX_ENTRIES] = {0};            // List of matched nodes

    // Load the maze map from a file
    FILE *p_file = fopen("maze.txt", "r");

    // Error handling for file opening
    if (p_file == NULL)
    {
        printf("Error!");
        return 1;
    }

    char *p_map = &map[0][0];
    char ch;
    int ch_count = 1, row_count = 1;
    int t_count = 0, m_count = 0;
    while ((ch = fgetc(p_file)) != EOF)
    {
        // Check for newline at the 24th position
        if (ch_count == 24)
        {
            if (ch != '\n') // For rows 1 to 11, the 24th position must be a newline
            {
                fclose(p_file);
                printf("Error!"); // Expected newline at the 24th position
                return 1;
            }

            if (row_count == 12) // there should be no characters at the last end of line
            {
                fclose(p_file);
                printf("Error!");
                return 1;
            }

            ch_count = 1; // Reset for next row
            row_count++;
            continue;
        }

        // Validate spaces at even-numbered positions
        if (ch_count % 2 == 0) // Even positions (2, 4, ..., 22)
        {
            if (ch != ' ')
            {
                fclose(p_file);
                printf("Error!"); // Expected space at an even position
                return 1;
            }
        }
        else // Validate characters at odd-numbered positions
        {
            // Check for valid characters
            if (ch != 'P' && ch != 'T' && ch != 'M' && ch != 'W' && ch != 'D')
            {
                fclose(p_file);
                printf("Error1!"); // Invalid character
                return 1;
            }

            // Increment counts for 'T' and 'M'
            if (ch == 'T')
                t_count++;
            if (ch == 'M')
                m_count++;

            *p_map++ = ch; // Store the character in the map
        }
        ch_count++;
    }
    fclose(p_file);

    // Validate counts of 'T' and 'M'
    if (t_count != 1 || m_count != 1)
    {
        printf("Error!");
        return 1;
    }

    p_file = NULL;
    p_map = NULL;

    // Find Theseus' starting location ('T') in the maze
    /*
    (const char (*)[NUMCOLS])map: This casts map to a pointer to an array of NUMCOLS const char elements.
    It matches the function's parameter type (const char map[NUMROWS][NUMCOLS]).
    */
    // Call find_char_position with an explicit cast to const
    find_char_position((const char (*)[NUMCOLS])map, 'T', &theseus_start);
    current_position = theseus_start;

    // Record the starting location in the history path
    int steps = 0; // Step counter
    history_positions[steps++] = current_position;

    // Navigate the maze using a left-turn strategy
    while (1)
    {
        // Call get_char with an explicit cast to const
        char front = get_char((const char (*)[NUMCOLS])map, &current_position, &direction, 1);
        if (front == 'P') // Path ahead
        {
            move_forward(&direction, &current_position);

            // Record the new location in the history path
            history_positions[steps] = current_position;
            // Record the direction taken
            directions_sequence[steps++] = direction;
            turn(&direction, 1); // Turn Left
        }
        else if (front == 'W' || front == 'M') // Wall or Minotaur ahead
        {
            turn(&direction, 0); // Turn right
        }
        else // Exit ('D') found
        {
            move_forward(&direction, &current_position);
            directions_sequence[steps++] = direction;
            steps--;
            break;
        }
    }

    /*
     * Since the requirement does not require the directions for the shortest path,
     * only the number of optimal steps is needed. Therefore, the A* pathfinding
     * method will not be implemented.
     *
     * Assumptions and limiting conditions simplify the problem significantly.
     */

    // Identify nodes (junctions) in the maze
    // Call get_nodes with an explicit cast to const
    get_nodes((const char (*)[NUMCOLS])map, &junction_positions[0]);

    // Match nodes with the history path
    for (int n = 0, node_matches_index = 0; n < count_positions(junction_positions); n++)
    {
        int first_found = 0;
        for (int i = 0; i < count_positions(history_positions); i++)
        {
            if ((history_positions[i].row == junction_positions[n].row) && (history_positions[i].col == junction_positions[n].col))
            {
                if (!first_found)
                {
                    node_matches[node_matches_index].first_index = i;
                    first_found = 1;
                }
                node_matches[node_matches_index].last_index = i;
            }
        }
        node_matches_index++;
    }

    // Remove inner enclosed indexes from the match list
    remove_enclosed_matches(node_matches);

    // Calculate the optimal number of steps
    int optimal_steps = steps;
    for (int i = 0; i < MAX_ENTRIES; i++)
    {
        if (node_matches[i].first_index != 0 || node_matches[i].last_index != 0) // Skip cleared entries
        {
            optimal_steps -= (node_matches[i].last_index - node_matches[i].first_index);
        }
    }

    // Output the results in JSON format
    print_json_output(theseus_start, steps, optimal_steps, directions_sequence);

    return 0;
}

// Function Definitions

// Finds the location of a specific character in the maze
static void find_char_position(const char map[NUMROWS][NUMCOLS], char ch, Position *current_position)
{
    for (int i = 0, found = 0; i < NUMROWS && !found; i++)
    {
        for (int j = 0; j < NUMCOLS; j++)
        {
            if (map[i][j] == ch)
            {
                *current_position = (Position){i, j};
                found = 1;
                break;
            }
        }
    }
}

// Turn left (counterclockwise)
static void turn(int *direction, int is_left)
{
    *direction = (*direction + (is_left ? 2 : 0)) % 4 + 1; // -2 + 4 = +2 to avoid negative number
}

// Moves Theseus one step forward in the current facing direction
static void move_forward(int *direction, Position *current_position)
{
    // using an array to represent direction deltas.
    static const int d_row[] = {0, 0, 1, 0, -1}; // 0, EAST, SOUTH, WEST, NORTH
    static const int d_col[] = {0, 1, 0, -1, 0};
    current_position->row += d_row[*direction];
    current_position->col += d_col[*direction];
}

// Gets the character of position at the front or current position depends on is_front flag
static char get_char(const char map[NUMROWS][NUMCOLS], Position *current_position, int *direction, int is_front)
{
    Position target = *current_position;
    if (is_front)
    {
        // using an array to represent direction deltas.
        static const int d_row[] = {0, 0, 1, 0, -1}; // 0, EAST, SOUTH, WEST, NORTH
        static const int d_col[] = {0, 1, 0, -1, 0};
        target.row += d_row[*direction];
        target.col += d_col[*direction];
    }
    return map[target.row][target.col];
}

// store the location of 3 way junctions (nodes) into an array
static void get_nodes(const char map[NUMROWS][NUMCOLS], Junction *junction_positions)
{
    int node_index = 0;

    // from assumption, the edge is all wall and one Gate
    // so only find form the inner 11x11 map
    for (int i = 1; i < NUMROWS - 1; i++)
    {
        for (int j = 1; j < NUMCOLS - 1; j++)
        {
            int num_nodes = 0;
            Position temp_position = {i, j};

            char current_ch = get_char(map, &temp_position, NULL, 0);
            if (current_ch == 'P' || current_ch == 'T')
            {
                for (int temp_direction = 1; temp_direction < 5; temp_direction++)
                {
                    char front_ch = get_char(map, &temp_position, &temp_direction, 1);
                    if (front_ch == 'P' || front_ch == 'T' || front_ch == 'D')
                    {
                        num_nodes++;
                    }
                }
            }

            if (num_nodes == 3)
            {
                junction_positions[node_index++] = temp_position;
            }
        }
    }
}

// Function to calculate the size of a Node array
static int count_positions(Position list[MAX_ENTRIES])
{
    int size = 0;
    while (size < MAX_ENTRIES && !(list[size].row == 0 && list[size].col == 0))
    {
        size++;
    }
    return size;
}

static void remove_enclosed_matches(NodeMatch node_matches[MAX_ENTRIES])
{
    for (int i = 0; i < MAX_ENTRIES; i++)
    {
        // Skip uninitialized or same entries
        if ((node_matches[i].first_index == 0 && node_matches[i].last_index == 0) ||
            node_matches[i].first_index == node_matches[i].last_index)
        {
            continue;
        }

        for (int j = i + 1; j < MAX_ENTRIES; j++) // Start from i + 1 to avoid redundant checks
        {
            // Skip the same entry or uninitialized entries
            if ((node_matches[j].first_index == 0 && node_matches[j].last_index == 0))
            {
                continue;
            }

            // Check if node_matches[j] is enclosed within node_matches[i]
            if (node_matches[j].first_index >= node_matches[i].first_index &&
                node_matches[j].last_index <= node_matches[i].last_index)
            {
                // Clear the inner enclosed range
                node_matches[j] = (NodeMatch){0, 0};
            }
        }
    }
}

static void print_json_output(Position start, int steps, int optimal_steps, const int directions[MAX_STEPS])
{
    printf("{\"theseus_start\": [%d, %d],\n", start.row, start.col);
    printf(" \"left_steps\": %d,\n", steps);
    printf(" \"directions\": \"");
    for (int i = 0; i < steps + 1; i++)
    {
        printf("%c", " ESWN"[directions[i]]); //  string-indexing
        // Add a comma between directions except the last one
        if ((i < (steps)) && i != 0)
            printf(", ");
    }
    printf("\",\n \"optimal_steps\": %d}\n", optimal_steps);
}