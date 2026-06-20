#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_STATES 100
#define MAX_ALPHABET 10
#define MAX_TRANSITIONS 1000
#define MAX_NAME 256
#define MAX_DFA_STATES 100
typedef struct {
    int members[MAX_STATES];
    int size;
} StateSet;

typedef struct {
    int from;
    int to;
    char symbol[10];
} Transition;

typedef struct {
    char states[MAX_STATES][MAX_NAME];
    int state_count;
   
    char alphabet[MAX_ALPHABET][10];
    int alphabet_count;
   
    char transitions[MAX_TRANSITIONS][3][MAX_NAME];
    int transition_count;
   
    char start_state[MAX_NAME];
    char final_states[MAX_STATES][MAX_NAME];
    int final_state_count;
} NFA;

typedef struct {
    char states[MAX_DFA_STATES][MAX_NAME];
    int state_count;
   
    char alphabet[MAX_ALPHABET][10];
    int alphabet_count;
   
    char transitions[MAX_TRANSITIONS][3][MAX_NAME];
    int transition_count;
   
    char start_state[MAX_NAME];
    char final_states[MAX_DFA_STATES][MAX_NAME];
    int final_state_count;
} DFA;

// Global variables to track current state
NFA current_nfa;
DFA current_dfa;
DFA current_minimized_dfa;
bool nfa_loaded = false;
bool dfa_converted = false;
bool dfa_minimized = false;

static int cmp_int(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

void sort_set(StateSet *s) {
    qsort(s->members, s->size, sizeof(int), cmp_int);
}

int find_set(const StateSet *s, const StateSet *all_sets, int num_sets) {
    for (int i = 0; i < num_sets; i++) {
        if (all_sets[i].size == s->size) {
            int eq = 1;
            for (int j = 0; j < s->size; j++) {
                if (all_sets[i].members[j] != s->members[j]) {
                    eq = 0;
                    break;
                }
            }
            if (eq) return i;
        }
    }
    return -1;
}

void epsilon_closure(const NFA *nfa, const StateSet *input_set, StateSet *closure) {
    char visited[MAX_STATES] = {0};
    int stack[MAX_STATES];
    int sp = 0;
    closure->size = 0;

    for (int i = 0; i < input_set->size; i++) {
        int st = input_set->members[i];
        if (!visited[st]) {
            visited[st] = 1;
            stack[sp++] = st;
            closure->members[closure->size++] = st;
        }
    }

    while (sp > 0) {
        int u = stack[--sp];
        for (int t = 0; t < nfa->transition_count; t++) {
            if (strcmp(nfa->transitions[t][0], nfa->states[u]) == 0) {
                const char *sym = nfa->transitions[t][1];
                if (strcmp(sym, "e") == 0 || strcmp(sym, "ε") == 0 || strcmp(sym, "epsilon") == 0) {
                    int v = -1;
                    for (int k = 0; k < nfa->state_count; k++) {
                        if (strcmp(nfa->states[k], nfa->transitions[t][2]) == 0) {
                            v = k;
                            break;
                        }
                    }
                    if (v != -1 && !visited[v]) {
                        visited[v] = 1;
                        stack[sp++] = v;
                        closure->members[closure->size++] = v;
                    }
                }
            }
        }
    }
    sort_set(closure);
}

void move_func(const NFA *nfa, const StateSet *current, const char *symbol, StateSet *moved) {
    moved->size = 0;
    char added[MAX_STATES] = {0};
    for (int i = 0; i < current->size; i++) {
        int u = current->members[i];
        for (int t = 0; t < nfa->transition_count; t++) {
            if (strcmp(nfa->transitions[t][0], nfa->states[u]) == 0 &&
                strcmp(nfa->transitions[t][1], symbol) == 0) {
                int v = -1;
                for (int k = 0; k < nfa->state_count; k++) {
                    if (strcmp(nfa->states[k], nfa->transitions[t][2]) == 0) {
                        v = k;
                        break;
                    }
                }
                if (v != -1 && !added[v]) {
                    added[v] = 1;
                    moved->members[moved->size++] = v;
                }
            }
        }
    }
    sort_set(moved);
}

void trim_whitespace(char *str) {
    char *end;
   
    while (*str == ' ') str++;
   
    end = str + strlen(str) - 1;
    while (end > str && *end == ' ') end--;
    *(end + 1) = '\0';
}

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void read_nfa_from_file(NFA *nfa, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Error: Could not open file %s\n", filename);
        printf("Creating sample %s file...\n", filename);
       
        file = fopen(filename, "w");
        if (file) {
            fprintf(file, "States: q0, q1, q2\n");
            fprintf(file, "Alphabet: 0, 1, e\n");
            fprintf(file, "Start: q0\n");
            fprintf(file, "Final: q2\n");
            fprintf(file, "Transitions:\n");
            fprintf(file, "q0 e q1\n");
            fprintf(file, "q0 0 q0\n");
            fprintf(file, "q1 1 q1\n");
            fprintf(file, "q1 1 q2\n");
            fprintf(file, "q1 0 q2\n");
            fprintf(file, "q2 1 q0\n");
            fclose(file);
            printf("Sample %s created. Please edit and run again or use manual input.\n", filename);
        } else {
            printf("Could not create sample file.\n");
        }
        return;
    }
   
    char line[256];
    nfa->state_count = 0;
    nfa->alphabet_count = 0;
    nfa->transition_count = 0;
    nfa->final_state_count = 0;
   
    int reading_transitions = 0;
   
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = '\0';
        trim_whitespace(line);
       
        if (strlen(line) == 0) continue;
       
        if (strstr(line, "States:")) {
            char *token = strtok(line, ":");
            token = strtok(NULL, ":");
            if (token) {
                char *comma_token = strtok(token, ",");
                while (comma_token) {
                    trim_whitespace(comma_token);
                    if (strlen(comma_token) > 0) {
                        strcpy(nfa->states[nfa->state_count++], comma_token);
                    }
                    comma_token = strtok(NULL, ",");
                }
            }
        }
        else if (strstr(line, "Alphabet:")) {
            char *token = strtok(line, ":");
            token = strtok(NULL, ":");
            if (token) {
                char *comma_token = strtok(token, ",");
                while (comma_token) {
                    trim_whitespace(comma_token);
                    if (strlen(comma_token) > 0) {
                        strcpy(nfa->alphabet[nfa->alphabet_count++], comma_token);
                    }
                    comma_token = strtok(NULL, ",");
                }
            }
        }
        else if (strstr(line, "Start:")) {
            char *token = strtok(line, ":");
            token = strtok(NULL, ":");
            if (token) {
                trim_whitespace(token);
                strcpy(nfa->start_state, token);
            }
        }
        else if (strstr(line, "Final:")) {
            char *token = strtok(line, ":");
            token = strtok(NULL, ":");
            if (token) {
                char *comma_token = strtok(token, ",");
                while (comma_token) {
                    trim_whitespace(comma_token);
                    if (strlen(comma_token) > 0) {
                        strcpy(nfa->final_states[nfa->final_state_count++], comma_token);
                    }
                    comma_token = strtok(NULL, ",");
                }
            }
        }
        else if (strstr(line, "Transitions:")) {
            reading_transitions = 1;
            continue;
        }
        else if (reading_transitions && strlen(line) > 0) {
            char from[MAX_NAME], symbol[10], to_state[MAX_NAME];
            if (sscanf(line, "%s %s %s", from, symbol, to_state) == 3) {
                strcpy(nfa->transitions[nfa->transition_count][0], from);
                strcpy(nfa->transitions[nfa->transition_count][1], symbol);
                strcpy(nfa->transitions[nfa->transition_count][2], to_state);
                nfa->transition_count++;
            }
        }
    }
   
    fclose(file);
    printf("NFA loaded from file successfully!\n");
    nfa_loaded = true;
}

