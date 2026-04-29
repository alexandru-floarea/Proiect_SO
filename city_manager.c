#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

// Structura in care tinem datele unui raport
typedef struct {
    int id;
    char inspector[32];
    float lat;
    float lon;
    char category[32];
    int severity;
    time_t timestamp;
    char description[128];
} Report;

// Tinem rolul si userul global ca sa nu le pasam prin toate functiile
char current_role[32];
char current_user[32];

// Transforma bitii de permisiuni in string pt comanda list
void mode_to_string(mode_t mode, char *str) {
    strcpy(str, "---------");
    if (mode & S_IRUSR) str[0] = 'r';
    if (mode & S_IWUSR) str[1] = 'w';
    if (mode & S_IXUSR) str[2] = 'x';
    if (mode & S_IRGRP) str[3] = 'r';
    if (mode & S_IWGRP) str[4] = 'w';
    if (mode & S_IXGRP) str[5] = 'x';
    if (mode & S_IROTH) str[6] = 'r';
    if (mode & S_IWOTH) str[7] = 'w';
    if (mode & S_IXOTH) str[8] = 'x';
}

// Verifica daca userul curent are dreptul cerut (read, write, exec)
int check_permission(mode_t mode, int check_read, int check_write, int check_exec) {
    int is_manager = (strcmp(current_role, "manager") == 0);
    int is_inspector = (strcmp(current_role, "inspector") == 0);

    // La simularea noastra, managerul e owner-ul, iar inspectorii sunt in grup
    if (is_manager) {
        if (check_read && !(mode & S_IRUSR)) return 0;
        if (check_write && !(mode & S_IWUSR)) return 0;
        if (check_exec && !(mode & S_IXUSR)) return 0;
        return 1;
    } else if (is_inspector) {
        if (check_read && !(mode & S_IRGRP)) return 0;
        if (check_write && !(mode & S_IWGRP)) return 0;
        if (check_exec && !(mode & S_IXGRP)) return 0;
        return 1;
    }
    return 0; // caz de siguranta pt roluri gresite
}

// Adauga o intrare in logul districtului
void log_action(const char *district, const char *action) {
    char path[256];
    snprintf(path, sizeof(path), "%s/logged_district", district);
    
    // Verificam daca are voie sa scrie in log
    struct stat st;
    if (stat(path, &st) == 0) {
        if (!check_permission(st.st_mode, 0, 1, 0)) {
            // Doar avertizam, nu dam exit ca sa nu oprim programul degeaba
            printf("Avertisment: Actiunea s-a facut, dar nu ai permisiunea sa scrii in log (doar managerii pot)!\n");
            return; 
        }
    }

    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    
    char log_entry[256];
    snprintf(log_entry, sizeof(log_entry), "%ld\t%s\t%s\t%s\n", time(NULL), current_user, current_role, action);
    write(fd, log_entry, strlen(log_entry));
    close(fd);
}

// Setup-ul initial pentru un district nou
void init_district(const char *district) {
    struct stat st;
    if (stat(district, &st) == -1) {
        mkdir(district, 0750);
        chmod(district, 0750); // suprascriem umask-ul sistemului
        
        char path[256];
        
        // Fisierul de configurare
        snprintf(path, sizeof(path), "%s/district.cfg", district);
        int fd = open(path, O_CREAT | O_WRONLY, 0640);
        write(fd, "1\n", 2);
        close(fd);
        chmod(path, 0640);

        // Fisierul de log
        snprintf(path, sizeof(path), "%s/logged_district", district);
        fd = open(path, O_CREAT | O_WRONLY, 0644);
        close(fd);
        chmod(path, 0644);

        // Fisierul cu rapoartele efective
        snprintf(path, sizeof(path), "%s/reports.dat", district);
        fd = open(path, O_CREAT | O_WRONLY, 0664);
        close(fd);
        chmod(path, 0664); // Foarte important pt accesul inspectorilor la scriere
    }
    
    // Facem si symlink-ul in folderul curent
    char sym_name[256];
    snprintf(sym_name, sizeof(sym_name), "active_reports-%s", district);
    char target[256];
    snprintf(target, sizeof(target), "%s/reports.dat", district);
    symlink(target, sym_name);
}

