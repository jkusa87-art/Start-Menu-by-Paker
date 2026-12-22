# Menu Start by Paker

![Menu Start by Paker](art/baner.png)

Klasyczne menu Start dla Windows 11. Darmowy program, bez konta; menu działa bez internetu.

[English](README.en.md) · [Pobierz](https://github.com/jkusa87-art/Start-Menu-by-Paker/releases/latest) · [pakersoft.com](https://pakersoft.com/?app=start-menu)

> **Wersja testowa – zapraszamy do testów!** Napisz, co działa, a co nie: pakersoft@gmail.com (podaj wersję Windows i dołącz zrzut ekranu).

## Co potrafi

- dwie kolumny jak w Windows 7 albo klasyczne, rozwijane menu
- otwieranie klawiszem Windows i przyciskiem Start
- wyszukiwanie programów i ustawień bez internetu, także bez polskich znaków
- przypinanie programów, całych folderów oraz własnych plików i folderów; kolejność zmienisz, przeciągając myszą
- ostatnie pliki: wspólna lista w prawej kolumnie, a pod prawym przyciskiem myszy pliki danego programu
- zmiana rozmiaru: przeciągnij górną lub prawą krawędź menu
- lista często używanych i oznaczenie „Nowy” przy świeżo zainstalowanych programach
- do wyboru: co robi przycisk zasilania i czy menu zaczyna się od pełnej listy programów
- 14 języków, jasny i ciemny motyw, wybór pozycji w prawej kolumnie, obsługa samą klawiaturą

Shift + klawisz Windows albo Shift + kliknięcie Start otwiera zwykłe menu systemowe.

## Warto wiedzieć

- Program działa osobno: nie zmienia plików systemu ani `explorer.exe`. Po jego zamknięciu od razu wraca menu systemowe.
- Gdy aktywne jest okno uruchomione jako administrator, klawisz Windows może otworzyć menu systemowe.
- Na dole okna ustawień jest pasek z innymi programami Paker; tylko on łączy się z internetem ([prywatność](PRIVACY.md)).
- Instalator nie ma podpisu cyfrowego, więc Windows może ostrzec przed nieznanym wydawcą.
- Program jest niezależny i nie jest powiązany z firmą Microsoft ani z projektami Classic Shell i Open-Shell.

## Budowanie

Na Linuksie: `apt install g++-mingw-w64-x86-64-posix nsis`, a potem `./build.sh`.

Licencja: [GPL v3](LICENSE.txt) · [Prywatność](PRIVACY.md) · [Składniki](NOTICE.md)
