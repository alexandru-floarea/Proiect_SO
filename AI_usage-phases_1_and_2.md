# Raport utilizare AI - Faza 1 si 2

**Tool folosit:** Gemini

### Faza 1: Filtrarea
**Ce am cerut:** Am avut nevoie de o baza de plecare pentru a face parse_condition si match_condition lucrand cu strtok si string-uri.
**Ce am modificat:** AI-ul incerca sa faca "atoi" pe string-uri (pe category). Am adaptat codul manual sa diferentieze: facem "atoi" doar pentru field-ul "severity", altfel comparam string-urile cu "strcmp".
**Ce am invatat:** Am inteles cum "taie" strtok string-ul si cum sa fiu mult mai atent cu conversia tipurilor in C inainte de a compila cod sugerat automat.

### Faza 2: Procese si Semnale
**Ce am cerut:** 1. Am cerut un exemplu despre cum se foloseste functia sigaction in loc de signal(), asa cum impunea restrictia.
2. Am intrebat cum se leaga fork() de familia exec() pentru a rula comanda "rm -rf" fara sa distrug procesul principal.
**Ce am modificat:** Am inclus in functia de adaugare a raportului logica de extragere a PID-ului din fisierul .monitor_pid si aplicarea functiei kill(pid, SIGUSR1), pe care apoi o verific ca sa loghez corect in fisierul districtului starea notificarii.
**Ce am invatat:** Am invatat ca execlp "inghite" procesul copil si nu se mai intoarce in programul de C, de aceea e obligatoriu sa folosesc fork() inainte si wait() in parinte. De asemenea, in handler-ele de semnale e periculos sa folosim functii complexe ca printf, asa ca am folosit functia write direct pe descriptor.