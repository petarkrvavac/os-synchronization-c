#include <stdio.h>      // Za printf
#include <stdlib.h>     // Za exit, malloc i ostale funkcije
#include <unistd.h>     // Za fork, usleep, sleep
#include <semaphore.h>  // Za semafore
#include <fcntl.h>      // Za O_CREAT, O_* flagove za semafore
#include <sys/mman.h>   // Za dijeljenu memoriju
#include <sys/wait.h>   // Za wait funkciju

#define N 3     // Broj dostupnih mjesta na vrtuljku
#define M 18    // Broj posjetitelja

// Imena semafora (globalno definirana da bi ih više procesa moglo otvarati)
#define SEM_MJESTA "/sem_mjesta"  // Semafor koji prati slobodna mjesta na vrtuljku
#define SEM_SIDJI  "/sem_sidji"   // Semafor kojim vrtuljak signalizira posjetiteljima da siđu
#define SEM_MUTEX  "/sem_mutex"   // Semafor za međusobno isključivanje (kritična sekcija)

// Funkcija za POSJETITELJA
void posjetitelj(int id, int* voznja_u_tijeku, int* preostalo_posjetitelja) {
    // Otvaranje semafora koje je glavni proces već stvorio
    sem_t* mjesta = sem_open(SEM_MJESTA, 0);
    sem_t* sidji = sem_open(SEM_SIDJI, 0);
    sem_t* mutex = sem_open(SEM_MUTEX, 0);

    while (1) {
        sem_wait(mutex);  // Zaključavanje pristupa dijeljenim varijablama

        if (*voznja_u_tijeku == 0) {  // Provjeri je li vožnja trenutno zaustavljena
            if (sem_trywait(mjesta) == 0) {  // Pokušaj zauzeti slobodno mjesto (bez blokiranja)
                printf("Posjetitelj %d je sjeo.\n", id);
                sem_post(mutex);  // Oslobodi pristup dijeljenim podacima

                sem_wait(sidji);  // Čekaj signal od vrtuljka da je vožnja gotova
                printf("Posjetitelj %d silazi.\n", id);

                sem_wait(mutex);  // Ponovno zaključa pristup za smanjenje broja preostalih
                (*preostalo_posjetitelja)--;  // Jedan manje posjetitelj
                sem_post(mutex);  // Oslobađa (otključava) mutex semafor kako bi drugi procesi mogli pristupiti dijeljenim podacima

                exit(0);  // Posjetitelj završava svoj proces
            }
        }

        sem_post(mutex);      // Oslobađanje mutexa ako se ništa nije dogodilo
        usleep(100000);       // Kratka pauza prije pokušaja ponovo
    }
}

// Funkcija za VRTULJAK
void vrtuljak(int* voznja_u_tijeku, int* preostalo_posjetitelja) {
    // Otvaranje postojećih semafora
    sem_t* mjesta = sem_open(SEM_MJESTA, 0);
    sem_t* sidji = sem_open(SEM_SIDJI, 0);
    sem_t* mutex = sem_open(SEM_MUTEX, 0);

    while (1) {
        // Provjeri je li preostalo još posjetitelja
        sem_wait(mutex);
        int gotovi = (*preostalo_posjetitelja == 0);
        sem_post(mutex);
        if (gotovi) break;

        // Čekaj dok se vrtuljak ne napuni (nema slobodnih mjesta)
        int slobodno;
        do {
            sem_getvalue(mjesta, &slobodno);  // Provjeri koliko je još slobodnih mjesta
            sleep(1);  // Pričekaj

            // Provjeri ponovno ima li još posjetitelja
            sem_wait(mutex);
            gotovi = (*preostalo_posjetitelja == 0);
            sem_post(mutex);
            if (gotovi) break;
        } while (slobodno > 0);  // Ponavljaj dok se sva mjesta ne popune

        if (gotovi) break;

        // Pokreni vožnju
        sem_wait(mutex);
        *voznja_u_tijeku = 1;  // Postavi da je vožnja u tijeku
        sem_post(mutex);

        printf("\nVrtuljak se pokreće!\n");
        sleep(3);  // Trajanje vožnje
        printf("Vrtuljak se zaustavlja.\n");

        sem_wait(mutex);
        *voznja_u_tijeku = 0;  // Vožnja je završena
        sem_post(mutex);

        // Omogući posjetiteljima da siđu i oslobodi mjesta
        for (int i = 0; i < N; i++) {
            sem_post(sidji);   // Pošalji signal da posjetitelj može sići
            sem_post(mjesta);  // Oslobodi mjesto
        }

        sleep(1);  // Pauza između vožnji
    }

    printf("Vrtuljak završava s radom.\n");
    exit(0);
}

// GLAVNA FUNKCIJA
int main() {
    // Kreiraj dijeljenu memoriju za kontrolne varijable
    int* voznja_u_tijeku = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,   //NULL (sustav sam odredi adresu), sizeof(int) alocira prostor za 1 int
                                 MAP_SHARED | MAP_ANONYMOUS, -1, 0); // PROT_READ | PROT_WRITE omogućava čitanje i pisanje, MAP_SHARED dijeli memoriju između procesa
    *voznja_u_tijeku = 0;  // Vožnja nije u tijeku na početku

    int* preostalo_posjetitelja = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                                        MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    *preostalo_posjetitelja = M;  // Ukupan broj posjetitelja

    // Očisti eventualne stare semafore
    sem_unlink(SEM_MJESTA);
    sem_unlink(SEM_SIDJI);
    sem_unlink(SEM_MUTEX);

    // Inicijalizacija semafora
    sem_t* mjesta = sem_open(SEM_MJESTA, O_CREAT, 0644, N);  // Početno N slobodnih mjesta
    sem_t* sidji  = sem_open(SEM_SIDJI,  O_CREAT, 0644, 0);  // Nitko još ne smije sići
    sem_t* mutex  = sem_open(SEM_MUTEX, O_CREAT, 0644, 1);  // Mutex za pristup varijablama

    // Stvori proces vrtuljka
    if (fork() == 0) {
        vrtuljak(voznja_u_tijeku, preostalo_posjetitelja);
    }

    // Stvori M procesa posjetitelja
    for (int i = 0; i < M; i++) {
        if (fork() == 0) {
            posjetitelj(i + 1, voznja_u_tijeku, preostalo_posjetitelja);
        }
        usleep(150000);  // Pauza između pokretanja posjetitelja
    }

    // Čekaj sve child procese (vrtuljak + svi posjetitelji)
    for (int i = 0; i < M + 1; i++) {
        wait(NULL);
    }

    // Očisti semafore i dijeljenu memoriju
    sem_unlink(SEM_MJESTA);
    sem_unlink(SEM_SIDJI);
    sem_unlink(SEM_MUTEX);
    munmap(voznja_u_tijeku, sizeof(int));
    munmap(preostalo_posjetitelja, sizeof(int));

    return 0;
}
