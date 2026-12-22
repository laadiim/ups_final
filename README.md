# Agon – semestrální práce KIV/UPS

Tahová hra pro dva hráče, architektura klient-server.

| Adresář   | Obsah |
|-----------|-------|
| `server/` | server v C++ (`make`), viz [`server/README.md`](server/README.md) |
| `client/` | klient v Godot/C# (`make`), viz [`client/README.md`](client/README.md) |
| `shared/` | protokol a sdílená data hry |
| `docs/`   | Obsidian (`docs/rules-vault/`, anglicky): API pravidel, protokol, testování serveru, klient |
| `notes/`  | poznámky (`notes/protocol.md` je starý anglický návrh, neplatí) |

Popis protokolu: [`shared/protocol.md`](shared/protocol.md), formát zpráv ve stylu ASN.1:
[`shared/protocol.asn1`](shared/protocol.asn1). Dokumentace:
[`docs/dokumentace/dokumentace.pdf`](docs/dokumentace/dokumentace.pdf) (sestaví ji `python3 docs/dokumentace/build.py`).

Stav: server umí celou hru přes síť a splňuje body zadání, které se ho týkají (ověřeno
skriptem `server/tools/robustness.py`, viz [`server/README.md`](server/README.md)).
Klient (Godot/C#) hraje celé zápasy přes server, zvládá výpadky a neplatná data
(viz [`client/README.md`](client/README.md)); chybí lokální hra.
