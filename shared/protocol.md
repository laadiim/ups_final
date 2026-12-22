# Agon – síťový protokol

Verze protokolu: **1**

Tento dokument popisuje komunikaci mezi serverem (`agon-server`, C++) a klientem
(`agon-client`, Godot/C#). Je napsán tak, aby podle něj šlo implementovat alternativního
klienta i server.

**Rozdělení rolí.** Server je jediný, kdo zná a vyhodnocuje pravidla hry. Každý tah
ověří, provede a výsledek rozešle oběma hráčům. Klient pouze zobrazuje stav, posílá, co
chce hráč udělat, a nabízí jen ty tahy, které mu server označil jako platné. Sám žádná
pravidla nepočítá.

---

## Přehled komunikace

Klient a server si vyměňují **textové řádky přes jedno spojení TCP** (§1). Jeden server
obsluhuje mnoho klientů; dva klienti hrají spolu v jedné místnosti. Mezi sebou klienti
nikdy nekomunikují, vše jde přes server.

Zprávy jsou tří druhů:

1. **Požadavek klienta.** Na každý přijde **právě jedna přímá odpověď**: odpověď pro
   úspěch (`OK`, `ROOMS`, `JOINED`, `LEFT`, `WELCOME`, `BYE QUIT`), nebo `FAIL`, nebo
   `ERROR` (§3). Jedinou výjimkou je `PONG`, který je sám odpovědí na `PING`.
2. **Oznámení serveru.** Server je posílá z vlastní iniciativy, když se změní stav: tah
   soupeře, příchod soupeře, výpadek soupeře, konec kola. Klient na ně neodpovídá.
3. **Bloky.** Víceřádková oznámení `SNAPSHOT`, `EVENTS` a `OPTIONS` ohraničená řádky
   `…_BEGIN` a `…_END` (§1). Klient je zpracuje až celé.

**Pořadí.** Přímá odpověď na požadavek přijde vždy **před** oznámeními, která požadavek
vyvolal (např. `OK`, pak `EVENTS`, pak `OPTIONS`). Zprávy na jednom spojení chodí v pořadí,
v jakém je server odeslal (zaručuje TCP).

**Verze stavu.** Bloky a `PICK_TURN` nesou verzi stavu hry `v`. Klient ji opakuje
v každé akci, a server tak pozná akci nad zastaralým stavem (§9.1, `FAIL STALE`).

**Když se nic neděje**, posílá server jednou za 5 s `PING` a klient odpovídá `PONG`
(§4.2). Nic jiného se neposílá.

### Typický průběh

Dva hráči se přihlásí, sejdou se v místnosti a odehrají začátek prvního kola:

```mermaid
sequenceDiagram
    participant A as Klient A (hráč 0)
    participant S as Server
    participant B as Klient B (hráč 1)
    A->>S: HELLO 1 0000000000000000 alice
    S-->>A: WELCOME lobby
    A->>S: CREATE
    S-->>A: JOINED 1 0
    B->>S: HELLO 1 0000000000000000 bob
    S-->>B: WELCOME lobby
    B->>S: LIST
    S-->>B: ROOMS 1,1,waiting,alice
    B->>S: JOIN 1
    S-->>B: JOINED 1 1
    S-->>A: OPPONENT_JOINED bob
    S-->>A: PLAYER 0 alice online, PLAYER 1 bob online
    S-->>B: PLAYER 0 alice online, PLAYER 1 bob online
    S-->>A: PICK_TURN 0 0 (nabídka hrdinů)
    S-->>B: PICK_TURN 0 0 (nabídka hrdinů)
    A->>S: PICK 0 achilles
    S-->>A: OK
    S-->>A: HERO_PICKED 0 achilles, PICK_TURN 1 1 (nabídka)
    S-->>B: HERO_PICKED 0 achilles, PICK_TURN 1 1 (nabídka)
    B->>S: PICK 1 heracles
    S-->>B: OK
    S-->>A: HERO_PICKED 1 heracles, ROUND_START 1 0, SNAPSHOT, EVENTS
    S-->>B: HERO_PICKED 1 heracles, ROUND_START 1 0, SNAPSHOT, EVENTS
    S-->>A: OPTIONS 2
    A->>S: STEP 2 -3,4
    S-->>A: OK
    S-->>A: EVENTS 3, OPTIONS 3
    S-->>B: EVENTS 3
    A->>S: END_TURN 3
    S-->>A: OK
    S-->>A: EVENTS 4
    S-->>B: EVENTS 4, OPTIONS 4
    S->>A: PING
    A-->>S: PONG
```

Úplný zápis jednoho tahu na úrovni řádků je v §15.

### Přehled zpráv

Klient → server:

| Zpráva                         | Kdy (stav, §5.6)          | Odpověď při úspěchu  | Popis |
|--------------------------------|---------------------------|----------------------|-------|
| `HELLO <verze> <otisk> <nick>` | první zpráva spojení      | `WELCOME`            | přihlášení, obnovení relace (§4.1) |
| `PONG`                         | kdykoli po `HELLO`        | –                    | odpověď na `PING` (§4.2) |
| `LIST`                         | lobby                     | `ROOMS`              | seznam místností (§6) |
| `CREATE`                       | lobby                     | `JOINED <id> 0`      | založení místnosti (§6) |
| `JOIN <room_id>`               | lobby                     | `JOINED <id> 1`      | vstup do místnosti (§6) |
| `LEAVE`                        | místnost, hra             | `LEFT`               | odchod z místnosti, ve hře kontumace (§6) |
| `QUIT`                         | kdykoli po `HELLO`        | `BYE QUIT`           | odchod ze serveru, ve hře kontumace (§4.5) |
| `LOCAL`                        | lobby, jen s `--local`    | `JOINED <id> 0`      | lokální hra (§7) |
| `PICK <v> <hero_id>`           | výběr hrdinů, na řadě     | `OK`                 | volba hrdiny (§8) |
| `STEP <v> <hex>`               | kolo, na tahu             | `OK`                 | krok, případně seknutí (§9.4) |
| `PHASE <v> <hex>`              | kolo, na tahu             | `OK`                 | průchod balvanem (§9.4) |
| `ABILITY <v> <hex>`            | kolo, na tahu             | `OK`                 | použití schopnosti (§9.4) |
| `END_TURN <v>`                 | kolo, na tahu             | `OK`                 | konec tahu (§9.4) |
| `TAKE <offer_id> <upgrade_id>` | otevřená nabídka          | `OK`                 | volba vylepšení (§10) |

Server → klient (bez odpovědí `OK`, `FAIL`, `ERROR`):

| Zpráva                                   | Komu         | Popis |
|------------------------------------------|--------------|-------|
| `WELCOME lobby` / `WELCOME game <id> <seat>` | hráč     | přihlášení přijato (§4.1) |
| `BYE <důvod>`                            | hráč         | server ukončuje spojení (§12.3) |
| `PING`                                   | hráč         | udržování spojení (§4.2) |
| `ROOMS <list<room>>`                     | hráč         | seznam místností (§6) |
| `JOINED <room_id> <seat>`, `LEFT`        | hráč         | vstup do místnosti, odchod z ní (§6) |
| `OPPONENT_JOINED <nick>`                 | zakladatel   | do místnosti přišel soupeř (§6) |
| `PLAYER <seat> <nick> <stav>`            | oba          | hráči v místnosti (§8, také v `SNAPSHOT`) |
| `PICK_TURN <v> <seat> <list<hero_id>>`   | oba          | kdo vybírá a z čeho (§8) |
| `HERO_PICKED <seat> <hero_id>`           | oba          | hrdina vybrán (§8) |
| `ROUND_START <kolo> <seat>`              | oba          | začíná kolo (§9.1) |
| blok `SNAPSHOT`                          | oba          | úplný stav hry (§9.1) |
| blok `EVENTS`                            | oba          | změny stavu v pořadí, jak nastaly (§9.2) |
| blok `OPTIONS`                           | hráč na tahu | platné tahy (§9.3) |
| `OFFER <id> <počet> <důvod> <list<upgrade_id>>` | majitel nabídky | nabídka vylepšení (§10) |
| `OPPONENT_CHOOSING <seat>`               | soupeř       | soupeř vybírá vylepšení (§10) |
| `UPGRADE_TAKEN <seat> <upgrade_id>`      | oba          | vylepšení vybráno (§10) |
| `ROUND_RESULT <vítěz> <důvod> <výhry_0> <výhry_1>` | oba | výsledek kola (§11) |
| `MATCH_ENDED <vítěz> <výhry_0> <výhry_1> <důvod>` | oba  | konec zápasu, oba jsou v lobby (§11) |
| `OPPONENT_STATUS <seat> offline <s>` / `online` / `gone` | soupeř | výpadek soupeře (§4.3) |

## 1. Přenos a rámování zpráv

- Transportní protokol **TCP**, bez šifrování.
- Server naslouchá na adrese a portu zadaných při spuštění (§14). Výchozí port je **4242**.
- Textový protokol. Povolené jsou pouze tisknutelné znaky ASCII (`0x20`–`0x7E`) a
  oddělovač řádků.
- **Jedna zpráva = jeden řádek** ukončený `\n`. Příjemce toleruje i `\r\n`.
- Maximální délka řádku je **1024 bajtů** včetně ukončení. Delší řádek je porušení
  protokolu a příjemce okamžitě ukončí spojení (`BYE PROTOCOL`).
- Zpráva se skládá z **příkazu** a nula či více **polí** oddělených jednou mezerou.
  Příkaz je psán velkými písmeny. Žádné pole nikdy neobsahuje mezeru.
- Prázdné řádky se ignorují.

### Bloky

Některé zprávy serveru jsou **bloky**: řádek `<NÁZEV>_BEGIN`, pevně daná sada typů
řádků a řádek `<NÁZEV>_END`. Klient blok zpracuje až celý a najednou. Jiné zprávy se do
bloku nikdy nevkládají. Bloky jsou tři: `SNAPSHOT`, `EVENTS` a `OPTIONS`.

## 2. Datové typy

| Typ         | Zápis                                       | Příklad              |
|-------------|---------------------------------------------|----------------------|
| `int`       | desítkově, případně s `-`; rozsah 32 bitů   | `-3`                 |
| `bool`      | `0` nebo `1`                                | `1`                  |
| `opt<T>`    | hodnota typu T, nebo `-` = žádná hodnota    | `-`                  |
| `hex`       | axiální souřadnice `q,r` (viz níže)         | `-4,4`               |
| `list<T>`   | položky oddělené `;`; prázdný seznam je `-` | `1,0;0,1`            |
| `id`        | `[a-z0-9_]{1,32}`                           | `myrmidon_charge`    |
| `nick`      | `[A-Za-z0-9_-]{1,16}`                       | `laadim`             |
| `seat`      | `0` nebo `1`; zároveň index hrdiny          | `1`                  |
| `v`         | verze stavu, `int` ≥ 0 (§9.1)               | `42`                 |

### Hrací plocha

Plocha je šestiúhelník o poloměru `radius` (ve výchozích pravidlech 4, tj. 61 polí)
v axiálních souřadnicích `(q, r)`, se středem `(0,0)`. Třetí souřadnice je `s = -q - r`.
Pole patří na plochu, právě když `max(|q|, |r|, |s|) ≤ radius`. **Souřadnice mimo plochu
jsou neplatná hodnota** (§12).

Šest směrů, v pořadí: `(+1,0)` V, `(+1,-1)` SV, `(0,-1)` SZ, `(-1,0)` Z, `(-1,+1)` JZ,
`(0,+1)` JV.

**Řetězec terénu.** Plocha se přenáší jako jeden znak na pole. Pořadí polí: `q` vzestupně
od `-radius` do `radius` a pro každé `q` pak `r` vzestupně přes všechna `r`, pro která pole
leží na ploše. Délka řetězce je `3·radius·(radius+1) + 1`.

| Znak | Terén                                      |
|------|--------------------------------------------|
| `.`  | volné pole                                 |
| `s`  | suť (scree)                                |
| `b`  | balvan                                     |
| `c`  | propast (včetně zřícených okrajových prstenců) |
| `h`  | svatyně (shrine)                           |
| `o`  | Omfalos (střed plochy)                     |

### Identifikátory hrdinů a vylepšení

Hrdinové (pole `hero_id`) a jejich schopnosti (pole `ability_id`):

| `hero_id`  | Hrdina   | `ability_id`        |
|------------|----------|---------------------|
| `achilles` | Achilles | `myrmidon_charge`   |
| `heracles` | Héraklés | `herculean_throw`   |
| `perseus`  | Perseus  | `gorgons_gaze`      |
| `odysseus` | Odysseus | `bow_of_ithaca`     |
| `atalanta` | Atalanta | `hunters_snare`     |
| `ajax`     | Aiás     | `shield_bash`       |
| `theseus`  | Théseus  | `ariadnes_thread`   |
| `orpheus`  | Orfeus   | `song_of_charming`  |

Vylepšení (pole `upgrade_id`):

| Skupina   | `upgrade_id` |
|-----------|--------------|
| běžná     | `vigor`, `might`, `fleet`, `focus`, `aegis`, `sure_footed`, `ironhide`, `anchor`, `momentum`, `hunters_eye` |
| vyšší     | `titans_vigor`, `wrath`, `windrunner`, `second_wind`, `bulwark`, `echo` |
| podpisová | `rage_of_peleus_son`, `the_twelve_labours`, `the_averted_eye`, `the_great_bow`, `the_calydonian_hunt`, `the_sevenfold_shield`, `labyrinth_lore`, `the_descent` |

Druhy značek na ploše (pole `kind`): `snare`, `thread`.

Protokol nepřenáší jména ani texty pravidel. Klient je má ve sdílených datech
(`shared/data`) a dohledá je podle identifikátoru. Hodnota `id`, která není v těchto
tabulkách, je neplatná hodnota (§12).

## 3. Odpovědi a chyby

**Na každý požadavek klienta přijde právě jedna přímá odpověď**: buď odpověď pro úspěch
(uvedena u každého požadavku), nebo `FAIL`, nebo `ERROR`. Zprávy rozesílané dalším
hráčům jsou na tom nezávislé.

- `FAIL <kód>` – požadavek je v pořádku, ale nelze mu vyhovět (místnost je plná, stav se
  mezitím změnil…). **Nepočítá se jako chyba.**
- `ERROR <kód>` – **neplatná zpráva**: nečitelná, neznámá, ve špatném stavu, s nesmyslnou
  hodnotou nebo porušující pravidla hry. Každý `ERROR` je **prohřešek**. Po **třetím**
  prohřešku na jednom spojení server pošle `BYE PROTOCOL` a spojení ukončí.
- `BYE <důvod>` – server se chystá ukončit spojení (§12).

Pravidla pro neplatné zprávy jsou podrobně v §12.

## 4. Spojení

### 4.1 Navázání spojení a identifikace

Hráč je jednoznačně identifikován **přezdívkou**. Kolize přezdívek se neřeší: kdo se
přihlásí existující přezdívkou, převezme její relaci.

Klient mluví první. Pokud do **5 s** po připojení nepošle platný `HELLO`, server spojení
ukončí (`BYE TIMEOUT`). **Cokoli jiného než platný `HELLO` jako první zpráva** vede
k okamžitému `BYE PROTOCOL`, bez tolerance tří prohřešků.

```
K: HELLO <protocol_version:int> <data_hash> <nick>
S: WELCOME lobby
   nebo
S: WELCOME game <room_id:int> <seat>
   … následuje obnovení stavu hry (§4.4)
```

- `protocol_version` – číslo verze z hlavičky tohoto dokumentu. Při neshodě server odpoví
  `FAIL VERSION_MISMATCH <verze_serveru>` a spojení ukončí.
- `data_hash` – otisk sdílených dat (§13). Při neshodě server odpoví
  `FAIL DATA_MISMATCH <otisk_serveru>` a spojení ukončí.
- Je-li dosažen limit hráčů na serveru (§14), server odpoví `FAIL SERVER_FULL` a spojení
  ukončí. Hráč, který obnovuje svou relaci, se do limitu počítá už a odmítnut není.
- Má-li přezdívka rozehranou hru (§4.4), odpověď je `WELCOME game`, jinak `WELCOME lobby`.
- Je-li přezdívka právě připojená jiným spojením, to staré dostane `BYE REPLACED` a je
  ukončeno. Nové spojení relaci převezme.

### 4.2 Udržování spojení (ping)

- Když server hráči **5 s** nic neposlal, pošle `PING`. Klient odpoví `PONG`.
  Klient sám `PING` neposílá.
- Jakákoli přijatá zpráva je známkou života.
- **Server:** když od klienta **15 s** nic nepřijme, považuje spojení za ztracené a ukončí ho.
- **Klient:** když od serveru **15 s** nic nepřijme, považuje spojení za ztracené (§4.3).

Když se nic neděje, putuje tedy po spojení jen `PING`/`PONG` jednou za 5 s.

### 4.3 Výpadek klienta

Výpadek nastane, když spojení spadne, klient je ukončen nebo 15 s neodpovídá.

**V lobby nebo v místnosti bez rozehrané hry:** relace se zruší a hráč opustí místnost.
Po opětovném připojení začíná v lobby.

**Během hry:** relace se zachová po dobu **60 s**. Hra se **pozastaví** a soupeř dostane:

```
S→soupeř: OPPONENT_STATUS <seat> offline <zbývající_sekundy:int>
```

- Během pauzy server soupeři neposílá `OPTIONS`. Jeho akce odmítne s `FAIL PAUSED`.
- **Krátkodobý výpadek** – hráč se do 60 s vrátí (`HELLO` se stejnou přezdívkou):
  server obnoví stav (§4.4), soupeři pošle `OPPONENT_STATUS <seat> online` a hra pokračuje.
  Hráč na tahu dostane znovu `OPTIONS`.
- **Dlouhodobý výpadek** – 60 s uplyne: server soupeři pošle `OPPONENT_STATUS <seat> gone`,
  hru ukončí kontumačně (`MATCH_ENDED … forfeit`, §11) a místnost zruší. Soupeř se vrací
  do lobby a vypadlý hráč je ze hry odebrán. Když se později připojí, začíná v lobby.

**Chování klienta při výpadku serveru.** Když klient ztratí spojení, **sám a bez zásahu
hráče** se pokouší znovu připojit (`HELLO` se stejnou přezdívkou) každé **2 s**. Po celou
dobu viditelně zobrazuje „The server is unreachable. Reconnecting…“ a hráč nemusí nic dělat.
Když se do **70 s** nepřipojí, klient zobrazí „Lost connection to the server“
a vrátí se na obrazovku připojení.

### 4.4 Obnovení stavu po připojení

Po `WELCOME game <room_id> <seat>` server pošle podle fáze hry:

- **výběr hrdinů:** `PLAYER` pro oba hráče, `HERO_PICKED` pro každého již vybraného
  hrdinu, aktuální `PICK_TURN`;
- **kolo nebo mezikolo:** blok `SNAPSHOT`, otevřenou `OFFER` pro tohoto hráče (pokud
  nějaká je), a je-li hráč na tahu a hra neprobíhá ve fázi nabídky, blok `OPTIONS`.

### 4.5 Odchod

```
K: QUIT
S: BYE QUIT
```

Server pak spojení ukončí. `QUIT` během hry je kontumační prohra; `MATCH_ENDED` dostane jen
soupeř, odcházejícímu přijde pouze `BYE QUIT`. Zavření spojení bez
`QUIT` je výpadek (§4.3), ne odchod.

## 5. Stavy a návaznost zpráv

Komunikaci popisují stavové automaty na třech úrovních:

| Automat                         | Kde žije                  | Co určuje |
|---------------------------------|---------------------------|-----------|
| spojení na serveru (§5.1)       | server, jedno spojení TCP | rámování, `HELLO`, `PING`, timeouty, prohřešky, `BYE` |
| hráč na serveru (§5.2)          | server, jedna přezdívka   | lobby, místnost, hra, pauza a kontumace; přežije pád spojení |
| klient (§5.3–§5.5)              | klient                    | co klient zobrazuje a smí poslat; automatické obnovení spojení |

Spojení a hráč jsou na serveru oddělené záměrně: spojení zanikne s každým výpadkem,
hráč (relace) ale během hry čeká 60 s, až se jeho přezdívka připojí znovu.

### 5.1 Spojení na serveru

```mermaid
stateDiagram-v2
    [*] --> CekaNaHello : accept()
    CekaNaHello --> Prihlaseno : platný HELLO / WELCOME
    CekaNaHello --> Zavirani : jiná první zpráva / BYE PROTOCOL
    CekaNaHello --> Zavirani : 5 s bez HELLO / BYE TIMEOUT
    CekaNaHello --> Zavirani : jiná verze, jiný otisk, plný server / FAIL
    Prihlaseno --> Prihlaseno : požadavek / odpověď
    Prihlaseno --> Prihlaseno : 5 s nic neodesláno / PING
    Prihlaseno --> Prihlaseno : neplatná zpráva / ERROR (prohřešek 1 a 2)
    Prihlaseno --> Zavirani : třetí prohřešek / BYE PROTOCOL
    Prihlaseno --> Zavirani : 15 s nic nepřijato / BYE TIMEOUT
    Prihlaseno --> Zavirani : QUIT / BYE QUIT
    Prihlaseno --> Zavirani : přezdívka se připojila jinde / BYE REPLACED
    Prihlaseno --> Zavirani : vypnutí serveru / BYE SHUTDOWN
    Prihlaseno --> Zavreno : spojení spadlo, přeplněná výstupní fronta
    Zavirani --> Zavreno : jeden pokus odeslat zbytek, close()
    Zavreno --> [*]
```

- V obou živých stavech platí: řádek delší než 1024 B nebo netisknutelný znak znamená
  okamžité `BYE PROTOCOL` (§1, §12.1).
- **Zavírání** trvá jeden průchod smyčkou serveru. Server už nic nečte, zbytek výstupní
  fronty (včetně `BYE`) zkusí odeslat jednou a na doručení nečeká.
- Když se zavře spojení přihlášeného hráče, předá se to automatu hráče (§5.2) jako
  **ztráta spojení**, bez ohledu na důvod (`BYE PROTOCOL`, `BYE TIMEOUT` i pád). Jen
  `QUIT` a `BYE REPLACED` jsou odchod, resp. převzetí, ne výpadek.

Časovače a limity spojení:

| Co                        | Hodnota              | Počítá se od / platí pro |
|---------------------------|----------------------|--------------------------|
| čekání na `HELLO`         | 5 s                  | od přijetí spojení |
| `PING`                    | 5 s                  | od poslední odeslané zprávy; jen po `HELLO` a s prázdnou výstupní frontou |
| ticho                     | 15 s                 | od poslední přijaté zprávy (jakékoli, nejen `PONG`) |
| prohřešky                 | 3                    | na jedno spojení; nové spojení začíná od nuly |
| výstupní fronta           | 256 KiB              | klient, který nečte; spojení se zavře bez `BYE` |
| otevřená spojení          | `max_players` + 32   | všechna spojení dohromady (i před `HELLO`); další přijatá server hned zavře |

### 5.2 Hráč (relace) na serveru

Hráč je určen přezdívkou a vzniká prvním `HELLO` s novou přezdívkou.

```mermaid
stateDiagram-v2
    [*] --> VLobby : HELLO s novou přezdívkou / WELCOME lobby
    VLobby --> VMistnosti : CREATE / JOINED id 0
    VLobby --> VeHre : JOIN / JOINED id 1
    VMistnosti --> VLobby : LEAVE / LEFT, místnost zaniká
    VMistnosti --> VLobby : HELLO jiným spojením / WELCOME lobby, místnost zaniká
    VMistnosti --> VeHre : soupeř JOIN / OPPONENT_JOINED
    VeHre --> VeHre : HELLO jiným spojením / WELCOME game, obnovení stavu
    VeHre --> VLobby : MATCH_ENDED (dohráno, kontumace kteréhokoli hráče)
    VeHre --> Offline : ztráta spojení / soupeři OPPONENT_STATUS offline 60
    Offline --> VeHre : HELLO / WELCOME game, obnovení, soupeři OPPONENT_STATUS online
    Offline --> Zrusen : 60 s / soupeři OPPONENT_STATUS gone, MATCH_ENDED forfeit
    Offline --> Zrusen : zápas skončil jinak (soupeř odešel nebo vypadl déle)
    VLobby --> Zrusen : QUIT nebo ztráta spojení
    VMistnosti --> Zrusen : QUIT nebo ztráta spojení, místnost zaniká
    VeHre --> Zrusen : QUIT / kontumace, soupeř do lobby
    Zrusen --> [*]
```

- **VeHre** zahrnuje výběr hrdinů, kola i mezikola. Pauza platí ve všech těchto fázích.
- **Hra je pozastavena**, dokud je aspoň jeden z hráčů ve stavu Offline. Soupeř během
  pauzy nedostává `OPTIONS` a jeho akce dostanou `FAIL PAUSED`.
- Vypadnou-li **oba hráči**, každý má svých 60 s. Kontumačně prohraje ten, jehož lhůta
  vyprší první. Druhý tím zápas vyhrál, ale protože je offline, je zrušen také; po
  návratu začíná v lobby.
- **Zrušený** hráč se serveru nijak nepamatuje. Další `HELLO` s jeho přezdívkou ho
  vytvoří znovu, v lobby.
- Do limitu hráčů (§14) se počítají všechny stavy kromě Zrušen, tedy i Offline.

### 5.3 Stavový diagram klienta (hra)

Pohled jednoho hráče. Vlastní výpadek spojení řeší §5.5; tento automat během něj stojí
a po obnovení pokračuje podle `WELCOME` a obnoveného stavu (§4.4).

```mermaid
stateDiagram-v2
    [*] --> Pripojeno : TCP spojení
    Pripojeno --> Lobby : HELLO / WELCOME lobby
    Pripojeno --> Hra : HELLO / WELCOME game (obnovení)
    Pripojeno --> [*] : FAIL, BYE

    Lobby --> Lobby : LIST / ROOMS
    Lobby --> Mistnost : CREATE / JOINED id 0
    Lobby --> Hra : JOIN / JOINED id 1
    Mistnost --> Lobby : LEAVE / LEFT
    Mistnost --> Hra : OPPONENT_JOINED

    state Hra {
        [*] --> VyberHrdiny
        VyberHrdiny --> Kolo : druhý HERO_PICKED, ROUND_START
        Kolo --> Kolo : ROUND_RESULT remíza, ROUND_START
        Kolo --> Mezikolo : ROUND_RESULT, OFFER
        Mezikolo --> Kolo : obě nabídky uzavřeny, ROUND_START
        --
        [*] --> SouperOnline
        SouperOnline --> SouperOffline : OPPONENT_STATUS offline
        SouperOffline --> SouperOnline : OPPONENT_STATUS online
        SouperOffline --> SouperPryc : OPPONENT_STATUS gone
    }

    Hra --> Lobby : MATCH_ENDED
    Hra --> Lobby : LEAVE / LEFT, MATCH_ENDED forfeit
    Lobby --> [*] : QUIT / BYE QUIT
    Hra --> [*] : QUIT / BYE QUIT
```

- Stav **Hra** má dvě nezávislé části: fázi zápasu a dostupnost soupeře. Ve stavu
  **SouperOffline** je hra pozastavena: klient zobrazuje, že soupeř je nedostupný
  (a zbývající sekundy z `OPPONENT_STATUS`), a tahy neposílá.
- Po `OPPONENT_STATUS gone` vždy následuje `MATCH_ENDED … forfeit`, které hru ukončí.
- `MATCH_ENDED` může přijít v kterékoli fázi: `rounds` po rozhodujícím kole, `forfeit`
  kdykoli (§11).

### 5.4 Tahy uvnitř kola

```mermaid
stateDiagram-v2
    [*] --> CekaNaSoupere : EVENTS (turn_began soupeře)
    [*] --> NaTahu : EVENTS (turn_began můj) + OPTIONS
    NaTahu --> Nabidka : OFFER (svatyně)
    Nabidka --> NaTahu : poslední TAKE → SNAPSHOT + OPTIONS
    NaTahu --> NaTahu : STEP / PHASE / ABILITY → OK, EVENTS, OPTIONS
    NaTahu --> CekaNaSoupere : END_TURN → OK, EVENTS
    CekaNaSoupere --> NaTahu : EVENTS (turn_began můj) + OPTIONS
    NaTahu --> [*] : EVENTS (round_ended)
    CekaNaSoupere --> [*] : EVENTS (round_ended)
```

Klient smí poslat tahovou akci jen ve stavu **NaTahu** a jen s cílem z posledního bloku
`OPTIONS`. Pošle-li dvě akce za sebou nad stejnou verzí (dvojklik), druhá skončí
`FAIL STALE` a nic se nestane.

### 5.5 Spojení na straně klienta

```mermaid
stateDiagram-v2
    [*] --> Odpojeno
    Odpojeno --> Pripojovani : hráč zadá adresu, port a přezdívku
    Pripojovani --> Pripojeno : TCP spojení, HELLO / WELCOME
    Pripojovani --> Odpojeno : nelze se připojit, FAIL (verze, data, plný server)
    Pripojeno --> Obnovovani : spojení spadlo, 15 s ticha, BYE TIMEOUT
    Obnovovani --> Obnovovani : každé 2 s nový pokus (TCP, HELLO se stejnou přezdívkou)
    Obnovovani --> Pripojeno : WELCOME lobby nebo WELCOME game
    Obnovovani --> Odpojeno : 70 s bez úspěchu
    Pripojeno --> Odpojeno : neplatná zpráva od serveru
    Pripojeno --> Odpojeno : BYE PROTOCOL, REPLACED, SHUTDOWN
    Pripojeno --> Odpojeno : QUIT / BYE QUIT
```

- **Pripojeno** obsahuje automat z §5.3.
- **Obnovovani** probíhá bez zásahu hráče. Klient po celou dobu viditelně ukazuje
  „The server is unreachable. Reconnecting…“ a hráč nemůže hrát. Po `WELCOME game`
  dostane klient obnovený stav (§4.4); po `WELCOME lobby` hra mezitím skončila.
- Klient čeká 70 s, déle než serverových 60 s: server začne lhůtu počítat až ve chvíli,
  kdy výpadek sám zjistí.
- Přechody do **Odpojeno** kromě `QUIT` zobrazí důvod: „Lost connection to
  the server“, „The server sent invalid data“ (§12.2), „Someone logged in with this nickname from another client“
  (`BYE REPLACED`) a podobně. Klient se pak vrátí na obrazovku připojení a sám se
  znovu nepřipojuje.

### 5.6 Povolené požadavky podle stavu

Požadavek, který v daném stavu není povolen, je `ERROR BAD_STATE`.

| Stav                    | Povolené požadavky klienta                         |
|-------------------------|----------------------------------------------------|
| Připojeno (před HELLO)  | `HELLO`                                            |
| Lobby                   | `LIST`, `CREATE`, `JOIN`, `QUIT`, `PONG`           |
| Místnost (čeká)         | `LEAVE`, `QUIT`, `PONG`                            |
| Výběr hrdinů            | `PICK`, `LEAVE`, `QUIT`, `PONG`                    |
| Kolo                    | `STEP`, `PHASE`, `ABILITY`, `END_TURN`, `TAKE`, `LEAVE`, `QUIT`, `PONG` |
| Mezikolo                | `TAKE`, `LEAVE`, `QUIT`, `PONG`                    |
| Pauza                   | jako Kolo; `PICK`, `STEP`, `PHASE`, `ABILITY`, `END_TURN` i `TAKE` dostanou `FAIL PAUSED` |

## 6. Lobby a místnosti

| Klient            | Odpověď při úspěchu          | Odmítnutí                               |
|-------------------|------------------------------|-----------------------------------------|
| `LIST`            | `ROOMS <list<room>>`         | –                                       |
| `CREATE`          | `JOINED <room_id> 0`         | `FAIL ROOM_LIMIT`                       |
| `JOIN <room_id>`  | `JOINED <room_id> 1`         | `FAIL NO_SUCH_ROOM`, `FAIL ROOM_FULL`   |
| `LEAVE`           | `LEFT`                       | –                                       |

- Položka `room` v seznamu `ROOMS` je `<room_id>,<počet_hráčů>,<stav>,<nick_zakladatele>`,
  kde stav je `waiting` nebo `playing`. Příklad: `ROOMS 3,1,waiting,laadim;5,2,playing,pepa`.
- Čekající místnosti jsou v seznamu první, za nimi hrané, obojí podle `room_id`. Seznam je
  jeden řádek (nejvýš 1024 B, §1). Místnosti, které se do něj nevejdou, server vynechá.
  Vstoupit do nich přes `JOIN` lze i tak.
- `room_id` je `int` od 1.
- Zakladatel místnosti je hráč `0`, příchozí hráč `1`.
- `FAIL ROOM_LIMIT`: na serveru je již maximální počet místností (§14).
- Místnost s jedním hráčem čeká na druhého. Druhého hráče server ohlásí zakladateli:
  `OPPONENT_JOINED <nick>`. Hned poté začíná výběr hrdinů (§8).
- Odejde-li hráč z čekající místnosti, místnost zanikne.
- `LEAVE` během hry je kontumační prohra. Soupeř dostane `MATCH_ENDED … forfeit` a oba
  jsou v lobby.

## 7. Lokální hra

Pro hru dvou hráčů na jednom počítači klient sám spustí server a připojí se k němu.
Lokální hra používá stejný protokol s těmito rozdíly:

1. Klient spustí `agon-server --local --port 0`.
2. S přepínačem `--local` server naslouchá pouze na `127.0.0.1` a přijme jediné spojení.
   Jakmile naslouchá, vypíše na standardní výstup řádek `PORT <n>`.
3. Klient se připojí, pošle `HELLO` a poté:

```
K: LOCAL
S: JOINED <room_id> 0
```

Spojení teď ovládá **oba hráče** a výběr hrdinů začíná ihned. Server přijímá
požadavky vázané na hráče (`PICK`, tahové akce, `TAKE`) od toho hráče, který je právě
na řadě. Zprávy pro oba hráče chodí na toto jediné spojení. Pauza (§4.3) se neuplatní: při
ztrátě spojení server skončí.

`LOCAL` na serveru spuštěném bez `--local` je `FAIL LOCAL_ONLY`. Na serveru s `--local`
je naopak `FAIL LOCAL_ONLY` jakýkoli příkaz lobby kromě `LOCAL`.

## 8. Výběr hrdinů

Hráč `0` vybírá první. Výběr až druhý dává informační výhodu, kterou vyvažuje to, že
první vybírající zahajuje první kolo.

```
S→oba:  PLAYER 0 <nick> online
S→oba:  PLAYER 1 <nick> online
S→oba:  PICK_TURN <v> <seat> <list<hero_id>>       nabízení hrdinové
K:      PICK <v> <hero_id>                         od hráče uvedeného v PICK_TURN
S:      OK
S→oba:  HERO_PICKED <seat> <hero_id>
```

Pak `PICK_TURN` pro hráče `1` a po jeho volbě začíná první kolo (§9).

- Nabídka obsahuje jen hrdiny, které server plně implementuje. Druhému hráči se
  nenabízí hrdina, kterého si vybral první (zrcadlové souboje nejsou povoleny).
- `PICK` od hráče, který není na řadě, nebo s hrdinou mimo nabídku je `ERROR`
  (§12). `PICK` se zastaralou `v` je `FAIL STALE`.

## 9. Průběh hry

```
ROUND_START → SNAPSHOT → [ EVENTS (začátek tahu) → OPTIONS → akce … ] … → konec kola
            → ROUND_RESULT → nabídky vylepšení → další ROUND_START, nebo MATCH_ENDED
```

### 9.1 Začátek kola a snímek stavu

```
S→oba: ROUND_START <číslo_kola:int> <zahajuje:seat>
S→oba: blok SNAPSHOT
```

`SNAPSHOT` je **úplný stav hry**. Server ho posílá na začátku každého kola, při obnovení
stavu (§4.4) a po každém přijatém vylepšení. Klient jím svůj stav celý nahradí.

```
SNAPSHOT_BEGIN <v>
MATCH <číslo_kola> <výhry_0> <výhry_1> <výher_potřeba> <fáze>
PLAYER <seat> <nick> <stav>                       právě 2 řádky, hráč 0, pak 1
BOARD <radius> <zbývající_radius> <řetězec_terénu>
TURN <tah> <na_tahu:seat> <seknutí_použito> <seknutí_max> <schopnost_použita:bool> <tahů_do_zřícení:opt<int>>
HERO <seat> <hero_id> <pozice:hex> <hp> <max_hp> <mp> <mp_za_tah> <zbývá_cooldown> <cooldown> <dosah_schopnosti> <parita> <zkamenělý:bool> <vylepšení:list<upgrade_id>>
HERO …                                            právě 2 řádky, hráč 0, pak 1
SHRINE <pozice:hex> <získal:opt<seat>>            0 a více řádků
MARKER <pozice:hex> <kind> <vlastník:seat>        0 a více řádků
SNAPSHOT_END
```

- **`v` – verze stavu.** Server ji zvýší o 1 při každé změně stavu hry. Nese ji každý blok
  a `PICK_TURN`. Akce hráče ji uvádějí (§9.4), takže server pozná, že akce vznikla nad
  zastaralým stavem.
- `fáze`: `select`, `playing`, `upgrades`, `over`.
- `stav` hráče: `online` nebo `offline`.
- `zbývající_radius`: poloměr, který se ještě nezřítil. Zřícená pole jsou v řetězci terénu
  jako `c`.
- `tah` je pořadové číslo tahu v kole, od 1, počítané pro oba hráče dohromady.
- `parita`: `heel`, `ichor`, nebo `-` u hrdinů bez parity (paritu má jen Achilles).
- `vylepšení`: vylepšení, které lze vzít vícekrát, je v seznamu tolikrát, kolikrát ho hrdina má.

### 9.2 Události

Každou změnu během kola dostanou oba hráči jako blok `EVENTS`. Události jsou v pořadí,
v jakém se staly. Klient je v tomto pořadí animuje a promítá do svého stavu.

```
EVENTS_BEGIN <v>
EV <typ> <pole…>
…
EVENTS_END
```

| `EV` typ         | Pole                                                    | Význam |
|------------------|---------------------------------------------------------|--------|
| `turn_began`     | `<seat> <tah> <mp>`                                     | začal tah hráče, má `mp` bodů pohybu |
| `turn_ended`     | `<seat> <tah>`                                          | tah skončil |
| `parity`         | `<seat> <heel:bool>`                                    | Achillova parita se změnila |
| `stepped`        | `<seat> <z:hex> <na:hex> <cena>`                        | hrdina se přesunul (krokem nebo schopností; cena 0 = zdarma) |
| `phased`         | `<seat> <z:hex> <přes:hex> <na:hex> <cena>`             | Perseus prošel balvanem |
| `sliced`         | `<útočník> <obránce> <síla>`                            | seknutí |
| `ability`        | `<seat> <ability_id> <cíl:hex>`                         | použití schopnosti |
| `petrified`      | `<seat>`                                                | hrdina zkameněl (příští tah 0 bodů pohybu) |
| `pushed`         | `<seat> <z:hex> <na:hex> <polí>`                        | hrdina byl odtlačen |
| `slammed`        | `<seat> <do:hex> <poškození>`                           | náraz do překážky; `do` je pole překážky, u okraje plochy leží těsně za ním (vzdálenost `radius`+1) |
| `fell`           | `<seat> <do:hex> <dopadl_na:hex>`                       | pád do propasti |
| `damaged`        | `<seat> <základ> <navíc> <zranění> <hp_po>`             | výsledné poškození |
| `shrine_claimed` | `<seat> <pozice:hex>`                                   | hráč získal svatyni |
| `ring_collapsed` | `<poloměr> <pole:list<hex>>`                            | okrajový prstenec se zřítil |
| `round_ended`    | `<vítěz:opt<seat>> <důvod>`                             | konec kola: `knockout`, `deadline` nebo `draw` |

Pole v událostech leží na ploše, s jedinou výjimkou: v `slammed` je pole překážky, a když
je překážkou okraj plochy, je to pole o jeden prstenec za okrajem (vzdálenost od středu
`radius`+1).

Body pohybu, počet seknutí a použití schopnosti si klient odvodí z událostí. Při
jakékoli pochybnosti platí poslední `SNAPSHOT`.

### 9.3 Platné tahy

Po každém bloku `EVENTS`, po kterém má hráč jednat, mu server pošle jeho platné možnosti.
Klient zvýrazňuje a dovoluje **pouze tyto**.

```
OPTIONS_BEGIN <v>
STEPS <list<hex>>                    všechny platné kroky
SLICES <list<hex>>                   podmnožina STEPS, při které dojde k seknutí
PREVIEW <cíl:hex> <zranění> <náraz> <pád:bool> <soupeř_skončí:hex>    jeden řádek pro každé pole ze SLICES
PHASES <list<hex>>                   cíle průchodu balvanem (jen Perseus, jinak -)
ABILITY <použitelná:bool> <cíle:list<hex>>
OPTIONS_END
```

`END_TURN` je na vlastním tahu povolen vždy, a proto se neuvádí. Hráč, který na tahu
není, nedostává nic. Že je na tahu soupeř, ví z poslední události `turn_began`.

### 9.4 Akce

Akce posílá hráč na tahu. `<v>` je verze z posledního přijatého bloku `OPTIONS`.

| Klient                | Význam                                          |
|-----------------------|-------------------------------------------------|
| `STEP <v> <hex>`      | krok na sousední pole (a případně seknutí)      |
| `PHASE <v> <hex>`     | průchod balvanem (Perseus)                      |
| `ABILITY <v> <hex>`   | použití schopnosti na cíl                       |
| `END_TURN <v>`        | konec tahu                                      |

Při úspěchu server odpoví `OK`, oběma hráčům rozešle blok `EVENTS` a tomu, kdo jedná
dál, pošle `OPTIONS`. `END_TURN` vyhodnotí konec tahu, případné zřícení prstence
a začátek tahu soupeře v jednom bloku `EVENTS`.

Server akci kontroluje v tomto pořadí:

1. Hra je pozastavena → `FAIL PAUSED`.
2. `<v>` neodpovídá aktuální verzi → `FAIL STALE`. Jde o dvojklik nebo akci, která se
   křížila se změnou stavu, nikoli o chybu.
3. Hráč není na tahu → `ERROR NOT_YOUR_TURN`.
4. Je otevřená nabídka ze svatyně → `ERROR OFFER_PENDING`.
5. Kolo skončilo → `ERROR ROUND_OVER`.
6. Tah porušuje pravidla → `ERROR ILLEGAL_STEP` / `ILLEGAL_PHASE` /
   `ABILITY_UNAVAILABLE` / `ILLEGAL_TARGET`.

Platný klient posílá jen tahy z `OPTIONS`, takže body 3–6 nastanou jen u chybného nebo
podvádějícího klienta.

## 10. Nabídky vylepšení

Nabídku dostane hráč za získání svatyně (během kola, na začátku svého tahu) a na konci
kola. Nabídka jde **jen hráči, kterému patří**. Soupeř se dozví jen to, že hráč vybírá.

```
S→hráč:   OFFER <offer_id:int> <počet_voleb:int> <důvod> <list<upgrade_id>>
S→soupeř: OPPONENT_CHOOSING <seat>
K:        TAKE <offer_id> <upgrade_id>
S:        OK
S→oba:    UPGRADE_TAKEN <seat> <upgrade_id>
S→oba:    blok SNAPSHOT
```

- `důvod`: `shrine`, `round_won`, `knocked_out`.
- `počet_voleb` udává, kolik vylepšení si hráč z nabídky vezme. Na každé posílá jeden
  `TAKE`. Po posledním se nabídka uzavře.
- `TAKE` na již uzavřenou nabídku tohoto hráče (dvojklik) → `FAIL OFFER_CLOSED`.
  `TAKE` na neznámou nabídku nebo s vylepšením, které v nabídce není → `ERROR`.
- **Nabídka ze svatyně** tah pozastaví: hráč nedostane `OPTIONS`, dokud ji neuzavře.
- **Nabídky na konci kola** dostanou oba hráči současně a vybírají souběžně. Další kolo
  začne, až jsou uzavřené obě.

## 11. Konec kola a hry

Po bloku `EVENTS` s událostí `round_ended`:

```
S→oba: ROUND_RESULT <vítěz:opt<seat>> <důvod> <výhry_0> <výhry_1>
```

Potom podle situace:

- **Remíza:** žádná vylepšení, hned další `ROUND_START` (kolo se hraje znovu na nové mapě).
- **Rozhodnuto:** `MATCH_ENDED <vítěz:seat> <výhry_0> <výhry_1> rounds`. Mezikolo se
  nekoná.
- **Jinak:** nabídky vylepšení (§10), po jejich uzavření `ROUND_START`.

Kontumace (`QUIT`, `LEAVE` nebo dlouhodobý výpadek) ukončí hru kdykoli:
`MATCH_ENDED <vítěz> <výhry_0> <výhry_1> forfeit`.

**Po `MATCH_ENDED` místnost zaniká a oba hráči jsou v lobby.** Klient zobrazí výsledek
a vrátí se na seznam místností.

## 12. Neplatné zprávy

Obě aplikace musí odolat náhodným datům, nesmyslným hodnotám, zprávám ve špatném stavu
i tahům proti pravidlům. Nesmí přitom spadnout ani se zaseknout.

### 12.1 Na straně serveru

| Případ                                                      | Reakce                    |
|-------------------------------------------------------------|---------------------------|
| řádek delší než 1024 B nebo netisknutelný znak              | `BYE PROTOCOL`, ukončení  |
| cokoli jiného než platný `HELLO` jako první zpráva          | `BYE PROTOCOL`, ukončení  |
| neznámý příkaz                                              | `ERROR UNKNOWN_COMMAND`   |
| špatný počet polí, pole nejde přečíst                       | `ERROR MALFORMED`         |
| hodnota mimo rozsah (pole mimo plochu, neznámé `id`, neplatná přezdívka) | `ERROR INVALID_VALUE` |
| příkaz, který není v aktuálním stavu povolen (§5.6)         | `ERROR BAD_STATE`         |
| tah proti pravidlům (§9.4, §8, §10)                         | `ERROR <kód>`             |

Každý `ERROR` je prohřešek. **Třetí prohřešek** na spojení znamená `BYE PROTOCOL`
a ukončení spojení. Takové odpojení se pak řeší jako výpadek (§4.3).

### 12.2 Na straně klienta

Klient ověřuje každou zprávu od serveru: formát, počet polí, rozsahy hodnot (pole na
ploše, známé `id`, `seat` 0/1) a to, zda zpráva dává smysl v jeho aktuálním stavu.
Při **jakékoli** neplatné zprávě klient:

1. zapíše ji do logu,
2. ukončí spojení,
3. zobrazí „The server sent invalid data“ a vrátí se na obrazovku připojení.

Automaticky se v tom případě znovu **nepřipojuje**, protože by to vedlo jen k opakování
téže chyby.

Klient také ověřuje všechny vstupy uživatele (adresu, port, přezdívku) dřív, než je pošle.

### 12.3 Kódy

`FAIL` (odmítnutí, nepočítá se jako prohřešek):

| Kód                | Kdy                                                        |
|--------------------|------------------------------------------------------------|
| `VERSION_MISMATCH` | jiná verze protokolu (poté ukončení)                       |
| `DATA_MISMATCH`    | jiný otisk sdílených dat (poté ukončení)                   |
| `SERVER_FULL`      | dosažen limit hráčů (poté ukončení)                        |
| `ROOM_LIMIT`       | dosažen limit místností                                    |
| `NO_SUCH_ROOM`     | místnost neexistuje (mohla mezitím zaniknout)              |
| `ROOM_FULL`        | místnost je plná (mohla se mezitím zaplnit)                |
| `LOCAL_ONLY`       | `LOCAL` na veřejném serveru, příkaz lobby na lokálním      |
| `STALE`            | akce nebo `PICK` se zastaralou verzí stavu                 |
| `PAUSED`           | akce během pauzy                                           |
| `OFFER_CLOSED`     | `TAKE` na již uzavřenou nabídku                            |

`ERROR` (neplatná zpráva, počítá se jako prohřešek):

| Kód                   | Kdy                                                       |
|-----------------------|-----------------------------------------------------------|
| `UNKNOWN_COMMAND`     | neznámý příkaz                                            |
| `MALFORMED`           | špatný počet polí, nečitelné pole                         |
| `INVALID_VALUE`       | hodnota mimo povolený rozsah                              |
| `BAD_STATE`           | příkaz v tomto stavu není povolen                         |
| `NOT_YOUR_TURN`       | akce, `PICK` nebo `TAKE` od hráče, který není na řadě     |
| `HERO_UNAVAILABLE`    | `PICK` hrdiny, který není v nabídce                       |
| `OFFER_PENDING`       | akce při otevřené nabídce ze svatyně                      |
| `ROUND_OVER`          | akce po skončení kola                                     |
| `ILLEGAL_STEP`        | cíl `STEP` není mezi `STEPS`                              |
| `ILLEGAL_PHASE`       | cíl `PHASE` není mezi `PHASES`                            |
| `ABILITY_UNAVAILABLE` | schopnost má cooldown, už byla použita nebo ji nelze použít |
| `ILLEGAL_TARGET`      | cíl `ABILITY` není platný                                 |
| `UNKNOWN_OFFER`       | `TAKE` na nabídku, která tomuto hráči nepatří             |
| `NOT_OFFERED`         | `TAKE` vylepšení, které v nabídce není                    |

`BYE <důvod>` (server ukončuje spojení):

| Důvod      | Kdy                                                    |
|------------|--------------------------------------------------------|
| `QUIT`     | hráč odešel                                            |
| `PROTOCOL` | třetí prohřešek, příliš dlouhý řádek, neplatný začátek |
| `TIMEOUT`  | chybí `HELLO` do 5 s nebo 15 s bez odezvy              |
| `REPLACED` | stejná přezdívka se připojila jiným spojením           |
| `SHUTDOWN` | server se vypíná                                       |

## 13. Otisk sdílených dat

Klient i server načítají stejné soubory ze `shared/data` a musí se na nich shodovat.
Otisk je **FNV-1a 64bit** přes surové bajty těchto souborů, v tomto pořadí a bez
oddělovačů:

```
heroes.xml, abilities.xml, upgrades.xml, rules.xml
```

Přenáší se jako 16 malých hexadecimálních číslic. Soubory musí mít v `.gitattributes`
nastaveno `eol=lf`, jinak by checkout na Windows dal jiný otisk.

## 14. Parametry serveru

| Parametr              | Význam                                   | Výchozí     |
|-----------------------|------------------------------------------|-------------|
| `--bind <ip>`         | adresa, na které server naslouchá        | `0.0.0.0`   |
| `--port <n>`          | port (`0` = přidělí systém)              | `4242`      |
| `--max-rooms <n>`     | maximální počet místností                | `16`        |
| `--max-players <n>`   | maximální počet hráčů (v lobby i ve hře) | `64`        |
| `--local`             | lokální režim (§7)                       | vypnuto     |
| `--help`, `-h`        | vypíše nápovědu a skončí                 | –           |

Stejné hodnoty lze zadat i v konfiguračním souboru (`--config <soubor>`). Parametry
z příkazové řádky mají přednost.

## 15. Příklad

Online hra. Achilles (hráč 0) stojí na `0,1`, soupeř hned vedle na `1,0`. Zobrazena je
komunikace hráče 0. Řádky s `→1` dostává jen hráč 1.

```
S: EVENTS_BEGIN 41
S: EV parity 0 1
S: EV turn_began 0 5 3
S: EVENTS_END
S: OPTIONS_BEGIN 41
S: STEPS 1,1;-1,1;-1,2;0,2
S: SLICES 1,1
S: PREVIEW 1,1 1 0 0 1,-1
S: PHASES -
S: ABILITY 1 0,1;-1,1;-2,1;-1,2;-2,3
S: OPTIONS_END
K: STEP 41 1,1
S: OK
S: EVENTS_BEGIN 42
S: EV stepped 0 0,1 1,1 1
S: EV sliced 0 1 1
S: EV pushed 1 1,0 1,-1 1
S: EV damaged 1 1 0 1 9
S: EVENTS_END
S: OPTIONS_BEGIN 42
…
S: OPTIONS_END
K: STEP 41 2,1
S: FAIL STALE
K: END_TURN 42
S: OK
S: EVENTS_BEGIN 43
S: EV turn_ended 0 5
S: EV turn_began 1 6 3
S: EVENTS_END
→1 S: OPTIONS_BEGIN 43
→1 …
```

Krátkodobý výpadek hráče 1 během tahu hráče 0:

```
S: OPPONENT_STATUS 1 offline 60
K: STEP 43 0,2
S: FAIL PAUSED
   … hráč 1 se připojí znovu: HELLO 1 3f9a0c2b7d1e4a58 pepa → WELCOME game 5 1 …
S: OPPONENT_STATUS 1 online
S: OPTIONS_BEGIN 43
…
S: OPTIONS_END
```

## 16. Otevřené otázky

- **Časový limit tahu.** Pravidla hry žádný nemají. Připojený hráč tak může hru
  zdržovat donekonečna. Limit tahu s automatickým `END_TURN` by to řešil.
- **Nekonečné remízy.** Přesná shoda životů na konci kola znamená remízu a kolo se hraje
  znovu, bez omezení počtu (§11). Dva pasivní hráči tak mohou remizovat donekonečna.
  Řešením by byl limit remíz v řadě, nebo rozhodnutí remízy jiným kritériem.
- **Pořadí výběru.** Teď vybírá první vždy zakladatel místnosti. Spravedlivější by bylo
  rozhodnout losem.
