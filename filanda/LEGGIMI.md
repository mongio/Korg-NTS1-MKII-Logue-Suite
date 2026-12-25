# FILANDA 0.1.0 • Mario Texture Lab
Unità OSC per NTS-1 digital kit mkII / MTXT-1. Prima versione 0.1.0, collaudata su NTS-1 mkII reale da Maurizio (conferma del 25 dicembre 2026). I singoli casi limite MIDI, il carico CPU e il confronto A/B con il Soundmaker originale non sono certificati. Conserva Seta e Vela come unità separate. Il nome Filanda e le sigle sono di Iris.

## Prima prova
Con lo strumento in modalità normale, salva le unità presenti e importa [filanda.nts1mkiiunit](../unita/filanda.nts1mkiiunit) in uno slot OSC libero del Librarian per mkII. Trasferisci l’unità e seleziona FILANDA. Parti a volume basso. Spegni ARP, SEQ, MOD, DELAY e REVERB. Seleziona un filtro passante o aperto, EG aperto se disponibile, altrimenti con sustain e rilascio sufficienti. Prova con una tastiera MIDI. Non occorre caricare un VSB.

| Comando | Valore iniziale | Uso |
|---|---:|---|
| A · rEG | 512 | 0–340 per 8′, 341–682 per entrambi, 683–1023 per 4′. Diciture richieste al display 8, 8-4, 4. |
| B · brit | 550 | 0–1023. Aumenta la risonanza intorno a 3 kHz dopo l’ensemble. |
| AttA | 20 | 0–100. Crescita comune dal primo tasto. Le note successive in legato non la fanno ripartire. |
| SUSt | 40 | 0–100. Coda individuale dopo il rilascio. |
| VoL | 85 | 0–100. Livello finale. A zero esclude entrambi i registri. |

Gli ultimi tre parametri sono nel menu OSC. Per una prova lenta usa entrambi i registri, brit 450, AttA 55, SUSt 55. Per sentire il rilascio delle singole note porta AttA e SUSt a zero. Il selettore a tre zone sostituisce i due interruttori originali. Il passaggio è smussato in circa 15 ms.

## Ascolto
La demo Filanda.wav, non inclusa in questo repository, è una simulazione diretta del DSP mono a 48 kHz, senza effetti esterni. La stessa frase torna a 0, 4 e 8 secondi su 8′, entrambi e 4′. A 12 secondi inizia la progressione. A 15 secondi ascolta il passaggio da Re minore nona a Si bemolle maggiore nona con La e Do tenuti. La normalizzazione è unica per tutta la demo.

## Prova MIDI inclusa
Filanda-test.mid dura 26 secondi sul canale 1 a 120 BPM. Indirizzalo soltanto allo strumento in prova e lascialo terminare per ripristinare bend e pedale. Usa 8′, AttA 15 e SUSt 0. A 0 s sei note, a 2 s esce il Sol, a 4 s le altre cinque con velocity zero. Da 6 a 12 s legato su due accordi. Da 14 a 19 s La con bend al minimo, centro, massimo e centro. Da 21 a 24 s CC64 con rilascio dei tasti a 22 s. Se l’host supporta il pedale l’accordo resta fino a 24 s. Vedi MIDI.md e QA.md per i limiti e le prove ulteriori.

## Criteri del modello
Dodici contatori cromatici liberi con ottave sincrone, rampe PolyBLEP, sei voci con gate individuale e rilascio a due pendenze. Attacco comune trattenuto al rilascio. Tre gruppi prefiltrati alimentano tre ritardi interpolati con clock virtuale 50–75 kHz, modulazioni a 0,6 e 6 Hz distanziate di 120°. Somma mono senza segnale diretto, ricostruzione a 24 dB/ottava e Brilliance a frequenza fissa. Ensemble sempre attivo.

L’architettura deriva dal [manuale di servizio Farfisa Soundmaker](https://analogpolyphonic.com/public/files/farfisa-soundmaker-service-manual-italian.pdf#page=7), pagine 7–11, PA876 e PA934. La taratura dei prefiltri, i gruppi di tastiera, le curve dei tempi, i livelli, il rapporto di modulazione 75/25 e il campo di Q sono stime. Nessun confronto A/B con un originale. Modulazioni di intonazione e portamento dell’host non sono ricavati dal pitch monofonico. L’OSC usa gli eventi di nota e il bend.

## Riproducibilità
Da questa cartella (`filanda/`) su Linux, installa le dipendenze in un ambiente Python dedicato e usa i comandi seguenti. La cartella sdk contiene il sottoinsieme del [logue SDK](https://github.com/korginc/logue-sdk/tree/main/platform/nts-1_mkii) usato per la build. Vedi LICENSE-KORG.txt.

    python -m pip install ziglang==0.13.0 pyelftools unicorn mido
    bash build.sh
    python arm_test.py
    g++ -std=c++11 -O2 demo.cpp -o demo && ./demo
    python midi_test.py

Le istruzioni per i test nativi sono in QA.md. L’emulazione ARM non riproduce il caricatore Korg, gli ingressi fisici, la CPU disponibile o le interruzioni audio del dispositivo. Identificativi locali MTXT e FILA.
