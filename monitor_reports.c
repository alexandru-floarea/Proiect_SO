#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>

// Variabila globala pentru a tine programul pornit
volatile sig_atomic_t keep_running = 1;

// Handler pentru CTRL+C (SIGINT)
void handle_sigint(int sig) {
    keep_running = 0; // Oprim bucla cand primim semnalul
}

// Handler pentru semnalul trimis de city_manager (SIGUSR1)
void handle_sigusr1(int sig) {
    // In handlere de semnale e periculos sa folosim printf, write e mult mai sigur
    const char *msg = "\n[Monitor] Notificare: Un nou raport a fost adaugat intr-un district!\n";
    write(STDOUT_FILENO, msg, strlen(msg));
}

int main() {
    struct sigaction sa_int, sa_usr1;

    // Configuram prinderea SIGINT (CTRL+C)
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    sigaction(SIGINT, &sa_int, NULL);

    // Configuram prinderea SIGUSR1
    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;
    sigaction(SIGUSR1, &sa_usr1, NULL);

    // Cream fisierul ascuns si salvam PID-ul
    int fd = open(".monitor_pid", O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd < 0) {
        printf("Eroare la crearea .monitor_pid\n");
        return 1;
    }
    char pid_str[32];
    snprintf(pid_str, sizeof(pid_str), "%d\n", getpid());
    write(fd, pid_str, strlen(pid_str));
    close(fd);

    printf("Monitorul a pornit cu PID-ul %d. Astept notificari...\n", getpid());

    // Bucla infinita care doar "doarme" pana la un semnal
    while (keep_running) {
        pause(); 
    }

    // Aici ajungem doar dupa ce am apasat CTRL+C (SIGINT)
    printf("\n[Monitor] Am primit SIGINT. Sterg fisierul de PID si ma inchid...\n");
    unlink(".monitor_pid"); // Stergem fisierul
    return 0;
}