void read_nfa_from_user(NFA *nfa) {
    char line[512];
    nfa->state_count = 0;
    nfa->alphabet_count = 0;
    nfa->transition_count = 0;
    nfa->final_state_count = 0;
   
    printf("Enter states (comma-separated): ");
    fgets(line, sizeof(line), stdin);
    line[strcspn(line, "\n")] = '\0';
    trim_whitespace(line);
    char *tok = strtok(line, ",");
    while (tok) {
        trim_whitespace(tok);
        if (strlen(tok) > 0) {
            strcpy(nfa->states[nfa->state_count++], tok);
        }
        tok = strtok(NULL, ",");
    }
   
    printf("Enter alphabet symbols (comma-separated, use 'e' for epsilon): ");
    fgets(line, sizeof(line), stdin);
    line[strcspn(line, "\n")] = '\0';
    trim_whitespace(line);
    tok = strtok(line, ",");
    while (tok) {
        trim_whitespace(tok);
        if (strlen(tok) > 0) {
            strcpy(nfa->alphabet[nfa->alphabet_count++], tok);
        }
        tok = strtok(NULL, ",");
    }
   
    printf("Enter start state: ");
    fgets(line, sizeof(line), stdin);
    line[strcspn(line, "\n")] = '\0';
    trim_whitespace(line);
    strcpy(nfa->start_state, line);
   
    printf("Enter final states (comma-separated): ");
    fgets(line, sizeof(line), stdin);
    line[strcspn(line, "\n")] = '\0';
    trim_whitespace(line);
    tok = strtok(line, ",");
    while (tok) {
        trim_whitespace(tok);
        if (strlen(tok) > 0) {
            strcpy(nfa->final_states[nfa->final_state_count++], tok);
        }
        tok = strtok(NULL, ",");
    }
   
    printf("Enter transitions (format: from symbol to), one per line.\n");
    printf("Press Enter on an empty line to finish.\n");
    while (1) {
        printf("Transition %d: ", nfa->transition_count + 1);
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = '\0';
        trim_whitespace(line);
        if (strlen(line) == 0) break;
        
        char from[MAX_NAME], sym[10], to_state[MAX_NAME];
        if (sscanf(line, "%s %s %s", from, sym, to_state) == 3) {
            strcpy(nfa->transitions[nfa->transition_count][0], from);
            strcpy(nfa->transitions[nfa->transition_count][1], sym);
            strcpy(nfa->transitions[nfa->transition_count][2], to_state);
            nfa->transition_count++;
            printf("Added: %s --%s--> %s\n", from, sym, to_state);
            if (nfa->transition_count >= MAX_TRANSITIONS) {
                printf("Maximum transitions reached.\n");
                break;
            }
        } else {
            printf("Invalid format! Use: from symbol to\n");
        }
    }
    printf("NFA input completed with %d transitions.\n", nfa->transition_count);
    nfa_loaded = true;
}

