# Agon – klient

Síťový klient hry Agon v Godotu 4 (C#). Vychází z lokální hry
[agon-client](https://github.com/laadiim/agon-client): grafika plochy, žetony hrdinů a
obrazovky jsou převzaté (texty v UI jsou anglicky), ale pravidla hry klient nepočítá. Vše vyhodnocuje server
(`../server`); klient zobrazuje stav, který server poslal, a nabízí jen tahy z bloku
`OPTIONS`. Protokol: [`../shared/protocol.md`](../shared/protocol.md).

## Překlad a spuštění

Potřeba: .NET SDK 10 a Godot 4 .NET (mono) ve verzi, kterou uvádí `Agon.csproj`
(`Godot.NET.Sdk/…`, nyní 4.8).

```bash
make                         # dotnet build
make test                    # testy síťové vrstvy, bez Godotu a bez serveru
make run GODOT=/cesta/godot  # spuštění klienta
make export-linux            # export do build/linux/ (potřebuje exportní šablony Godotu)
make export-windows          # export do build/windows/
```

Hotové exporty pro Linux a Windows vydává GitHub Actions po každém pushi do `main`
(`../.github/workflows/release.yml`) jako [Releases](https://github.com/laadiim/ups_final/releases);
.NET ani Godot k jejich spuštění potřeba nejsou. Při přechodu na novou verzi Godotu je třeba
ve workflow změnit i `GODOT_VERSION` a kontrolní součty. `Agon.sln` musí v repozitáři zůstat:
bez něj Godot export dokončí, ale vynechá z něj kód v C#.

Volby za `--` (např. `godot --path . -- --host 10.0.0.5 --nick pepa --connect`):

| Volba | Význam |
|-------|--------|
| `--host <adresa>`, `--port <n>`, `--nick <přezdívka>` | předvyplní obrazovku připojení |
| `--connect` | rovnou se připojí |
| `--autoplay` | vývojový režim: klient hraje sám náhodnými platnými tahy |
| `--create` | s `--autoplay` zakládá místnost, jinak vstupuje do čekající |
| `--matches <n>` | s `--autoplay` skončí po n zápasech |
| `--screenshots <adresář>` | ukládá snímky obrazovky |

Log klienta je v uživatelském adresáři Godotu (`~/.local/share/godot/app_userdata/Agon/agon-client.log`,
na Windows `%APPDATA%\Godot\app_userdata\Agon\`), poslední adresa a přezdívka v `settings.cfg` tamtéž.

## Architektura

```
src/Net/   protokol a stav, bez Godotu (překládá se i do tests/)
  Connection.cs    jedno spojení TCP (System.Net.Sockets): vlákno čtení, vlákno zápisu,
                   události do fronty pro hlavní vlákno
  LineFramer.cs    dělení na řádky, limit 1024 B, jen tisknutelné ASCII
  Blocks.cs        zpráva = příkaz + pole; skládání bloků SNAPSHOT/EVENTS/OPTIONS
  Fields.cs        čtení a kontrola polí podle typů protokolu (§2)
  GameModel.cs     stav hry podle SNAPSHOT a EVENTS, platné tahy z OPTIONS, nabídky
  Session.cs       stavový automat klienta (§5.3–§5.5): přihlášení, požadavky a odpovědi,
                   lobby, hra, PING/PONG, 15 s ticha, obnova spojení každé 2 s do 70 s
  Catalog.cs       jména a texty hrdinů a vylepšení podle id (patří do shared/data)
src/Ui/    Godot: App (přepíná obrazovky podle Session), ConnectScreen, LobbyScreen,
           GameScreen (BoardView, HeroToken, Hud, HeroPick, MatchResultView),
           StatusOverlay (nedostupný server/soupeř, hlášky), Autoplay (vývojový režim)
tests/     konzolová aplikace: jednotkové testy, falešný server, boti proti skutečnému serveru
```

**Paralelizace.** UI běží v hlavním vlákně Godotu. Každé spojení má vlákno čtení (připojení,
příjem, dělení na řádky) a vlákno zápisu (odesílání z fronty). Vlákna nic nesdílejí kromě
`ConcurrentQueue<NetEvent>`, kterou hlavní vlákno vybírá v `Session.Poll()` každý snímek.
Poll nikdy nečeká na síť, takže UI nezamrzne ani při výpadku. Každý pokus o připojení je
nový objekt `Connection`; události starého spojení se poznají a zahodí.

**Kontrola dat od serveru.** Každý řádek se kontroluje (znaky, délka, formát, počet polí,
rozsahy: pole na ploše, známá id, místo 0/1) a také to, zda dává smysl v aktuálním stavu
(např. `HERO_PICKED` v lobby, `OPTIONS` pro hráče, který není na tahu, odpověď bez
požadavku, klesající verze stavu). Při chybě klient zapíše řádek do logu, spojení ukončí,
ukáže „The server sent invalid data“ a sám se znovu nepřipojuje (§12.2).

**Výpadky.** 15 s bez zprávy, pád spojení nebo `BYE TIMEOUT` → obnova: nový pokus každé 2 s
se stejnou přezdívkou, pruh „The server is unreachable. Reconnecting…“ s odpočtem. Po 70 s
klient to vzdá a vrátí se na připojení. Výpadek soupeře (`OPPONENT_STATUS`) ukazuje pruh
s odpočtem 60 s a tahy se do návratu neposílají.

## Ověřeno

- `make test`: 18 testů (dělení řádků, pole, bloky, SNAPSHOT/EVENTS/OPTIONS, vstupy
  uživatele, falešný server: náhodná data, zpráva ve špatném stavu, výpadek a obnova,
  15 s ticha, vzdání po 70 s).
- `make bots`: dva klienti se `Session` odehrají proti serveru zápasy po sobě bez `ERROR`.
- Godot klient (`--autoplay`, dvě okna): celé zápasy po sobě; výpadek sítě na 25 s
  (automatická obnova a dohrání), na 80 s (soupeř dostane kontumaci a jde do lobby);
  zabití klienta a nové spuštění se stejnou přezdívkou (návrat do hry); náhodné bajty
  od falešného serveru (hláška, žádný pád).

Neověřeno: Windows a počítače v UC-326, export z Godotu (chybí exportní šablony).

Lokální hra (spuštění vlastního serveru s `--local`) zatím není: server `LOCAL` ještě neumí.

Podrobnější popis (anglicky) je v Obsidianu: `../docs/rules-vault/Client/`.