// AI-generated: Sparge conditia in field, operator si value
int parse_condition(const char *input, char *field, char *op, char *value) {
    char temp[128];
    strncpy(temp, input, sizeof(temp));
    
    char *token1 = strtok(temp, ":");
    char *token2 = strtok(NULL, ":");
    char *token3 = strtok(NULL, "");
    
    if (token1 && token2 && token3) {
        strcpy(field, token1);
        strcpy(op, token2);
        strcpy(value, token3);
        return 1;
    }
    return 0;
}

// AI-generated (adaptat): Verifica daca raportul pica pe conditie
int match_condition(Report *r, const char *field, const char *op, const char *value) {
    int is_match = 0;
    
    // aici a trebuit sa impart manual ca sa stiu pe care fac atoi si pe care strcmp
    if (strcmp(field, "severity") == 0) {
        int v = atoi(value);
        if (strcmp(op, "==") == 0) is_match = (r->severity == v);
        else if (strcmp(op, "!=") == 0) is_match = (r->severity != v);
        else if (strcmp(op, "<") == 0) is_match = (r->severity < v);
        else if (strcmp(op, "<=") == 0) is_match = (r->severity <= v);
        else if (strcmp(op, ">") == 0) is_match = (r->severity > v);
        else if (strcmp(op, ">=") == 0) is_match = (r->severity >= v);
    } else if (strcmp(field, "category") == 0) {
        if (strcmp(op, "==") == 0) is_match = (strcmp(r->category, value) == 0);
        else if (strcmp(op, "!=") == 0) is_match = (strcmp(r->category, value) != 0);
    }
    return is_match;
}

// --- LOGICA PENTRU COMENZI ---

void add_report(const char *district) {
    init_district(district);
    
    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district);

    struct stat st;
    stat(path, &st);
    if (!check_permission(st.st_mode, 0, 1, 0)) {
        printf("Nu ai permisiuni sa adaugi raport (lipsa write)!\n");
        exit(1);
    }

    Report r;
    printf("X: "); scanf("%f", &r.lat);
    printf("Y: "); scanf("%f", &r.lon);
    printf("Category (road/lighting/flooding/other): "); scanf("%31s", r.category);
    printf("Severity level (1/2/3): "); scanf("%d", &r.severity);
    
    // Curatam buffer-ul ca sa nu ne dea skip la fgets
    int c; while ((c = getchar()) != '\n' && c != EOF);
    
    printf("Description: ");
    fgets(r.description, sizeof(r.description), stdin);
    r.description[strcspn(r.description, "\n")] = 0; // Scoatem enter-ul

    r.timestamp = time(NULL);
    strncpy(r.inspector, current_user, 31);
    
    r.id = st.st_size / sizeof(Report) + 1;

    int fd = open(path, O_WRONLY | O_APPEND);
    write(fd, &r, sizeof(Report));
    close(fd);
    
    log_action(district, "add");
}

void list_reports(const char *district) {
    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district);

    struct stat st;
    if (stat(path, &st) == -1) {
        printf("Districtul %s nu exista.\n", district);
        return;
    }

    if (!check_permission(st.st_mode, 1, 0, 0)) {
        printf("Nu ai permisiuni sa citesti rapoartele!\n");
        exit(1);
    }

    char perms[10];
    mode_to_string(st.st_mode, perms);
    printf("File info: size=%ld bytes, perms=%s\n", st.st_size, perms);

    int fd = open(path, O_RDONLY);
    Report r;
    while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
        printf("ID: %d | Cat: %s | Sev: %d | User: %s\n", r.id, r.category, r.severity, r.inspector);
    }
    close(fd);
    log_action(district, "list");
}

void view_report(const char *district, int report_id) {
    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district);
    
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        printf("Nu am putut deschide fisierul de rapoarte.\n");
        return;
    }

    Report r;
    int found = 0;
    while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
        if (r.id == report_id) {
            printf("--- Detalii Raport %d ---\n", r.id);
            printf("Inspector: %s\n", r.inspector);
            printf("Coordonate: X=%.2f, Y=%.2f\n", r.lat, r.lon);
            printf("Categorie: %s\n", r.category);
            printf("Severitate: %d\n", r.severity);
            printf("Descriere: %s\n", r.description);
            
            // Formatam timpul ca sa arate ok
            struct tm *tm_info = localtime(&r.timestamp);
            char time_buf[26];
            strftime(time_buf, 26, "%Y-%m-%d %H:%M:%S", tm_info);
            printf("Data: %s\n", time_buf);
            printf("------------------------\n");
            
            found = 1;
            break;
        }
    }
    
    if (!found) printf("Raportul cu ID %d nu a fost gasit.\n", report_id);
    close(fd);
    log_action(district, "view");
}