void print_nfa(const NFA *nfa) {
    if (!nfa_loaded) {
        printf("No NFA loaded. Please input an NFA first.\n");
        return;
    }
    
    if (nfa->state_count == 0) {
        printf("No NFA data available.\n");
        return;
    }
    
    printf("\n=== NFA ===\n");
    printf("States: ");
    for (int i = 0; i < nfa->state_count; i++) {
        printf("%s ", nfa->states[i]);
    }
    printf("\n");
   
    printf("Alphabet: ");
    for (int i = 0; i < nfa->alphabet_count; i++) {
        printf("%s ", nfa->alphabet[i]);
    }
    printf("\n");
   
    printf("Start State: %s\n", nfa->start_state);
   
    printf("Final States: ");
    for (int i = 0; i < nfa->final_state_count; i++) {
        printf("%s ", nfa->final_states[i]);
    }
    printf("\n");
   
    printf("Transitions:\n");
    for (int i = 0; i < nfa->transition_count; i++) {
        printf("  %s --%s--> %s\n",
               nfa->transitions[i][0],
               nfa->transitions[i][1],
               nfa->transitions[i][2]);
    }
    printf("\n");
}

void print_dfa(const DFA *dfa) {
    if (dfa->state_count == 0) {
        printf("No DFA data available.\n");
        return;
    }
    
    printf("\n=== DFA ===\n");
    printf("States: ");
    for (int i = 0; i < dfa->state_count; i++) {
        printf("%s ", dfa->states[i]);
    }
    printf("\n");
   
    printf("Alphabet: ");
    for (int i = 0; i < dfa->alphabet_count; i++) {
        printf("%s ", dfa->alphabet[i]);
    }
    printf("\n");
   
    printf("Start State: %s\n", dfa->start_state);
   
    printf("Final States: ");
    for (int i = 0; i < dfa->final_state_count; i++) {
        printf("%s ", dfa->final_states[i]);
    }
    printf("\n");
   
    if (dfa->alphabet_count > 0 && dfa->state_count > 0) {
        int next_st[MAX_DFA_STATES][MAX_ALPHABET];
        memset(next_st, -1, sizeof(next_st));
        
        // Build transition table
        for (int t = 0; t < dfa->transition_count; t++) {
            int fr = -1, to = -1, ai = -1;
            for (int s = 0; s < dfa->state_count; s++) {
                if (strcmp(dfa->states[s], dfa->transitions[t][0]) == 0) fr = s;
                if (strcmp(dfa->states[s], dfa->transitions[t][2]) == 0) to = s;
            }
            for (int a = 0; a < dfa->alphabet_count; a++) {
                if (strcmp(dfa->alphabet[a], dfa->transitions[t][1]) == 0) {
                    ai = a;
                    break;
                }
            }
            if (fr >= 0 && ai >= 0 && to >= 0) {
                next_st[fr][ai] = to;
            }
        }
        
        // Print transition table
        printf("\nTransition Table:\n");
        printf("%-15s", "State");
        for (int a = 0; a < dfa->alphabet_count; a++) {
            printf(" | %-8s", dfa->alphabet[a]);
        }
        printf("\n");
        
        // Print separator line
        printf("---------------");
        for (int a = 0; a < dfa->alphabet_count; a++) {
            printf(" + ---------");
        }
        printf("\n");
        
        for (int s = 0; s < dfa->state_count; s++) {
            printf("%-15s", dfa->states[s]);
            for (int a = 0; a < dfa->alphabet_count; a++) {
                int ns = next_st[s][a];
                if (ns == -1) {
                    printf(" | %-8s", "-");
                } else {
                    printf(" | %-8s", dfa->states[ns]);
                }
            }
            printf("\n");
        }
    }
    printf("\n");
}

