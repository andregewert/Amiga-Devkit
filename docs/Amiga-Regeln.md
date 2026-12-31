# Amiga-Projekte – gemeinsame Hinweise für Claude

Gilt für alle Projekte, die `amiga-devkit` als Submodule einbinden (AmigaOS 3.2, Cross-Build
mit bebbos amiga-gcc unter `/opt/amiga`, NDK 3.2). Die `CLAUDE.md` des Projekts lädt diese
Datei mit `@amiga-devkit/docs/Amiga-Regeln.md` und legt fest, was davon abweicht.
Für Programme mit ReAction-Oberfläche gilt zusätzlich `amiga-devkit/docs/ReAction-Styleguide.md`.

## amiga-devkit

- Submodule im Projektverzeichnis `amiga-devkit/`, auf ein Tag gepinnt. Nicht im Submodule
  ändern; Änderungen gehören ins Repository `~/Dokumente/amiga-devkit`, dort committen und
  taggen, dann im Projekt `git -C amiga-devkit checkout <tag>` und `git add amiga-devkit`.
- `tools/amigaicons.py`: Workbench-Icons (klassisch, Modern Icons, NewIcons). Eingebaute Motive:
  `drawer`, `readme`, `license`, `install`, `tiles`. Eigene Motive meldet das Projekt mit
  `register(role, classic, modern, newicon)` an (`tools/mkicons.py` bzw. `tools/icons.py`).
- `tools/catcomp.py`: Kataloge (`.cd`/`.ct` → `strings.h` und `.catalog`).
- `tools/distlib.py`: Bausteine für `tools/mkdist.py` (Kopieren, README nach ISO-8859-1,
  Icons des Archivs mit `Icons/<Stil>/`-Sätzen, `lha`). `copy_devkit()` legt das Devkit in die
  Quellen, falls ein Projekt sie doch ins Archiv nimmt (siehe unten).
- `tools/mkguide.py`: macht aus Markdown (UTF-8) ein Handbuch als AmigaGuide, wahlweise zweisprachig
  (englisch und deutsch, gleiche Struktur). Was es versteht, steht in seinem Kopf. Die Referenz aus
  Doxygen-Kommentaren macht dagegen `doxy2guide.py` (`DOXYGEN_GUIDE`).
- `src/natsort.c/.h`: natürliche Sortierung von Namen (`natural_compare()`, `natural_order()`):
  Zahlen als Ganzes, Umlaute wie der Grundbuchstabe. Reines C ohne C-Bibliothek; das Projekt
  übersetzt die Datei selbst mit. Für Listen, die der Anwender sieht, statt eigener Vergleiche
  benutzen. Host-Test in `src/natsort_test.c`.
- `src/tooltypes.c/.h` (reines C, Host-Test in `src/tooltypes_test.c`) und `src/icontypes.c/.h`
  (Amiga): Tooltypes in Icons schreiben, statt eigener Funktionen. `icontypes_merge()` speichert
  die Einstellungen eines Programms und lässt fremde Zeilen und die Bilddaten von NewIcons in Ruhe,
  `icontypes_open()` und `icontypes_write()` sind für einen Editor aller Zeilen. Zum Lesen einzelner
  Werte genügt `FindToolType()`.
- `make/charcheck.mk`: Ziel `charcheck` für die Dateien in `LATIN1`.
- `claude/settings.json`: Vorlage für den Hook, der nach jedem Write/Edit `make charcheck`
  ausführt; gehört als `.claude/settings.json` ins Projekt.

## Dokumentation

- Alle Dateien, Funktionen (auch `static`), Typen und Schnittstellen-Makros haben
  Doxygen-Kommentare im Javadoc-Stil; öffentliche Klassen und Bibliotheken werden in ihrem
  Header dokumentiert statt in Autodocs. Regeln und Beispiele: `docs/Dokumentation.md`
  (`@amiga-devkit/docs/Dokumentation.md`). `make docs` muss ohne Warnung durchlaufen.
- Die README ist für Anwender und bleibt kurz; technisches Wissen steht im Code-Kommentar oder,
  wenn es mehrere Module betrifft, in `TECHNICAL.md` (siehe „Wohin welches Wissen gehört“ in
  `docs/Dokumentation.md`).

## Zeichenkodierung: ISO-8859-1

