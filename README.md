# Operacijski sustavi - zadaci

Ovaj repozitorij sadrži pet C programa iz kolegija Operacijski sustavi. Programi demonstriraju rad sa signalima, procesima, dretvama, dijeljenom memorijom, semaforima i klasičnim sinkronizacijskim problemima.

## Sadržaj

| Datoteka | Tema | Što program demonstrira | Pokretanje |
| --- | --- | --- | --- |
| `Prvi.c` | Signali i nastavak obrade | Računa kvadrate brojeva, zapisuje ih u `obrada.txt` i koristi `status.txt` za nastavak rada nakon prekida. | `./Prvi` |
| `Drugi.c` | Kritični odsječak procesa | Koristi `fork`, SysV dijeljenu memoriju i aktivno čekanje s varijablama `PRAVO` i `ZASTAVICA`. | `./Drugi` |
| `Treci.c` | Lamportov bakery algoritam | Više dretvi simulira rezervaciju stolova uz međusobno isključivanje. | `./Treci <broj_dretvi> <broj_stolova>` |
| `Cetvrti.c` | Semafori i vrtuljak | Simulira vrtuljak s procesima, `mmap` dijeljenom memorijom i POSIX imenovanim semaforima. | `./Cetvrti` |
| `Peti.c` | Problem filozofa | Rješava problem filozofa pomoću `pthread` mutexa i uvjetnih varijabli. | `./Peti` |

## Preduvjeti

Programi koriste POSIX funkcije, pa ih je najjednostavnije pokretati na Linuxu ili kroz WSL na Windowsu.

Potrebno je imati:

- `gcc`
- POSIX okruženje
- podršku za dretve i semafore

## Kompajliranje

Pokreni sljedeće naredbe u direktoriju projekta:

```bash
gcc Prvi.c -o Prvi -lm
gcc Drugi.c -o Drugi
gcc Treci.c -o Treci -pthread
gcc Cetvrti.c -o Cetvrti
gcc Peti.c -o Peti -pthread
```

`Prvi.c` koristi funkciju `sqrt`, zato se pri kompajliranju dodaje `-lm` za matematičku biblioteku. `Treci.c` i `Peti.c` koriste POSIX dretve (`pthread`), pa se kompajliraju s opcijom `-pthread`.

## Pokretanje

### Prvi zadatak

Prije prvog pokretanja lokalno napravi datoteke `status.txt` i `obrada.txt`:

```bash
echo 0 > status.txt
touch obrada.txt
./Prvi
```

Korisni signali:

```bash
kill -USR1 <pid>   # ispisuje trenutni broj u obradi
kill -TERM <pid>   # sprema trenutni broj u status.txt i prekida program
```

`Ctrl+C` prekida program bez spremanja trenutnog broja u `status.txt`.

### Drugi zadatak

```bash
./Drugi
```

Program stvara dva procesa i ispisuje ulaske u kritični odsječak.

### Treći zadatak

```bash
./Treci 5 10
```

Prvi argument je broj dretvi, a drugi broj stolova.

### Četvrti zadatak

```bash
./Cetvrti
```

Program simulira posjetitelje i vrtuljak. Koristi imenovane semafore i sam ih čisti pri normalnom završetku.

### Peti zadatak

```bash
./Peti
```

Program radi u beskonačnoj petlji i prikazuje stanja filozofa:

- `O` - filozof misli
- `o` - filozof je gladan
- `X` - filozof jede

Prekida se s `Ctrl+C`.