void generate_dot_file(const char *filename, const char *title,
                      const char states[][MAX_NAME], int state_count,
                      const char transitions[][3][MAX_NAME], int transition_count,
                      const char *start_state,
                      const char final_states[][MAX_NAME], int final_state_count,
                      const char alphabet[][10], int alphabet_count, bool is_dfa) {
    FILE *dot_file = fopen(filename, "w");
    if (!dot_file) {
        printf("Error: Could not create DOT file %s\n", filename);
        return;
    }
   
    fprintf(dot_file, "digraph %s {\n", title);
    fprintf(dot_file, "  rankdir=LR;\n");
    fprintf(dot_file, "  node [shape=circle];\n");
   
    fprintf(dot_file, "  \"\" [shape=none];\n");
    fprintf(dot_file, "  \"\" -> \"%s\" [color=\"green\"];\n", start_state);
   
    // Build next_st only if DFA for trap detection
    int next_st[MAX_DFA_STATES][MAX_ALPHABET];
    if (is_dfa) {
        memset(next_st, -1, sizeof(next_st));
        for (int t = 0; t < transition_count; t++) {
            int fr = -1, to = -1, ai = -1;
            for (int s = 0; s < state_count; s++) {
                if (strcmp(states[s], transitions[t][0]) == 0) fr = s;
                if (strcmp(states[s], transitions[t][2]) == 0) to = s;
            }
            for (int a = 0; a < alphabet_count; a++) {
                if (strcmp(alphabet[a], transitions[t][1]) == 0) {
                    ai = a;
                    break;
                }
            }
            if (fr >= 0 && ai >= 0 && to >= 0) {
                next_st[fr][ai] = to;
            }
        }
    }
   
    for (int i = 0; i < state_count; i++) {
        int is_final = 0;
        for (int j = 0; j < final_state_count; j++) {
            if (strcmp(states[i], final_states[j]) == 0) {
                is_final = 1;
                break;
            }
        }
       
        bool is_trap = false;
        if (is_dfa && !is_final) {
            is_trap = true;
            for (int a = 0; a < alphabet_count; a++) {
                if (next_st[i][a] != i && next_st[i][a] != -1) {
                    is_trap = false;
                    break;
                }
            }
        }
       
        if (is_trap) {
            fprintf(dot_file, "  \"%s\" [shape=circle, color=\"red\", style=filled, fillcolor=\"lightcoral\"];\n", states[i]);
        }
        else if (strcmp(states[i], start_state) == 0) {
            if (is_final) {
                fprintf(dot_file, "  \"%s\" [shape=doublecircle, color=\"green\", style=filled, fillcolor=\"lightgreen\"];\n", states[i]);
            } else {
                fprintf(dot_file, "  \"%s\" [shape=circle, color=\"green\", style=filled, fillcolor=\"lightgreen\"];\n", states[i]);
            }
        } else if (is_final) {
            fprintf(dot_file, "  \"%s\" [shape=doublecircle, color=\"red\", style=filled, fillcolor=\"lightcoral\"];\n", states[i]);
        } else {
            fprintf(dot_file, "  \"%s\" [shape=circle];\n", states[i]);
        }
    }
   
    for (int i = 0; i < transition_count; i++) {
        fprintf(dot_file, "  \"%s\" -> \"%s\" [label=\"%s\"];\n",
                transitions[i][0],
                transitions[i][2],
                transitions[i][1]);
    }
   
    fprintf(dot_file, "}\n");
    fclose(dot_file);
    printf("DOT file created: %s\n", filename);
}

void convert_nfa_to_dfa(const NFA *nfa, DFA *dfa) {
    if (!nfa_loaded) {
        printf("No NFA loaded. Please input an NFA first.\n");
        return;
    }
    
    if (nfa->state_count == 0) {
        printf("No NFA to convert.\n");
        return;
    }
    
    printf("Converting NFA to DFA...\n");
   
    // Initialize DFA
    memset(dfa, 0, sizeof(DFA));
    
    dfa->alphabet_count = 0;
    for (int i = 0; i < nfa->alphabet_count; i++) {
        const char *sym = nfa->alphabet[i];
        if (strcmp(sym, "e") != 0 && strcmp(sym, "ε") != 0 && strcmp(sym, "epsilon") != 0) {
            strcpy(dfa->alphabet[dfa->alphabet_count], sym);
            dfa->alphabet_count++;
        }
    }
   
    int start_idx = -1;
    for (int i = 0; i < nfa->state_count; i++) {
        if (strcmp(nfa->states[i], nfa->start_state) == 0) {
            start_idx = i;
            break;
        }
    }
    
    if (start_idx == -1) {
        printf("Error: Start state '%s' not found in NFA states.\n", nfa->start_state);
        return;
    }
   
    StateSet dfa_sets[MAX_DFA_STATES];
    int dfa_count = 0;
    int queue[MAX_DFA_STATES];
    int qhead = 0, qtail = 0;
    Transition dfa_trans[MAX_TRANSITIONS];
    int trans_count = 0;
    int next_state_arr[MAX_DFA_STATES][MAX_ALPHABET];
    memset(next_state_arr, -1, sizeof(next_state_arr));
   
    StateSet initial_input;
    initial_input.size = 1;
    initial_input.members[0] = start_idx;
    sort_set(&initial_input);
   
    StateSet cl;
    epsilon_closure(nfa, &initial_input, &cl);
   
    int init_idx = find_set(&cl, dfa_sets, dfa_count);
    if (init_idx == -1) {
        dfa_sets[dfa_count] = cl;
        init_idx = dfa_count++;
    }
   
    queue[qtail++] = init_idx;
   
    while (qhead < qtail && dfa_count < MAX_DFA_STATES) {
        int curr_dfa = queue[qhead++];
        StateSet *curr_set = &dfa_sets[curr_dfa];
        
        for (int sym = 0; sym < dfa->alphabet_count; sym++) {
            const char *symbol = dfa->alphabet[sym];
            StateSet moved_set;
            move_func(nfa, curr_set, symbol, &moved_set);
            
            if (moved_set.size == 0) {
                continue;
            }
            
            StateSet next_cl;
            epsilon_closure(nfa, &moved_set, &next_cl);
            
            if (next_cl.size == 0) {
                continue;
            }
            
            int next_dfa = find_set(&next_cl, dfa_sets, dfa_count);
            if (next_dfa == -1) {
                if (dfa_count >= MAX_DFA_STATES) {
                    printf("Error: Too many DFA states. Maximum is %d.\n", MAX_DFA_STATES);
                    return;
                }
                dfa_sets[dfa_count] = next_cl;
                next_dfa = dfa_count++;
                queue[qtail++] = next_dfa;
            }
            
            next_state_arr[curr_dfa][sym] = next_dfa;
            dfa_trans[trans_count].from = curr_dfa;
            dfa_trans[trans_count].to = next_dfa;
            strcpy(dfa_trans[trans_count].symbol, symbol);
            trans_count++;
        }
    }
   
    // Create state names
    for (int i = 0; i < dfa_count; i++) {
        StateSet *s = &dfa_sets[i];
        strcpy(dfa->states[i], "{");
        for (int j = 0; j < s->size; j++) {
            strcat(dfa->states[i], nfa->states[s->members[j]]);
            if (j < s->size - 1) strcat(dfa->states[i], ",");
        }
        strcat(dfa->states[i], "}");
    }
    dfa->state_count = dfa_count;
   
    strcpy(dfa->start_state, dfa->states[init_idx]);
   
    // Find final states
    dfa->final_state_count = 0;
    for (int i = 0; i < dfa_count; i++) {
        StateSet *s = &dfa_sets[i];
        int is_final = 0;
        for (int j = 0; j < s->size; j++) {
            int st_idx = s->members[j];
            for (int k = 0; k < nfa->final_state_count; k++) {
                if (strcmp(nfa->states[st_idx], nfa->final_states[k]) == 0) {
                    is_final = 1;
                    break;
                }
            }
            if (is_final) break;
        }
        if (is_final) {
            strcpy(dfa->final_states[dfa->final_state_count], dfa->states[i]);
            dfa->final_state_count++;
        }
    }
   
    // Copy transitions
    dfa->transition_count = trans_count;
    for (int k = 0; k < trans_count; k++) {
        strcpy(dfa->transitions[k][0], dfa->states[dfa_trans[k].from]);
        strcpy(dfa->transitions[k][1], dfa_trans[k].symbol);
        strcpy(dfa->transitions[k][2], dfa->states[dfa_trans[k].to]);
    }
   
    printf("DFA conversion completed successfully!\n");
    printf("NFA had %d states, DFA has %d states.\n", nfa->state_count, dfa->state_count);
    dfa_converted = true;
}

