# agon-server

Herní server pro Agon (C++20, BSD sockety, jedno vlákno se smyčkou `poll()`).

## Překlad a spuštění

```
make            # Debug build do build/
make release    # Release build do build-release/
make test       # testy
make asan       # build s AddressSanitizer/UBSan do build-asan/ (náhrada valgrindu)
./build/agon-server --help
./build/agon-server --port 4242 --max-rooms 16 --max-players 64
./build/agon-cli --seed 7   # textový klient: celý zápas u jedné klávesnice, bez sítě
python3 tools/play_match.py 4242 1   # dva roboti odehrají celý zápas přes TCP
python3 tools/robustness.py build/agon-server          # neplatná data a výpadky přes síť
python3 tools/robustness.py build/agon-server --long   # navíc 60s výpadky (asi 3 min)
```

`tools/robustness.py` spouští pro každý scénář vlastní server. Výpadek sítě simuluje
proxy uvnitř skriptu (místo `iptables`, které potřebuje root): „drop“ přestane
přeposílat data jako `iptables -j DROP`, „reject“ spojení resetuje jako `-j REJECT`.

`agon-cli` volá pravidla stejně jako síťová vrstva (přes `Game::Rules::Match::apply`)
a odmítnuté tahy vypisuje s kódem, který by poslal server. Příkaz `help` vypíše
ovládání; `p0`/`p1` před příkazem hraje za daného hráče, takže jde zkoušet i tahy mimo
pořadí.

Ruční zkouška přes `nc`: první řádek musí být `HELLO 1 0000000000000000 <přezdívka>`
(verze protokolu, otisk dat, přezdívka).

## Stav

Server splňuje všechny body zadání, které se ho týkají. Ověřeno přes skutečné sokety
(`tools/robustness.py`, 22 scénářů, vše prošlo i pod AddressSanitizerem):

- náhodná data z `/dev/urandom` před `HELLO`, v lobby i uprostřed hry;
- formálně správné zprávy s nesmyslnými hodnotami, zprávy ve špatném stavu, tahy proti
  pravidlům, zastaralé verze, příliš dlouhé řádky, netisknutelné znaky, rámování po bajtech;
- tři prohřešky → `BYE PROTOCOL`; odpojení kvůli chybě se řeší jako výpadek;
- pád klienta (kill), krátký výpadek sítě (DROP 5 s, spojení přežije), výpadek nad 15 s
  (server spojení ukončí, klient se vrátí), REJECT, převzetí relace, výpadek ve výběru
  hrdinů, dlouhý výpadek (60 s → kontumace, soupeř do lobby), výpadek obou hráčů;
- limity hráčů a místností, `PING` při nečinnosti, paralelní místnosti.

Stabilita: 16 celých zápasů na jednom serveru (10 za sebou, 6 současně) pod
AddressSanitizerem: žádná chyba paměti ani únik, počet otevřených deskriptorů na konci
stejný jako na začátku.

Proti serveru hraje i Godot klient (`../client`): dva klienti odehráli 10 zápasů za sebou
bez `ERROR`, výpadky ověřené z jeho strany jsou v [`../client/README.md`](../client/README.md).

Chybí (zadání nevyžaduje): otisk sdílených dat (zatím pevně `0000000000000000`), lokální
režim (`--local` zatím jen naslouchá na 127.0.0.1 a vypíše `PORT <n>`).

Pozor na remízy: přesná shoda životů na konci kola znamená opakování kola bez omezení
(protokol §16). Roboti, kteří se náhodně potulují, tak občas remizují desítky kol.

## Moduly (`src/`)

| Adresář     | Obsah |
|-------------|-------|
| `config/`   | parametry z příkazové řádky a konfiguračního souboru (protokol §14) |
| `log/`      | zápis logu |
| `net/`      | naslouchající soket, spojení, rámování řádků, smyčka `poll()`, ping a timeouty |
| `protocol/` | čtení a skládání zpráv, validace polí, kódy chyb |
| `session/`  | hráč podle přezdívky, odpovědi `FAIL`/`ERROR`, prohřešky |
| `lobby/`    | `Lobby` (hráči, místnosti, limity, obnovení relace) a `Room` (jeden zápas, verze `v`, pauza a kontumace) |
| `rules/`    | pravidla hry bez soketů (knihovna `agon_rules`, jmenný prostor `Game::Rules`), port z `Agon.Core` |
| `cli/`      | textový klient pro zkoušení pravidel (`agon-cli`) |

Ostatní: `tests/` (testy bez frameworku, `make test`), `tools/` (pomocné skripty).
Dokumentace API pravidel je v `../docs/rules-vault/`.