- Alles, was auf den Amiga geht oder von Amiga-Werkzeugen gelesen wird (Quellen, Header,
  Kataloge, Testdateien, `package/`, `LICENSE`, `Makefile`), ist **ISO-8859-1**. Niemals UTF-8
  in diese Dateien schreiben. Welche Verzeichnisse das sind, steht in `LATIN1` im `Makefile`.
- UTF-8 bleiben: `README*.md`, `CLAUDE.md`, `AGENTS.md`, `TECHNICAL.md`, `docs/*.md`,
  `tools/*.py`, `.claude/`.
- Neue Dateien dort ebenfalls in ISO-8859-1 anlegen. Wenn Umlaute nötig sind, die Datei mit
  Python schreiben (`open(p, 'w', encoding='latin-1')`) oder hinterher mit
  `iconv -f UTF-8 -t ISO-8859-1` umwandeln. In HTML-Dateien Entities (`&auml;` …) bevorzugen.
- Namen richtig schreiben, auch in C-Quellen: „André Gewert“ (é als 0xE9), nicht „Andre“.
  Sonst in C-Kommentaren möglichst ASCII.
- `make charcheck` (Teil von `make`) findet UTF-8-Sequenzen. Schlägt der Hook an, die genannte
  Datei sofort umwandeln.

## Bauen

- Bibliotheksbasen explizit mit `= NULL` initialisieren, sonst werden es COMMON-Symbole, die die
  Auto-Open-Stubs aus `libstubs.a` nachziehen.
- Programme setzen ihren Stack selbst (`__stack`, gelinkt mit `-Wl,-u,___stkinit`): Von der
  Workbench gibt ein Projekt-Icon oft nur 4 KB, zu wenig für ReAction, ASL und Datatypes.
  Große Puffer trotzdem nicht unnötig auf den Stack legen.
- Ohne Konsole gestartete Programme (Workbench) brauchen keine stdio-Funktionen (`sprintf` …):
  Sonst zieht libnix seine Konsolen-Initialisierung für den Workbench-Start nach.
- Code für 68020–68060 mit `-m68020-60 -mtune=68060` übersetzen: Ohne `-mtune=68060` erzeugt
  bebbos gcc 64-Bit-`mulu.l`/`divu.l` (z. B. für `x/255`), die der 68060 nur emuliert.
  In Pixel- und anderen heißen Schleifen keine `long long`-Arithmetik.

## Testen

- Logik, die ohne Amiga-Bibliotheken auskommt, als reines ANSI-C halten und mit Host-Tests
  (ASan/UBSan) in `make check` prüfen. Referenzausgaben (`.expected`) nach einer gewollten
  Änderung mit `make check-update` erneuern und den Diff prüfen, bevor sie eingecheckt werden.
- Vor einem Commit: `make` (enthält `charcheck`) und `make check`.
- GUI-Tests auf dem Amiga (Amiberry) macht der Benutzer selbst. Amiberry nicht mit seiner
  Konfiguration oder seinem Festplatten-Image starten. Ungetestete Annahmen über
  ReAction-Klassen im Bericht kennzeichnen. Commit-Nachrichten enthalten keine Aussagen zu
  gemachten oder fehlenden Tests.
- Fehlt ein Feature auf dem Amiga, das auf dem Host funktioniert, zuerst prüfen, welche Version
  geladen ist (`Version <datei> FULL`): Eine installierte oder residente alte Bibliothek/Klasse
  überdeckt den frischen Build. Alte Kopien entfernen bzw. mit `Avail FLUSH` aus dem Speicher
  werfen, erst dann im Code nach Fehlern suchen.

## Versionen und Aminet-Paket

- Versionsnummern (`$VER`, Version, Revision und Datum einer Bibliothek) werden nur zu einem
  offiziellen Release erhöht, bewusst und auf Ansage des Benutzers, nicht bei jeder Änderung
  oder jedem Build. Das Release bekommt eine neue Nummer, damit der Installer alte Versionen
  ersetzt. Zwischen zwei Releases bleibt die Nummer stehen; Entwicklungs-Builds lassen sich
  am Build-Verzeichnis bzw. am Datum der Datei unterscheiden, nicht an der Version.
- Datumsangaben (`$VER`, `$Id`, Bibliotheksdatum) immer `TT.MM.JJJJ`, Tag und Monat zweistellig
  mit führender Null, z. B. `01.10.2026`.