void minimize_dfa(const DFA *dfa_in, DFA *dfa_out) {
    if (!dfa_converted) {
        printf("No DFA available to minimize. Convert NFA to DFA first.\n");
        return;
    }
    
    int n = dfa_in->state_count;
    if (n == 0) {
        printf("No DFA to minimize.\n");
        return;
    }
    
    printf("Minimizing DFA using Moore's algorithm...\n");
   
    // Initialize output DFA
    memset(dfa_out, 0, sizeof(DFA));
    
    // Copy alphabet
    dfa_out->alphabet_count = dfa_in->alphabet_count;
    for (int i = 0; i < dfa_in->alphabet_count; i++) {
        strcpy(dfa_out->alphabet[i], dfa_in->alphabet[i]);
    }
   
    // Build next_state table
    int next_state[MAX_DFA_STATES][MAX_ALPHABET];
    memset(next_state, -1, sizeof(next_state));
    
    for (int t = 0; t < dfa_in->transition_count; t++) {
        int fr = -1, to = -1, ai = -1;
        for (int s = 0; s < n; s++) {
            if (strcmp(dfa_in->states[s], dfa_in->transitions[t][0]) == 0) fr = s;
            if (strcmp(dfa_in->states[s], dfa_in->transitions[t][2]) == 0) to = s;
        }
        for (int a = 0; a < dfa_in->alphabet_count; a++) {
            if (strcmp(dfa_in->alphabet[a], dfa_in->transitions[t][1]) == 0) {
                ai = a;
                break;
            }
        }
        if (fr >= 0 && ai >= 0 && to >= 0) {
            next_state[fr][ai] = to;
        }
    }
   
    // Moore's algorithm - mark distinguishable pairs
    bool dist[MAX_DFA_STATES][MAX_DFA_STATES] = {false};
    bool is_final[MAX_DFA_STATES] = {false};
    
    // Mark final states
    for (int i = 0; i < dfa_in->final_state_count; i++) {
        for (int j = 0; j < n; j++) {
            if (strcmp(dfa_in->final_states[i], dfa_in->states[j]) == 0) {
                is_final[j] = true;
                break;
            }
        }
    }
    
    // Initial marking: final vs non-final states are distinguishable
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < i; j++) {
            if (is_final[i] != is_final[j]) {
                dist[i][j] = dist[j][i] = true;
            }
        }
    }
   
    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < i; j++) {
                if (dist[i][j]) continue;
                
                for (int a = 0; a < dfa_in->alphabet_count; a++) {
                    int ni = next_state[i][a];
                    int nj = next_state[j][a];
                    
                    if (ni == -1 || nj == -1) {
                        if (ni != nj) {
                            dist[i][j] = dist[j][i] = true;
                            changed = true;
                            break;
                        }
                    } else if (dist[ni][nj]) {
                        dist[i][j] = dist[j][i] = true;
                        changed = true;
                        break;
                    }
                }
            }
        }
    }
   
    // Build equivalence classes
    int equiv_class[MAX_DFA_STATES];
    int class_count = 0;
    
    for (int i = 0; i < n; i++) {
        equiv_class[i] = -1;
    }
    
    for (int i = 0; i < n; i++) {
        if (equiv_class[i] == -1) {
            equiv_class[i] = class_count;
            for (int j = i + 1; j < n; j++) {
                if (!dist[i][j] && equiv_class[j] == -1) {
                    equiv_class[j] = class_count;
                }
            }
            class_count++;
        }
    }
   
    // Create minimized DFA states
    dfa_out->state_count = class_count;
    for (int c = 0; c < class_count; c++) {
        sprintf(dfa_out->states[c], "M%d", c);
    }
   
    // Find start state
    int start_old = -1;
    for (int s = 0; s < n; s++) {
        if (strcmp(dfa_in->start_state, dfa_in->states[s]) == 0) {
            start_old = s;
            break;
        }
    }
    if (start_old != -1) {
        strcpy(dfa_out->start_state, dfa_out->states[equiv_class[start_old]]);
    }
   
    // Find final states
    dfa_out->final_state_count = 0;
    for (int c = 0; c < class_count; c++) {
        for (int s = 0; s < n; s++) {
            if (equiv_class[s] == c && is_final[s]) {
                strcpy(dfa_out->final_states[dfa_out->final_state_count], dfa_out->states[c]);
                dfa_out->final_state_count++;
                break;
            }
        }
    }
   
    // Create transitions
    dfa_out->transition_count = 0;
    for (int c1 = 0; c1 < class_count; c1++) {
        // Find a representative state in this class
        int repr = -1;
        for (int s = 0; s < n; s++) {
            if (equiv_class[s] == c1) {
                repr = s;
                break;
            }
        }
        
        if (repr == -1) continue;
        
        for (int a = 0; a < dfa_out->alphabet_count; a++) {
            int old_next = next_state[repr][a];
            if (old_next != -1) {
                int new_next_class = equiv_class[old_next];
                
                strcpy(dfa_out->transitions[dfa_out->transition_count][0], dfa_out->states[c1]);
                strcpy(dfa_out->transitions[dfa_out->transition_count][1], dfa_out->alphabet[a]);
                strcpy(dfa_out->transitions[dfa_out->transition_count][2], dfa_out->states[new_next_class]);
                dfa_out->transition_count++;
            }
        }
    }
   
    printf("DFA minimization completed! Original: %d states, Minimized: %d states\n", 
           dfa_in->state_count, dfa_out->state_count);
    dfa_minimized = true;
}

