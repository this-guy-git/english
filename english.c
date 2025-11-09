#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_VARS 100
#define MAX_LINE_LEN 256
#define MAX_BLOCK_LINES 100

typedef struct {
    char name[32];
    char value[256];
    int is_array;
} Variable;

Variable vars[MAX_VARS];
int var_count = 0;

char last_input[128];

void trim(char *str) {
    if (!str) return;
    while (isspace((unsigned char)*str)) memmove(str, str + 1, strlen(str));
    int len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
}

int get_indent_level(const char *line) {
    int level = 0;
    while (*line == ' ') {
        level++;
        line++;
    }
    return level;
}

Variable* get_var(const char *name) {
    for (int i = 0; i < var_count; i++)
        if (strcmp(vars[i].name, name) == 0)
            return &vars[i];

    if (var_count < MAX_VARS) {
        strcpy(vars[var_count].name, name);
        strcpy(vars[var_count].value, "0");
        vars[var_count].is_array = 0;
        return &vars[var_count++];
    }
    return NULL;
}

int is_number(const char *str) {
    if (!str || *str == '\0') return 0;
    int dot_seen = 0, i = 0;
    if (str[0] == '-') i++;
    for (; str[i]; i++) {
        if (str[i] == '.') {
            if (dot_seen) return 0;
            dot_seen = 1;
        } else if (!isdigit(str[i])) return 0;
    }
    return 1;
}

void handle_set(char *line) {
    // Skip 'set ' prefix
    char *content = line + 4;
    trim(content);

    // Find " to " separator
    char *to_ptr = strstr(content, " to ");
    if (!to_ptr) return;

    *to_ptr = '\0'; // Split string
    char *var_name = content;
    char *expr = to_ptr + 4;

    trim(var_name);
    trim(expr);

    Variable *v = get_var(var_name);
    if (!v) return;

    // --- STRING HANDLING ---
    if (expr[0] == '"' && expr[strlen(expr) - 1] == '"') {
        expr[strlen(expr) - 1] = '\0';  // Remove trailing quote
        strcpy(v->value, expr + 1);     // Copy without leading quote
        return;
    }

    // Check if this is a math expression (contains operators)
    if (strstr(expr, " plus ") || strstr(expr, " sub ") || 
        strstr(expr, " times ") || strstr(expr, " div ")) {
        
        // --- MATH (plus, sub, times, div) ---
        char expr_copy[256];
        strcpy(expr_copy, expr);

        char *token = strtok(expr_copy, " ");
        double result = 0;
        char op[16] = "";
        int first = 1;

        while (token) {
            trim(token);

            if (strcmp(token, "plus") == 0 ||
                strcmp(token, "sub") == 0 ||
                strcmp(token, "times") == 0 ||
                strcmp(token, "div") == 0) {
                strcpy(op, token);
            } else {
                double value = 0;
                if (is_number(token)) {
                    value = atof(token);
                } else {
                    Variable *src = get_var(token);
                    if (src) {
                        value = atof(src->value);
                    }
                }

                if (first) {
                    result = value;
                    first = 0;
                } else {
                    if (strcmp(op, "plus") == 0) result += value;
                    else if (strcmp(op, "sub") == 0) result -= value;
                    else if (strcmp(op, "times") == 0) result *= value;
                    else if (strcmp(op, "div") == 0 && value != 0) result /= value;
                }
            }
            token = strtok(NULL, " ");
        }

        // Store result as integer if it's a whole number, otherwise as decimal
        if (result == (int)result) {
            sprintf(v->value, "%d", (int)result);
        } else {
            sprintf(v->value, "%g", result);
        }
        return;
    }

    // --- FALLBACK: direct var or number copy ---
    if (is_number(expr)) {
        strcpy(v->value, expr);
    } else {
        Variable *src = get_var(expr);
        if (src) {
            strcpy(v->value, src->value);
        }
    }
}

void handle_message(char *line) {
    char *p = line + 8;
    trim(p);

    char buffer[1024] = "", part[256];
    while (p && *p) {
        char *with = strstr(p, " with ");
        char *and = strstr(p, " and ");
        char *next = NULL;

        if (with && (!and || with < and)) {
            next = with;
        } else if (and) {
            next = and;
        }

        size_t len = next ? (size_t)(next - p) : strlen(p);
        strncpy(part, p, len);
        part[len] = '\0';
        trim(part);

        if (part[0] == '"' && part[strlen(part) - 1] == '"') {
            part[strlen(part) - 1] = '\0';
            strcat(buffer, part + 1);
        } else {
            Variable *v = get_var(part);
            if (v) strcat(buffer, v->value);
        }

        if (!next) break;
        p = next + (next == with ? 6 : 5);
    }

    printf("%s\n", buffer);
}

