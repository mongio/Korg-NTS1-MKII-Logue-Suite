# Filanda • Verifica MIDI di Nadia e Milo

Nadia verifica il protocollo e il collegamento al runtime. Milo valuta l'esecuzione con tastiera, pedale e sequencer. Vera ripete le prove in modo indipendente. Questa scheda distingue il modello DSP dalle prove ancora da eseguire sul dispositivo.

## Dove arriva il MIDI

MTXT-1 gestisce le porte, il canale, i messaggi MIDI e gli eventuali filtri prima di chiamare l'unità. Filanda riceve eventi già interpretati, privi di canale. L'OSC non assegna CC proprietari, non riceve direttamente SysEx o messaggi di trasporto e non implementa MPE. Pressione di canale, aftertouch polifonico e tempo sono ignorati. Il parametro SUSt determina la durata della coda del singolo tasto. Il pedale CC64 dipende invece dalla gestione delle note da parte dell'host.

La callback di nota usa la stessa intensità per tutte le velocity positive. Velocity zero equivale al rilascio. Una nota ripetuta usa la sua voce esistente. Il bend agisce globalmente su tutte le voci, con centro 8192 ed escursione fissa di circa ±2 semitoni. La callback di spegnimento collettivo azzera subito anche le code. Non si può dedurre da questo come l'host tratti i diversi messaggi di canale.

## Prove specifiche sullo strumento, da documentare

Iniziare a volume contenuto. Disattivare ARP, SEQ, effetti e modulazioni. Scegliere filtro passante e inviluppo esterno aperto se disponibile. Collegare un solo ingresso alla volta. Ripetere via USB e MIDI fisico. Registrare versione MTXT-1, porta, canale e risultato di ciascuna prova.

| Prova | Gesto e criterio di ascolto |
|---|---|
| Canale | Inviare 60 sul canale impostato e poi su un altro. Verificare che il comportamento corrisponda alle impostazioni dell'host, inclusa l'eventuale modalità Omni. |
| Rilascio | Con SUSt a 0 alternare Note Off esplicito e Note On con velocity zero. Entrambi devono lasciare decadere la nota. Ripetere rapidamente 60 e verificare il silenzio finale. |
| Legato | Tenere 50, 57, 60, 64, 65. Lasciare 50, 64, 65 e aggiungere 46, 53, 62 mantenendo 57 e 60. Con AttA alto il La e il Do devono proseguire senza un nuovo attacco comune. |
| Sei voci | Suonare 48, 51, 53, 55, 57, 59. Rilasciare solo 55 e ascoltare le altre cinque. Ripristinare 55, aggiungere 62 e verificare il furto della voce più vecchia. Rilasciare tutto e ascoltare la coda. |
| Bend | Sul registro 8′ tenere 69 e provare 0, 8192 e 16383. Attesi circa 392, 440 e 494 Hz, con oscillazioni dell'ensemble. Ripetere con un accordo. |
| Pedale | Con SUSt basso inviare CC64 a 127, rilasciare un accordo, poi inviare CC64 a 0. Annotare se l'host trattiene le note e se il rilascio finale funziona. Ripetere con note ribattute. |
| Arresto | Con pedale sollevato provare separatamente CC123 e CC120. Annotare se l'host rilascia gli eventi o invoca il silenzio immediato. Controllare che la nota successiva parta regolarmente. |
| Sequencer | Provare sequenze con gate brevi e sovrapposti, poi Stop a metà di una nota legata. Verificare le terminazioni inviate dal sequencer. Uno Stop da solo non garantisce il rilascio. Provare cambio OSC e rientro. |

Se un accordo si interrompe, ripetere la prova con l'inviluppo esterno aperto e confrontare gli eventi MIDI trasmessi. Distinguere il taglio del VCA dell'host da un rilascio interno del DSP.

**Aggiornamento 25 dicembre 2026:** collaudo su NTS-1 mkII reale confermato da Maurizio; non è riportato un esito separato per tutte le prove della tabella.