int create_graph(const char *dot_filename, const char *output_filename) {
    char command[512];
   
    printf("Generating graph from %s to %s.png\n", dot_filename, output_filename);
   
    #ifdef _WIN32
    sprintf(command, "dot -Tpng \"%s\" -o \"%s.png\"", dot_filename, output_filename);
    #else
    sprintf(command, "dot -Tpng %s -o %s.png", dot_filename, output_filename);
    #endif
   
    printf("Running command: %s\n", command);
   
    int result = system(command);
   
    if (result == 0) {
        printf("✓ Graph generated successfully: %s.png\n", output_filename);
        return 1;
    } else {
        printf("✗ Error generating graph. Return code: %d\n", result);
        printf("Please make sure Graphviz is installed and 'dot' command is available.\n");
        return 0;
    }
}

void display_graph(const char *filename) {
    char command[256];
    
    #ifdef _WIN32
    sprintf(command, "start %s.png", filename);
    #else
    sprintf(command, "xdg-open %s.png", filename);
    #endif
    
    printf("Displaying graph: %s.png\n", filename);
    system(command);
}

bool test_string_dfa(const DFA *dfa, const char *input_string) {
    if (dfa->state_count == 0) {
        printf("Error: DFA is empty.\n");
        return false;
    }
    
    int current_state_idx = -1;
    for (int i = 0; i < dfa->state_count; i++) {
        if (strcmp(dfa->states[i], dfa->start_state) == 0) {
            current_state_idx = i;
            break;
        }
    }
    
    if (current_state_idx == -1) {
        printf("Error: Start state not found.\n");
        return false;
    }
    
    int next_state[MAX_DFA_STATES][MAX_ALPHABET];
    memset(next_state, -1, sizeof(next_state));
    
    for (int t = 0; t < dfa->transition_count; t++) {
        int fr = -1, to = -1, ai = -1;
        for (int s = 0; s < dfa->state_count; s++) {
            if (strcmp(dfa->states[s], dfa->transitions[t][0]) == 0) fr = s;
            if (strcmp(dfa->states[s], dfa->transitions[t][2]) == 0) to = s;
        }
        for (int a = 0; a < dfa->alphabet_count; a++) {
            if (strcmp(dfa->alphabet[a], dfa->transitions[t][1]) == 0) {
                ai = a;
                break;
            }
        }
        if (fr >= 0 && ai >= 0 && to >= 0) {
            next_state[fr][ai] = to;
        }
    }
    
    printf("\nTracing string: '%s'\n", input_string);
    printf("Start state: %s\n", dfa->states[current_state_idx]);
    
    for (int i = 0; i < strlen(input_string); i++) {
        char symbol[10];
        sprintf(symbol, "%c", input_string[i]);
        
        int symbol_idx = -1;
        for (int a = 0; a < dfa->alphabet_count; a++) {
            if (strcmp(dfa->alphabet[a], symbol) == 0) {
                symbol_idx = a;
                break;
            }
        }
        
        if (symbol_idx == -1) {
            printf("Symbol '%c' not in alphabet. String REJECTED.\n", input_string[i]);
            return false;
        }
        
        int next_idx = next_state[current_state_idx][symbol_idx];
        if (next_idx == -1) {
            printf("No transition from %s on '%c'. String REJECTED.\n", 
                   dfa->states[current_state_idx], input_string[i]);
            return false;
        }
        
        printf("  %s --'%c'--> %s\n", dfa->states[current_state_idx], input_string[i], dfa->states[next_idx]);
        current_state_idx = next_idx;
    }
    
    printf("Final state: %s\n", dfa->states[current_state_idx]);
    
    for (int i = 0; i < dfa->final_state_count; i++) {
        if (strcmp(dfa->states[current_state_idx], dfa->final_states[i]) == 0) {
            printf("String ACCEPTED!\n");
            return true;
        }
    }
    
    printf("String REJECTED.\n");
    return false;
}