int eval_condition(char *line) {
    // Copy line locally so we can modify safely
    char buf[256];
    strncpy(buf, line, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    // Remove trailing colon if any
    int len = strlen(buf);
    if (len > 0 && buf[len - 1] == ':') buf[len - 1] = '\0';

    // Skip leading keyword "if " or "while "
    char *condition_start = NULL;
    if (strncmp(buf, "if ", 3) == 0) {
        condition_start = buf + 3;
    } else if (strncmp(buf, "while ", 6) == 0) {
        condition_start = buf + 6;
    }
    
    if (condition_start) {
        memmove(buf, condition_start, strlen(condition_start) + 1);
    }

    trim(buf);

    // Now parse "var is not value" or "var is value"
    char *p_not = strstr(buf, " is not ");
    if (p_not) {
        *p_not = '\0';
        char *var_name = buf;
        char *value = p_not + 8;
        trim(var_name);
        trim(value);

        Variable *v = get_var(var_name);
        if (!v) return 0;

        if (value[0] == '"' && value[strlen(value)-1] == '"') {
            value[strlen(value)-1] = '\0';
            return strcmp(v->value, value + 1) != 0;
        }
        return atof(v->value) != atof(value);
    }

    char *p = strstr(buf, " is ");
    if (!p) return 0;

    *p = '\0';
    char *var_name = buf;
    char *value = p + 4;
    trim(var_name);
    trim(value);

    Variable *v = get_var(var_name);
    if (!v) return 0;

    if (value[0] == '"' && value[strlen(value)-1] == '"') {
        value[strlen(value)-1] = '\0';
        return strcmp(v->value, value + 1) == 0;
    }
    return atof(v->value) == atof(value);
}

void execute_block_range(char **lines, int start, int end);

void execute_lines(char **lines, int count) {
    for (int i = 0; i < count; i++) {
        if (strlen(lines[i]) == 0 || strncmp(lines[i], "comment//", 9) == 0)
            continue;

        int indent = get_indent_level(lines[i]);
        char *line = lines[i] + indent;

        if (strncmp(line, "set ", 4) == 0) {
            handle_set(line);
        }
        else if (strncmp(line, "message ", 8) == 0) {
            handle_message(line);
        }
        else if (strncmp(line, "if ", 3) == 0 && line[strlen(line) - 1] == ':') {
            int condition = eval_condition(line);
            i++;
            int if_ran = 0;

            // Find the end of the if block
            int block_start = i;
            int block_end = i;
            while (block_end < count && get_indent_level(lines[block_end]) > indent) {
                block_end++;
            }

            if (condition) {
                execute_block_range(lines, block_start, block_end);
                if_ran = 1;
            }

            i = block_end - 1; // Move to last line of block

            // Look for optional else
            if (i + 1 < count) {
                int else_indent = get_indent_level(lines[i + 1]);
                char *next_line = lines[i + 1] + else_indent;
                if (strncmp(next_line, "else:", 5) == 0) {
                    i += 2; // move to block after else:
                    
                    // Find end of else block
                    int else_start = i;
                    int else_end = i;
                    while (else_end < count && get_indent_level(lines[else_end]) > indent) {
                        else_end++;
                    }
                    
                    if (!if_ran) {
                        execute_block_range(lines, else_start, else_end);
                    }
                    
                    i = else_end - 1; // Move to last line of else block
                }
            }
        }
        else if (strncmp(line, "while ", 6) == 0 && line[strlen(line) - 1] == ':') {
            char condition_line[MAX_LINE_LEN];
            strcpy(condition_line, line);
            
            // Find the end of the while block
            int block_start = i + 1;
            int block_end = block_start;
            while (block_end < count && get_indent_level(lines[block_end]) > indent) {
                block_end++;
            }

            // Execute the while loop
            while (eval_condition(condition_line)) {
                execute_block_range(lines, block_start, block_end);
            }

            i = block_end - 1; // Skip the entire while block
        }
    }
}

void execute_block_range(char **lines, int start, int end) {
    execute_lines(&lines[start], end - start);
}

void run_script(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("Cannot open script");
        exit(1);
    }

    char *lines[MAX_BLOCK_LINES];
    char buffer[MAX_BLOCK_LINES][MAX_LINE_LEN];
    int count = 0;

    while (fgets(buffer[count], MAX_LINE_LEN, fp) && count < MAX_BLOCK_LINES) {
        buffer[count][strcspn(buffer[count], "\r\n")] = '\0';
        lines[count] = buffer[count];
        count++;
    }
    fclose(fp);

    execute_lines(lines, count);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s script.eng\n", argv[0]);
        return 1;
    }

    run_script(argv[1]);
    return 0;
}