- `package/<Name>.readme` ist die Aminet-Readme: ISO-8859-1, Zeilen höchstens 78 Zeichen.
  Für Anwender sichtbare Änderungen knapp englisch (`History`) **und** deutsch
  (`Versionsgeschichte`) unter der kommenden Version eintragen; `Version:` wird mit dem
  Release angepasst. Kein `Replaces:`, solange Archivname und Aminet-Verzeichnis gleich
  bleiben.
- `make dist` baut `dist/<Name>.lha` mit `tools/mkdist.py`.
- **Keine Quellen im Archiv:** Weder die eigenen noch die der Abhängigkeiten müssen beiliegen
  oder ohne Git bauen. Die Aminet-Readme verweist stattdessen auf das GitHub-Repository, das Tag
  des Releases und `git clone --recursive` (GitHubs „Source code (zip)“ enthält keine Submodule).
  Im Paket einer Klasse oder Bibliothek liegen Header und Referenz für Entwickler weiterhin bei.
- **Lizenzen bleiben im Archiv:** die eigene `LICENSE` und die Texte aller Komponenten, die in den
  ausgelieferten Programmen stecken (z. B. `Licenses/<Name>.license`). Verlangt eine Lizenz, die
  Quellen mitzuliefern oder anzubieten (GPL, LGPL), gilt das weiterhin.
- Neue Funktionen in `README.md` **und** `README.de.md` knapp für Anwender dokumentieren
  (Stichpunkt, Tooltype-Tabelle); Einzelheiten in Code-Kommentar oder `TECHNICAL.md`.

## Icons

- Namen der Stile: Unsere selbst gezeichneten Farbicons heißen **„Modern Icons“**, als Ordner, Stil
  und Skript `ModernIcons` (`Icons/ModernIcons`, `UseModernIcons`). „GlowIcons“ ist der Name eines
  fremden Stils, den sie nicht treffen: nicht in Installern, Archiven oder READMEs für sie benutzen,
  sondern nur, wenn das Dateiformat gemeint ist (Farbicons ab OS 3.5, IFF `FORM ICON`).
- Icons von Martin „Mason“ Merz (gelieferte Dateien, nicht selbst gezeichnet) heißen
  **„Masonicons“**. Seinen Namen und <http://masonicons.info/> nennen; sie stehen nicht unter der MIT-Lizenz.
- Neben den Dateien eines Archivs liegen die **Modern Icons**, denn sie enthalten das klassische Bild
  für eine Workbench ohne farbige Piktogramme. Hat das Projekt eigene Masonicons in
  `icons/Masonicons/` (aufgebaut wie die erzeugten Sätze), nimmt `package_icons()` von selbst diese und
  legt sie als weiteren Satz mit `UseMasonicons` ins Archiv. Der Installer wählt denselben Stil vor.
- Beim Wechsel auf Devkit v1.8 (vorher hieß der Stil `GlowIcons`): Installer, Texte und eigene
  Verweise auf `Icons/GlowIcons` anpassen, `icons/GlowIcons` entfernen und `make icons` ausführen.
- Klassische Icons (4 Farben) schreibt `amigaicons.py` mit `GFLG_GADGBACKFILL`: Die Fläche in
  Farbe 0, die den Rand berührt, ist ab icon.library V44 transparent. Das Motiv darum nicht mit
  Farbe 0 umschließen, sonst bleibt der graue Kasten.
- Die Dateien in `icons/` sind Beispiele zum Ansehen auf dem Amiga und werden mit
  `make icons` erzeugt, nie von Hand bearbeitet.
- NewIcons: Bildbreite 42 und 14 Farben sind Absicht (Paletten- und Zeilenenden fallen auf
  7-Bit-Grenzen), siehe Kommentare in `amigaicons.py`. Gezeichnet im Stil des NewIcons-Pakets
  (`Box`: isometrisch, Treppenkanten aus Pixelpaaren, Palette des Pakets, Werkzeuge und
  Schubladen auf einem Sockel), eigene Motive, keine Pixel aus dem Paket. Ausgewählt zeigen
  NewIcons ein leicht geändertes Bild, kein abgedunkeltes: jedes NewIcons-Motiv zeichnet beide
  Zustände (`sel`).