void test_single_string(const DFA *dfa) {
    if (dfa->state_count == 0) {
        printf("No DFA available. Please convert NFA to DFA first.\n");
        return;
    }
    
    char input[512];
    printf("\nEnter string to test: ");
    fgets(input, sizeof(input), stdin);
    input[strcspn(input, "\n")] = '\0';
    
    test_string_dfa(dfa, input);
}

void test_multiple_strings(const DFA *dfa) {
    if (dfa->state_count == 0) {
        printf("No DFA available. Please convert NFA to DFA first.\n");
        return;
    }
    
    printf("\nEnter strings to test (one per line, press Enter twice to finish):\n");
    
    char strings[100][512];
    int string_count = 0;
    char input[512];
    
    while (string_count < 100) {
        printf("String %d: ", string_count + 1);
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = '\0';
        
        if (strlen(input) == 0) break;
        strcpy(strings[string_count], input);
        string_count++;
    }
    
    if (string_count == 0) {
        printf("No strings entered.\n");
        return;
    }
    
    printf("\n");
    printf("=== TEST RESULTS TABLE ===\n");
    printf("%-30s | %-10s\n", "String", "Status");
    printf("------------------------------+-----------\n");
    
    for (int i = 0; i < string_count; i++) {
        bool result = test_string_dfa(dfa, strings[i]);
        printf("%-30s | %-10s\n", strings[i], result ? "ACCEPTED" : "REJECTED");
    }
    printf("\n");
}

