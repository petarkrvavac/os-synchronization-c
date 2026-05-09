#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define N 5  // Broj filozofa (i vilica)

// Stanja filozofa: 0 = misli, 1 = gladan, 2 = jede
enum {MISLI, GLADAN, JEDE};

pthread_mutex_t monitor = PTHREAD_MUTEX_INITIALIZER;  // Mutex za osiguranje pristupa zajedničkim resursima
pthread_cond_t red[N];  // Uvjetne varijable za svaki filozof
int filozof[N];         // Stanje filozofa: MISLI, GLADAN, JEDE
int vilica[N];          // Stanje vilice: 1 = dostupna, 0 = zauzeta

// Funkcija koja ispisuje trenutno stanje svih filozofa
void ispiši_stanje() {
    printf("Stanje filozofa: ");
    for (int i = 0; i < N; i++) {
        if (filozof[i] == MISLI) printf("O ");  // Filozof razmišlja
        else if (filozof[i] == GLADAN) printf("o ");  // Filozof je gladan
        else if (filozof[i] == JEDE) printf("X ");  // Filozof jede
    }
    printf("\n");
    fflush(stdout);
}

// Funkcija koja simulira razmišljanje filozofa
void misliti() {
    sleep(3);  // Filozof razmišlja (spava 3 sekunde)
}

// Funkcija koja simulira jelo filozofa
void jesti(int n) {
    pthread_mutex_lock(&monitor);  // Zaključaj pristup zajedničkim resursima

    filozof[n] = GLADAN;  // Filozof je postao gladan
    ispiši_stanje();  // Ispisivanje stanja svih filozofa

    // Filozof čeka dok obje vilice nisu dostupne
    while (vilica[n] == 0 || vilica[(n + 1) % N] == 0) {
        pthread_cond_wait(&red[n], &monitor);  // Čeka dok ne postanu dostupne vilice
    }

    // Uzimanje vilica
    vilica[n] = 0;  // Zauzmi vilicu n
    vilica[(n + 1) % N] = 0;  // Zauzmi vilicu n+1 (s drugog kraja stola)
    filozof[n] = JEDE;  // Filozof sada jede
    ispiši_stanje();  // Ispisivanje stanja svih filozofa

    pthread_mutex_unlock(&monitor);  // Oslobodi mutex (pristup resursima)

    sleep(2);  // Filozof jede (spava 2 sekunde)
}

// Funkcija koja simulira puštanje vilica od strane filozofa
void pusti_vilice(int n) {
    pthread_mutex_lock(&monitor);  // Zaključaj pristup zajedničkim resursima

    filozof[n] = MISLI;  // Filozof završava s jelom i počinje razmišljati
    vilica[n] = 1;  // Vraća vilicu n
    vilica[(n + 1) % N] = 1;  // Vraća vilicu n+1

    // Obavještava susjedne filozofe da mogu uzeti vilice
    pthread_cond_signal(&red[(n + N - 1) % N]);  // Obavještava prethodnog filozofa
    pthread_cond_signal(&red[(n + 1) % N]);  // Obavještava sljedećeg filozofa

    ispiši_stanje();  // Ispisivanje stanja svih filozofa

    pthread_mutex_unlock(&monitor);  // Oslobodi mutex (pristup resursima)
}

// Funkcija koja simulira ponašanje svakog filozofa kao dretve
void* filozof_dretva(void* arg) {
    int i = *(int*)arg;  // Identifikator filozofa
    free(arg);  // Osiguraj da oslobodimo memoriju koja je alocirana za identifikator

    while (1) {
        misliti();  // Filozof razmišlja
        jesti(i);  // Filozof postaje gladan i pokušava jesti
        pusti_vilice(i);  // Filozof završava s jelom i pušta vilice
    }

    return NULL;
}

int main() {
    pthread_t dretve[N];  // N dretvi, po jedna za svakog filozofa

    // Inicijalizacija stanja filozofa i vilica
    for (int i = 0; i < N; i++) {
        filozof[i] = MISLI;  // Filozofi počinju razmišljati
        vilica[i] = 1;  // Sve vilice su početno dostupne
        pthread_cond_init(&red[i], NULL);  // Inicijaliziraj uvjetnu varijablu za svakog filozofa
    }

    // Kreiraj dretve za sve filozofe
    for (int i = 0; i < N; i++) {
        int* id = malloc(sizeof(int));  // Alociraj memoriju za identifikator filozofa
        *id = i;  // Postavi identifikator filozofa
        pthread_create(&dretve[i], NULL, filozof_dretva, id);  // Kreiraj dretvu
    }   // id dretve, atributi za dretvu, funkcija koja se poziva i argument koji se prosljeđuje funkciji

    // Čekaj da sve dretve završe
    for (int i = 0; i < N; i++) {
        pthread_join(dretve[i], NULL);  // Čekaj da se svaka dretva završi
    }

    return 0;  // Završi program
}
