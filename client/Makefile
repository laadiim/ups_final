# Klient Agon (Godot 4 / C#). Překlad stačí s .NET SDK 10; spuštění a export potřebují
# Godot .NET (mono) ve stejné verzi jako Godot.NET.Sdk v Agon.csproj.
#
#   make                  přeloží klienta (dotnet build)
#   make test             testy síťové vrstvy (bez Godotu, bez serveru)
#   make bots PORT=4242   dva klienti odehrají zápasy proti běžícímu serveru
#   make run              spustí klienta (GODOT=cesta/k/godot)
#   make export-linux     export do build/linux/ (potřebuje exportní šablony)
#   make export-windows   export do build/windows/

GODOT ?= godot
PORT ?= 4242
MATCHES ?= 3

.PHONY: all build test bots run import export-linux export-windows clean

all: build

build:
	dotnet build Agon.csproj

test:
	dotnet run --project tests

bots:
	dotnet run --project tests -- bot $(PORT) $(MATCHES)

# Godot si při prvním otevření projekt naimportuje (.godot/)
import:
	$(GODOT) --headless --path . --import

run: build
	$(GODOT) --path .

export-linux: import
	mkdir -p build/linux
	$(GODOT) --headless --path . --export-release "Linux" build/linux/agon.x86_64

export-windows: import
	mkdir -p build/windows
	$(GODOT) --headless --path . --export-release "Windows Desktop" build/windows/agon.exe

clean:
	rm -rf bin obj tests/bin tests/obj build .godot/mono
