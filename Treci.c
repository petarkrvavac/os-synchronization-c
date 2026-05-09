#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// Deklaracija globalnih varijabli
int *ULAZ, *BROJ, *REZ;
int brSt, brDr;  // broj stolova (brSt) i broj dretvi (brDr)
pthread_t *dretve;  // niz dretvi

// Funkcija koja vraća najveći broj koji je trenutno u BROJ
int max_broj() {
    int max = 0;
    for (int i = 0; i < brDr; i++) {
        if (BROJ[i] > max)
            max = BROJ[i];
    }
    return max;
}

// Funkcija koja omogućuje dretvi i da uđe u kritični odsječek
void udji_u_kriticni_odsjecak(int i) {
    ULAZ[i] = 1;  // označi da dretva i želi ući u kritični odsječek
    BROJ[i] = max_broj() + 1;  // postavlja svoj broj na najveći broj + 1
    ULAZ[i] = 0;  // prestaje označavati da želi ući

    // Čeka dok ostale dretve ne završe postavljanje svojih brojeva
    for (int j = 0; j < brDr; j++) {
        while (ULAZ[j]) {}  // čekaj da dretva j završi s postavljanjem svog BROJ
        while (BROJ[j] != 0 &&  // čekaj da dretva j završi
              (BROJ[j] < BROJ[i] || (BROJ[j] == BROJ[i] && j < i))) {
            // čekaj jer dretva j ima prioritet
        }
    }
}

// Funkcija koja omogućuje dretvi da izađe iz kritičnog odsječka
void izadji_iz_kriticnog_odsjecka(int i) {
    BROJ[i] = 0;  // postavi BROJ dretve i na 0, označava da je izašla iz kritičnog odsječka
}

// Funkcija koja provjerava je li svi stolovi zauzeti
int sve_zauzeto() {
    for (int i = 0; i < brSt; i++) {
        if (REZ[i] == -1)  // ako postoji stol koji nije zauzet
            return 0;
    }
    return 1;  // svi stolovi su zauzeti
}

// Funkcija koja ispisuje trenutno stanje rezervacija
void ispisi_stanje() {
    for (int i = 0; i < brSt; i++) {
        if (REZ[i] == -1)
            printf("-");  // ako je stol slobodan, ispisuje '-'
        else
            printf("%d", REZ[i] + 1);  // ispisuje broj dretve koja je zauzela stol
    }
    printf("\n");
}

// Funkcija koja simulira rezervaciju stola za dretvu
void *rezervacija(void *arg) {
    int id = *((int *)arg);  // ID dretve koji se prosljeđuje kroz argument
    free(arg);

    while (1) {
        sleep(1);  // pauza prije nove pokušane rezervacije

        // Ako su svi stolovi zauzeti, prekida
        if (sve_zauzeto())
            break;

        // Odabir stola za rezervaciju
        int stol = rand() % brSt;
        printf("Dretva %d: odabirem stol %d\n", id + 1, stol + 1);
        fflush(stdout);

        // Pokušaj ulaska u kritični odsječak
        udji_u_kriticni_odsjecak(id);

        // Ako je stol slobodan, rezervira ga
        if (REZ[stol] == -1) {
            REZ[stol] = id;
            printf("Dretva %d: rezerviram stol %d, stanje:\n", id + 1, stol + 1);
        } else {
            printf("Dretva %d: neuspjela rezervacija stola %d, stanje:\n", id + 1, stol + 1);
        }

        // Ispisuje trenutno stanje stolova
        ispisi_stanje();
        // Izađe iz kritičnog odsječka
        izadji_iz_kriticnog_odsjecka(id);
    }

    pthread_exit(NULL);  // završava dretvu
}

// Glavna funkcija koja inicijalizira i pokreće dretve
int main(int argc, char *argv[]) {
    // Provjera ispravnosti broja argumenata
    if (argc != 3) {
        printf("Upotreba: %s <broj_dretvi> <broj_stolova>\n", argv[0]);
        return 1;
    }

    // Inicijalizacija broja dretvi i stolova prema argumentima
    brDr = atoi(argv[1]);
    brSt = atoi(argv[2]);

    // Alociranje memorije za zajedničke varijable
    ULAZ = calloc(brDr, sizeof(int));  // ulazna vrata za dretve
    BROJ = calloc(brDr, sizeof(int));  // brojevi dretvi za međusobno isključivanje
    REZ  = malloc(brSt * sizeof(int));  // stanje stolova
    dretve = malloc(brDr * sizeof(pthread_t));  // niz dretvi

    // Inicijalizacija stolova (svi su slobodni)
    for (int i = 0; i < brSt; i++)
        REZ[i] = -1;

    srand(time(NULL));  // inicijalizacija generatora slučajnih brojeva

    // Kreiranje dretvi
    for (int i = 0; i < brDr; i++) {
        int *id = malloc(sizeof(int));
        *id = i;
        pthread_create(&dretve[i], NULL, rezervacija, id);  // kreira dretvu za rezervaciju
    }

    // Čekanje da sve dretve završe
    for (int i = 0; i < brDr; i++) {
        pthread_join(dretve[i], NULL);  // čeka da dretva završi
    }

    // Oslobađanje zauzete memorije
    free(ULAZ);
    free(BROJ);
    free(REZ);
    free(dretve);

    return 0;
}
