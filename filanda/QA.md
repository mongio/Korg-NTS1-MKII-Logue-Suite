# Filanda • verifica indipendente di Vera

## Esecuzione riproducibile su Linux

Dalla cartella `filanda/`, con GCC e la cartella sdk, eseguire le seguenti istruzioni. Il secondo eseguibile collega le callback effettive di Filanda a un descrittore locale simulato.

```bash
g++ -std=c++11 -O2 qa.cpp -o qa
./qa
gcc -std=c11 -D__osc_api_h -D__float_math_h -Isdk/common -c header.c -o header_native.o
g++ -std=c++11 -O1 -g -D__osc_api_h -D__float_math_h -Isdk/common -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie edge.cpp header_native.o -o edge
ASAN_OPTIONS=detect_leaks=0 ./edge
```

## Cosa verificano le prove

- `qa.cpp` misura gli spettri ai confini dei tre registri, sei note tenute, il rilascio di una nota interna, legato, code, note ribattute, bend centrato e alle due estremità, variazioni pseudo-casuali, picco e silenzio dopo il panico.
- `edge.cpp` verifica gli ingressi scorretti alle callback, l'equivalenza tra velocity zero e Note Off, il furto della voce più vecchia, la priorità di riuso delle code, i rilasci tardivi e fuori ordine, il riavvio e la tenuta sotto 32.768 blocchi di automazioni estreme. Alterna i due estremi del bend e dei parametri, percorre tutte le note da 0 a 127 e varia la dimensione dei blocchi da 0 a 64 campioni. Controlla memoria, finitezza, picchi e campioni sentinella.

## Limiti e rischi da verificare sullo strumento

Una singola altezza occupa una voce. Se due tracce sovrappongono la stessa nota, il primo rilascio può troncare la seconda. Una voce sottratta alla settima nota non rientra spontaneamente. Un evento di rilascio perso a monte può lasciare una nota attiva. Provare quindi il panico, lo Stop durante il legato e il cambio di programma con pedale abbassato.

Il registro 4′ si attenua negli acuti estremi per limitare le componenti sopra Nyquist. Le variazioni a gradino del bend e i cambi improvvisi di accordo vanno ascoltati per individuare scatti udibili. Il silenzio immediato in caso di panico può generare un clic. Le prove numeriche non valutano la qualità percepita né la corrispondenza sonora con un esemplare Farfisa.

Le prove coprono le callback ricevute dall'OSC. Restano da verificare il flusso MIDI fisico e USB, CC64, CC120, CC123, il filtro di canale, le note sovrapposte inoltrate da MTXT-1, il VCA esterno, il budget di calcolo e il comportamento durante le interruzioni sul processore ARM. Consultare MIDI.md per i gesti da eseguire. Questi risultati non costituiscono una certificazione MIDI.

## Esito in ambiente Linux

Entrambe le suite si sono concluse con zero errori. Picco assoluto 0,9728744 nella suite DSP e 0,4930888 nella variazione estrema delle callback. In questa seconda prova il salto massimo tra campioni contigui è 0,0548258. AddressSanitizer e UndefinedBehaviorSanitizer non hanno segnalato accessi illegittimi o operazioni non definite. Il controllo separato delle perdite di memoria è stato disabilitato perché il runtime di LeakSanitizer non funziona sotto tracciamento in questo ambiente.

## Aggiornamento del 25 dicembre 2026

Maurizio ha confermato il collaudo sul NTS-1 mkII fisico. I singoli casi di stress e di compliance elencati sopra restano prove ulteriori da documentare; non costituiscono una certificazione MIDI.