void regex_to_nfa(const char *regex, NFA *nfa) {
    memset(nfa, 0, sizeof(NFA));
    
    printf("Converting regex '%s' to NFA using Thompson's Algorithm...\n", regex);
    
    int state_counter = 0;
    int regex_len = strlen(regex);
    
    // Create states for each character in the regex
    for (int i = 0; i < regex_len; i++) {
        char c = regex[i];
        if (c != '*' && c != '|' && c != '(' && c != ')' && c != '+' && c != '?') {
            // Regular character - create two states and transition
            char from[MAX_NAME], to[MAX_NAME];
            sprintf(from, "q%d", state_counter);
            sprintf(to, "q%d", state_counter + 1);
            
            strcpy(nfa->states[nfa->state_count], from);
            nfa->state_count++;
            strcpy(nfa->states[nfa->state_count], to);
            nfa->state_count++;
            
            char symbol[10];
            sprintf(symbol, "%c", c);
            
            strcpy(nfa->transitions[nfa->transition_count][0], from);
            strcpy(nfa->transitions[nfa->transition_count][1], symbol);
            strcpy(nfa->transitions[nfa->transition_count][2], to);
            nfa->transition_count++;
            
            // Add to alphabet if not present
            int found = 0;
            for (int k = 0; k < nfa->alphabet_count; k++) {
                if (strcmp(nfa->alphabet[k], symbol) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                strcpy(nfa->alphabet[nfa->alphabet_count], symbol);
                nfa->alphabet_count++;
            }
            
            state_counter += 2;
        } else if (c == '*') {
            // Kleene star - add epsilon transitions for loop
            if (nfa->transition_count > 0) {
                // Add epsilon transitions for Kleene star
                strcpy(nfa->transitions[nfa->transition_count][0], nfa->transitions[nfa->transition_count - 1][2]);
                strcpy(nfa->transitions[nfa->transition_count][1], "e");
                strcpy(nfa->transitions[nfa->transition_count][2], nfa->transitions[nfa->transition_count - 1][0]);
                nfa->transition_count++;
                
                // Add epsilon bypass
                strcpy(nfa->transitions[nfa->transition_count][0], nfa->transitions[nfa->transition_count - 2][0]);
                strcpy(nfa->transitions[nfa->transition_count][1], "e");
                strcpy(nfa->transitions[nfa->transition_count][2], nfa->transitions[nfa->transition_count - 2][2]);
                nfa->transition_count++;
                
                if (nfa->alphabet_count == 0 || strcmp(nfa->alphabet[nfa->alphabet_count - 1], "e") != 0) {
                    strcpy(nfa->alphabet[nfa->alphabet_count], "e");
                    nfa->alphabet_count++;
                }
            }
        }
    }
    
    // Set start and final states
    if (nfa->state_count > 0) {
        strcpy(nfa->start_state, nfa->states[0]);
        strcpy(nfa->final_states[0], nfa->states[nfa->state_count - 1]);
        nfa->final_state_count = 1;
    } else {
        strcpy(nfa->start_state, "q0");
        strcpy(nfa->final_states[0], "q1");
        nfa->final_state_count = 1;
        strcpy(nfa->states[0], "q0");
        strcpy(nfa->states[1], "q1");
        nfa->state_count = 2;
    }
    
    // Ensure epsilon is in alphabet if used
    int has_epsilon = 0;
    for (int i = 0; i < nfa->alphabet_count; i++) {
        if (strcmp(nfa->alphabet[i], "e") == 0) {
            has_epsilon = 1;
            break;
        }
    }
    if (!has_epsilon && nfa->transition_count > 0) {
        strcpy(nfa->alphabet[nfa->alphabet_count], "e");
        nfa->alphabet_count++;
    }
    
    printf("✓ NFA created with %d states, %d transitions, %d alphabet symbols\n", 
           nfa->state_count, nfa->transition_count, nfa->alphabet_count);
    nfa_loaded = true;
}

int main() {
    // Initialize all automata
    memset(&current_nfa, 0, sizeof(NFA));
    memset(&current_dfa, 0, sizeof(DFA));
    memset(&current_minimized_dfa, 0, sizeof(DFA));
    
    printf("===============================================\n");
    printf(" NFA to DFA Converter and Minimizer\n");
    printf("===============================================\n\n");
   
    int choice;
    do {
        printf("\n=== MAIN MENU ===\n");
        printf("1. Read NFA from file (nfa_input.txt)\n");
        printf("2. Enter NFA manually\n");
        printf("3. Display current NFA\n");
        printf("4. Convert NFA to DFA\n");
        printf("5. Display DFA\n");
        printf("6. Minimize DFA\n");
        printf("7. Display minimized DFA\n");
        printf("8. Generate NFA graph\n");
        printf("9. Generate DFA graph\n");
        printf("10. Generate minimized DFA graph\n");
        printf("11. Convert regex to NFA\n");
        printf("12. Test single string\n");
        printf("13. Test multiple strings\n");
        printf("14. Exit\n");
        printf("Enter your choice (1-14): ");
        
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();
       
        switch (choice) {
            case 1:
                read_nfa_from_file(&current_nfa, "nfa_input.txt");
                break;
            case 2:
                read_nfa_from_user(&current_nfa);
                break;
            case 3:
                print_nfa(&current_nfa);
                break;
            case 4:
                convert_nfa_to_dfa(&current_nfa, &current_dfa);
                break;
            case 5:
                if (dfa_converted) {
                    print_dfa(&current_dfa);
                } else {
                    printf("No DFA available. Please convert NFA to DFA first.\n");
                }
                break;
            case 6:
                if (dfa_converted) {
                    minimize_dfa(&current_dfa, &current_minimized_dfa);
                } else {
                    printf("No DFA available. Please convert NFA to DFA first.\n");
                }
                break;
            case 7:
                if (dfa_minimized) {
                    print_dfa(&current_minimized_dfa);
                } else {
                    printf("No minimized DFA available. Please minimize DFA first.\n");
                }
                break;
            case 8:
                if (nfa_loaded) {
                    printf("Generating NFA graph...\n");
                    generate_dot_file("nfa.dot", "NFA",
                                     current_nfa.states, current_nfa.state_count,
                                     current_nfa.transitions, current_nfa.transition_count,
                                     current_nfa.start_state,
                                     current_nfa.final_states, current_nfa.final_state_count,
                                     current_nfa.alphabet, current_nfa.alphabet_count, false);
                    if (create_graph("nfa.dot", "nfa")) {
                        printf("NFA graph generated successfully!\n");
                        printf("Press Enter to display the graph...");
                        getchar();
                        display_graph("nfa");
                    }
                } else {
                    printf("No NFA loaded. Please input an NFA first.\n");
                }
                break;
            case 9:
                if (dfa_converted) {
                    printf("Generating DFA graph...\n");
                    generate_dot_file("dfa.dot", "DFA",
                                     current_dfa.states, current_dfa.state_count,
                                     current_dfa.transitions, current_dfa.transition_count,
                                     current_dfa.start_state,
                                     current_dfa.final_states, current_dfa.final_state_count,
                                     current_dfa.alphabet, current_dfa.alphabet_count, true);
                    if (create_graph("dfa.dot", "dfa")) {
                        printf("DFA graph generated successfully!\n");
                        printf("Press Enter to display the graph...");
                        getchar();
                        display_graph("dfa");
                    }
                } else {
                    printf("No DFA available. Please convert NFA to DFA first.\n");
                }
                break;
            case 10:
                if (dfa_minimized) {
                    printf("Generating minimized DFA graph...\n");
                    generate_dot_file("min_dfa.dot", "Minimized_DFA",
                                     current_minimized_dfa.states, current_minimized_dfa.state_count,
                                     current_minimized_dfa.transitions, current_minimized_dfa.transition_count,
                                     current_minimized_dfa.start_state,
                                     current_minimized_dfa.final_states, current_minimized_dfa.final_state_count,
                                     current_minimized_dfa.alphabet, current_minimized_dfa.alphabet_count, true);
                    if (create_graph("min_dfa.dot", "min_dfa")) {
                        printf("Minimized DFA graph generated successfully!\n");
                        printf("Press Enter to display the graph...");
                        getchar();
                        display_graph("min_dfa");
                    }
                } else {
                    printf("No minimized DFA available. Please minimize DFA first.\n");
                }
                break;
            case 11: {
                char regex[512];
                printf("\nEnter regular expression (e.g., a*b, (ab)*, a|b): ");
                fgets(regex, sizeof(regex), stdin);
                regex[strcspn(regex, "\n")] = '\0';
                regex_to_nfa(regex, &current_nfa);
                break;
            }
            case 12:
                test_single_string(&current_dfa);
                break;
            case 13:
                test_multiple_strings(&current_dfa);
                break;
            case 14:
                printf("Thank you for using NFA to DFA Converter!\n");
                break;
            default:
                printf("Invalid choice. Please enter a number between 1 and 14.\n");
        }
        
        if (choice != 14) {
            printf("\nPress Enter to continue...");
            getchar();
        }
    } while (choice != 14);

    return 0;
}