void remove_report(const char *district, int report_id) {
    if (strcmp(current_role, "manager") != 0) {
        printf("Eroare: Doar managerii pot sterge rapoarte!\n");
        exit(1);
    }

    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district);
    
    int fd = open(path, O_RDWR);
    if (fd < 0) return;

    struct stat st;
    stat(path, &st);
    int total_records = st.st_size / sizeof(Report);
    
    Report r;
    int found_index = -1;
    
    // Cautam intai indexul raportului in fisier
    for (int i = 0; i < total_records; i++) {
        read(fd, &r, sizeof(Report));
        if (r.id == report_id) {
            found_index = i;
            break;
        }
    }

    if (found_index != -1) {
        // Shiftam rapoartele din dreapta la stanga
        for (int i = found_index + 1; i < total_records; i++) {
            lseek(fd, i * sizeof(Report), SEEK_SET);
            read(fd, &r, sizeof(Report));
            lseek(fd, (i - 1) * sizeof(Report), SEEK_SET);
            write(fd, &r, sizeof(Report));
        }
        // Taiem dublura de la final
        ftruncate(fd, (total_records - 1) * sizeof(Report));
        printf("Raportul %d a fost sters.\n", report_id);
    } else {
        printf("Raportul nu a fost gasit.\n");
    }

    close(fd);
    log_action(district, "remove_report");
}

void update_threshold(const char *district, int value) {
    if (strcmp(current_role, "manager") != 0) {
        printf("Doar managerii pot actualiza pragul!\n");
        exit(1);
    }

    char path[256];
    snprintf(path, sizeof(path), "%s/district.cfg", district);
    
    struct stat st;
    stat(path, &st);
    
    // Verificam daca permisiunile au ramas 640
    if ((st.st_mode & 0777) != 0640) {
        printf("Eroare: Permisiunile fisierului cfg au fost alterate! Ne asteptam la 640.\n");
        exit(1);
    }

    int fd = open(path, O_WRONLY | O_TRUNC);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d\n", value);
    write(fd, buf, strlen(buf));
    close(fd);
    
    log_action(district, "update_threshold");
}

void filter_reports(const char *district, const char *condition_str) {
    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district);
    
    char field[32], op[5], value[32];
    if (!parse_condition(condition_str, field, op, value)) {
        printf("Format conditie invalid.\n");
        return;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) return;

    Report r;
    while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
        if (match_condition(&r, field, op, value)) {
            printf("MATCH -> ID: %d | Cat: %s | Sev: %d | User: %s\n", r.id, r.category, r.severity, r.inspector);
        }
    }
    close(fd);
    log_action(district, "filter");
}

// Verifica symlink-urile rupte
void check_symlinks() {
    char *sym_name = "active_reports-downtown"; 
    struct stat st;
    if (lstat(sym_name, &st) == 0 && S_ISLNK(st.st_mode)) {
        struct stat target_st;
        if (stat(sym_name, &target_st) != 0) {
            // daca stat esueaza, e un link catre nicaieri (dangling)
            printf("WARNING: Symlink-ul '%s' e dangling!\n", sym_name);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 6) {
        printf("Usage: ./city_manager --role <rol> --user <nume> --<actiune> <district> [args]\n");
        return 1;
    }

    // Salvez rolul si userul
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--role") == 0) strncpy(current_role, argv[++i], 31);
        else if (strcmp(argv[i], "--user") == 0) strncpy(current_user, argv[++i], 31);
    }

    // Rutarea comenzilor
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--add") == 0) {
            add_report(argv[i+1]); break;
        } else if (strcmp(argv[i], "--list") == 0) {
            list_reports(argv[i+1]); break;
        } else if (strcmp(argv[i], "--view") == 0) {
            view_report(argv[i+1], atoi(argv[i+2])); break;
        } else if (strcmp(argv[i], "--remove_report") == 0) {
            remove_report(argv[i+1], atoi(argv[i+2])); break;
        } else if (strcmp(argv[i], "--update_threshold") == 0) {
            update_threshold(argv[i+1], atoi(argv[i+2])); break;
        } else if (strcmp(argv[i], "--filter") == 0) {
            filter_reports(argv[i+1], argv[i+2]); break;
        }
    }

    check_symlinks();

    return 0;
}
