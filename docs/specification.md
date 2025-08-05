# GitMosaic specifikacija projekta

## Sadržaj

[[_TOC_]]

## UML dijagram klasa

```mermaid
classDiagram
    MainWindow --o "1" GitViewWindow
    MainWindow -- SettingsDialog
    GitViewWindow --* "1" GitTreeScene
    GitViewWindow --* "1" Repository
    GitTreeScene -- `GitTreeScene::Node`
    GitTreeScene --* "0..n" GitTreeNode
    GitTreeScene --* "0..n" GitTreeLine
    GitTreeScene --* "0..n" GitTreeLabel
    GitTreeLabel --* "0..n" GitTreeBranch 

    Object --|> Repository
    Object --|> Branch
    Object --|> Commit
    Object --|> Config
    Config --|> RepositoryConfig
    File --|> Directory

    Repository --* "1" Directory
    Repository --o "0..n" Commit
    RepositoryConfig --* "0..n" `RepositoryConfig::Remote`
    Branch --o "1" Commit
    Directory --> "0..n" File
    Commit --> "1" Author
    File --> "1" `File::Status`
    File --> "1" `File::Type`

    namespace ui {
        class MainWindow {
            - _ui: Ui::MainWindow
            - _gitViewWIndow: ui::GitViewWindow
            - ~~slot~~ open() void
            - ~~slot~~ clone() void
            - ~~slot~~ newRepository() void
            - ~~slot~~ config() void

            + openNewWindow(path: std::string) void
        }

        class GitViewWindow {
            - _ui: Ui::GitViewWindow
            - _repo: git::Repository
            - _model: QStandardItemModel
            - _gitTreeScene: GitTreeScene
            - _mainWindow: MainWindow
            - _watcherThread: std::thread
            - _deletedFiles: std::vector~std::string~
            - populateTree(parent: QStandardItem) void

            - ~~slot~~ backToMainWindow() void
            - ~~slot~~ createCommit() void
            - ~~slot~~ createNewBranch() void
            - ~~slot~~ showContextMenu(point: QPoint) void
            - ~~slot~~ addFile(file: git::File) void
            - ~~slot~~ handleComboBox(idx: int) void
            - ~~slot~~ redraw() void
            - ~~slot~~ updateFileTree() void
            - ~~slot~~ pull() void
            - ~~slot~~ push() void
            - ~~slot~~ repoSettings() void

            + ~~signal~~ gitRedraw() void
            + ~~signal~~ filesRedraw() void
        }

        class GitTreeScene {
            - _repo: git::Repository
            - _nodeCount: int
            - _nodes: std::vector~GitTreeNode~
            - _lines: std::vector~GitTreeLine~
            - _labels: std::vector~GitTreeLabel~
            - calculatePositions() std::vector~ui::GitTreeScene::Node~
            - toSceneCoords(coords: QPoint) QPoint
            - reset() void

            + draw() void
        }

        class `GitTreeScene::Node` {
            + commit: git::Commit
            + position: QPoint
            + parents: std::vector~int~
        }

        class GitTreeNode {
            - _commit: git::Commit
            - _x: float
            - _y: float
            - ~~slot~~ checkout() void
            - ~~slot~~ revert() void
            - ~~slot~~ amend() void

            + getCommit() git::Commit
            + contextMenuEvent(event: QGraphicsSceneContextMenuEvent) void
        }

        class GitTreeLine {
            - _p1: QPoint
            - _p2: QPoint
        }

        class GitTreeLabel {
            - _commit: git::Commit
            - _color: QColor
            - _position: QPoint
            - _maxX: int
            - _colorIndicator: QGraphicsRectItem
            - _branches: std::vector~ui::GitTreeBranch~
            - _commitMessage: QGraphicsTextItem

            + getBranches() std::vector~ui::GitTreeBranch~
            + addBranch(branch: git::Branch, active: bool) void
        }

        class GitTreeBranch {
            - _active: bool
            - _text: QString
            - _textLabel: QGraphicsTextItem
            - _branch: git::Branch
            - _position: QPoint
            - droppedBranch(other: ui::GitTreeBranch) void
            - pixmap() QPixmap
            - ~~slot~~ checkout() void
            - ~~slot~~ merge(other: ui::GitTreeBranch) void
            - ~~slot~~ rebase(other: ui::GitTreeBranch) void

            # dropEvent(event: QGraphicsSceneDragDropEvent) void
            # dragEnterEvent(event: QGraphicsSceneDragDropEvent) void
            # dragLeaveEvent(event: QGraphicsSceneDragDropEvent) void
            # mousePressEvent(event: QGraphicsSceneMouseEvent) void
            # contextMenuEvent(event: QGraphicsSceneContextMenuEvent) void

            + getBranch() git::Branch
        }
        
        class SettingsDialog {
            - _ui: Ui::SettingsDialog
            - _repo: git::Repository
            - setupLocalTab() void
            - setupGlobalTab() void
            - setupTable(config: git::RepositoryConfig) void
            - formatRow(row: int, firstCol: std::string, secondCol: std::string) void
            - ~~slot~~ applySettings() void
            - ~~slot~~ addRemote() void
            - ~~slot~~ deleteRemote() void
        }
    }

    namespace git {
        class Object {
            - _repo: *git_repository
            - _branch: *git_branch
            - _commit: *git_commit
        }

        class Repository {
            - _dir: git::Directory
            - _gitDir: git::Directory
            - _branches: std::vector~git::Branch~
            - _initialCommit: git::Commit
            - _allCommits: std::unordered_map~std::string, git::Commit~
            - _statuses: std::map~std::string, File::Status~
            - _fileCallbacks: std::vector~FileCallback~
            - _gitCallbacks: std::vector~GitCallback~
            - _deletedFiles: std::vector~std::string~
            - _config: RepositoryConfig
            - _uvEvents: std::vector~uv_fs_event_t~
            - _uvLoop: uv_loop_t
            - fileHandle(filename: std::string) void
            - gitHandle() void

            + getDirectory() git::Directory
            + getFileStatuses() std::map~std::string, File::Status~
            + getDeletedFiles() std::vector~std::string~
            + getBranches() std::vector~git::Branch~
            + getInitialCommit() git::Commit
            + getCommits() std::map~std::string, git::Commit~
            + getAuthor() git::Author
            + getConfig() git::Config
            + findCommitByOid(oid: std::string) Commit
            + findCurrentHead() git::Commit
            + findCurrentBranch() git::Branch
            + addBranch(branchName: std::string) git::Branch
            + add(file: git ::File) void
            + commit(message: std::string, author: git::Author) void
            + push() void
            + pull() void
            + stashPush() void
            + stashPop() void
            + updateFiles() void
            + updateCommits() void
            + updateFileStatus() void
            + addFileCallback(callback: git::Repository::FileCallback) void
            + addGitCallback(callback: git::Repository::GitCallback) void
            + loop() void
            + stop() void
            + cloneRepository(url: std::string, path: std::string) std::string$
            + newRepository(path: std::string) std::string$
        }

        class Branch {
            - _repo: git::Repository
            - _lastCommit: git::Commit
            - create() git::Branch
            %% TODO
            + getName() std::string
            + getRepository() git::Repository
            + getLastCommit() git::Commit
            + merge() void
            + rebase() void
            + checkout() void
            + getAllBranches() std::vector~git::Branch~$
        }

        class Commit {
            - _parents: git::Commit::set
            - _children: git::Commit::set
            - create(commit: git_commit, repo: git::Repository) git::Commit$
            - getHash(commit: git_commit) std::string$
            %% TODO: isMerged
            + getHash() std::string
            + getChildren() std::vector~git::Commit~
            + getParents() std::vector~git::Commit~
            + getTimestamp() std::chrono::system_clock::time_point
            + getAuthor() git::Author
            + getMessage() std::string
            + amend(author: git::Author, msg: std::string) void
            + checkout() void
            + revert(author: git::Author, msg: std::string) void
        }

        class Config {
            - _config: git_config
            - getGlobalConfig() git_config$

            + get(conf: std::string) T
            + set(conf: std::string, value: int) void
            + set(conf: std::string, value: std::string) void
            + global() Config$
        }

        class RepositoryConfig {
            - _repo: git::Repository
            - _remotes: std::vector~git::RepositoryConfig::Remote~
            - getRepoConfig(repo: git::Repository) git_config$

            + getRemotes() std::vector~git::RepositoryConfig::Remote~
            + addRemote(name: std::string, url: std::string) void
            + deleteRenite(remote: git::RepositoryConfig::Remote)  void
        }

        class `RepositoryConfig::Remote` {
            _ _remote: git_remote
            _ _repo: git::Repository

            + getName() std::string
            + getUrl() std::string
            + setUrl(const std::string &url) void
        }

        class Author {
            - _name: std::string
            - _email: std::string
            + getName() std::string
            + getEmail() std::string
        }

        class File {
            - ~~virtual~~ priority() int
            # _path: std::filesystem::path
            # _repo: git::Ripository
            + getPath() std::string
            + getName() std::string
            + getParent() std::string
            + getStatus() git::File::Status
        }

        class Directory {
            - _files: std::vector~git::File~
            + getFiles() std::vector~git::File~
            + getStatus() git::File::Status
            + recurse(callback: git::Directory::callback) void
        }

        class `File::Status` {
            <<enumeration>>
            CURRENT
            MODIFIED
            ADDED
            IGNORED
        }

        class `File::Type` {
            <<enumeration>>
            DIRECTORY
            FILE
        }
    }
```

## Slučajevi upotrebe

![Dijagram slučajeva upotrebe](./usecase_diagram.jpeg)

### Otvaranje repozitorijuma

* **Kratak opis:** Korisnik bira način otvaranja repozitorijuma iz glavnog prozora aplikacije.
* **Akteri:** Korisnik
* **Preduslovi:** Aplikacija je pokrenuta i prikazuje glavni prozor.
* **Postuslovi:** Otvoren je repozitorijum.
* **Osnovni tok:**

    1. Korisnik bira dugme iz glavnog prozora.
        - 1.1. Ako je Korisnik odabrao dugme "Open":
            - 1.1.2. Prelazi se na slučaj upotrebe "Otvaranje postojećeg repozitorijuma".
        - 1.2. Ako je Korisnik odabrao dugme "Clone":
            - 1.2.1. Prelazi se na slučaj upotrebe "Kloniranje repozitorijuma".
        - 1.3. Ako je Korisnik odabrao dugme "New":
            - 1.3.1. Prelazi se na slučaj upotrebe "Kreiranje repozitorijuma".

* **Alternativni tokovi:** /
* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram
    actor Korisnik
    participant MainWindow
    participant QFileDialog
    participant CloneDialog

    activate Korisnik
    Korisnik ->> MainWindow: 1. Izbor dugmeta
    activate MainWindow

    opt Dugme "Open"
        MainWindow ->> QFileDialog: 2. Otvara se fajl dijalog
        activate QFileDialog
        QFileDialog -->> MainWindow: 3. Povratak na MainWindow
        deactivate QFileDialog
    end

    opt Dugme "Clone"
        MainWindow ->> CloneDialog: 4. Otvara se clone dijalog
        activate CloneDialog
        CloneDialog -->> MainWindow: 5. Povratak na MainWindow
        deactivate CloneDialog
    end

    opt Dugme "New"
        MainWindow ->> QFileDialog: 6. Otvara se fajl dijalog
        activate QFileDialog
        QFileDialog -->> MainWindow: 7. Povratak na MainWindow
        deactivate QFileDialog
    end

    MainWindow -->> Korisnik: 8. Povratak
    deactivate MainWindow
    deactivate Korisnik

```

### Otvaranje postojećeg repozitorijuma

* **Kratak opis:** Korisnik bira dugme "Open" iz glavnog prozora što mu omugućava da otvori Git repozitorijum.
* **Akteri:** Korisnik
* **Preduslovi:** Prikazan je glavni prozor i Git repozitorijum već postoji.
* **Postuslovi:** Repozitorijum je uspešno otvoren.
* **Osnovni tok:**
    1. Korisnik bira dugme "Open" dostupno u glavnom prozoru.
    2. Otvara se fajl dijalog.
    3. Korisnik bira vec postojeći Git repozitorijum.
    4. Otvara se prozor za prikaz Git stabla.

* **Alternativni tokovi:**
    * **A1:** Korisnik zatvara fajl dijalog, što ga vraća na glavni prozor.
    * **A2:** Pokušaj otvaranja direktorijuma koji nije pod kontrolom verzije rezultuje pojavom poruke o neuspelom otvaranju.

* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
 sequenceDiagram
    actor Korisnik
    activate Korisnik
    activate MainWindow
    Korisnik ->> MainWindow: 1. Klik na dugme "Open"
    activate QFileDialog
    MainWindow ->> QFileDialog: 2. Otvara se fajl dijalog
    alt Korisnika bira iz fajl dijaloga
        alt Korisnik bira vec postojeći Git repozitorijum
            activate GitViewWindow
            QFileDialog ->> GitViewWindow: 3. Otvara se prozor za prikaz Git stabla
        else A2. Pokusaj otvaranja dir. koji nije pod kontrolom verzija
            QFileDialog -->> Korisnik: 4. Poruka o grešci
        end
        deactivate GitViewWindow
    else A1. Korisnik zatvara fajl dijalog
        QFileDialog -->> MainWindow: 5. Povratak na MainWindow
        deactivate QFileDialog
    end

    MainWindow -->> Korisnik: 6. Povratak
    deactivate MainWindow
    deactivate Korisnik

```

### Kloniranje repozitorijuma

* **Kratak opis:** Korisnik prosleđuje URL i putanju i aplikacija sa datog URL-a klonira repozitorijum na datu putanju.
* **Akteri:** Korisnik
* **Preduslov:** Korisnik je izabrao dugme "Clone".
* **Postuslov:** Repozitorijum je kloniran sa prosleđenog URL-a na odgovarajuću putanju.
* **Osnovni tok:**
    - 1\. Aplikacija prikazuje dijalog za unos URL-a sa kog se klonira repozitorijum i putanje na koju će se
      repozitorijum klonirati.
    - 2\. Korisnik unosi URL u polje za unos.
    - 3\. Korisnik bira između dugmadi "Open", "Cancel" i "OK".
        - 3.1. Ukoliko korisnik izabere dugme "Open", otvara se fajl dijalog za izbor putanje.
            - 3.1.1. Korisnik bira putanju na koju želi da smesti klonirani repozitorijum.
            - 3.1.2. Izabrana putanja se ispisuje unutar polja za unos.
            - 3.1.3. Prelazi se na korak 3.
        - 3.2. Ukoliko korisnik izabere dugme "Cancel":
            - 3.2.1. Zatvara se dijalog za unos URL-a i putanje i aplikacija prikazuje glavni meni.
            - 3.2.2. Prelazi se na slučaj upotrebe "Otvaranje repozitorijuma".
        - 3.3. Ukoliko korisnik izabere dugme "OK":
            - 3.3.1. Ukoliko su uneti neispravan URL ili putanja, obaveštava se korisnik.
                - 3.3.1.1. Aplikacija upozorava korisnika da ne može da klonira repozitorijum na datu putanju.
                - 3.3.1.2. Ukoliko korisnik izabere dugme "OK":
                    - 3.3.1.2.1. Zatvara se prozor sa upozorenjem i aplikacija prikazuje glavni meni.
                    - 3.3.1.2.2. Prelazi se na slučaj upotrebe "Otvaranje repozitorijuma".
            - 3.3.2. Prelazi se na korak 4.
    - 4\. Prelazi se na slučaj upotrebe "Prikazivanje repozitorijuma".

* **Alternativni tokovi:** /
* **Podtokovi:** /
* **Specijalni zahtevi:** Aplikacija je povezana na internet radi dohvatanja repozitorijuma sa udaljenog servera.
* **Dodatne informacije:** /

```mermaid
sequenceDiagram
    actor Korisnik
    participant MainWindow
    participant CloneDialog
    participant QFileDialog
    participant QMessageBox

    activate Korisnik

    Korisnik ->> MainWindow: 1. Klik na dugme "Clone"
    activate MainWindow

    MainWindow ->> CloneDialog: 2. Otvara se dijalog za unos URL-a i putanje
    activate CloneDialog

    loop Korisnik bira dugme
        alt Dugme

            opt Dugme "Open"
                activate QFileDialog
                CloneDialog ->> QFileDialog: 3. Korisnik bira putanju
                QFileDialog -->> CloneDialog: 4. Ispis izabrane putanje
            end
            deactivate QFileDialog

            opt Dugme "Cancel"
                CloneDialog -->> MainWindow: 5. Povratak na glavni meni
            end

            opt Dugme "OK"
                alt Ispravni URL i putanja
                    activate GitViewWindow
                    CloneDialog ->> GitViewWindow: 6. Prikaz repozitorijuma
                    deactivate GitViewWindow
                else Neispravan URL ili putanja
                    activate QMessageBox
                    CloneDialog ->> QMessageBox: 7. Obaveštenje o pogrešnoj putanji

                    opt Dugme "OK" u QMessageBox-u
                        QMessageBox -->> CloneDialog: 8. Izlaz iz obaveštenja
                        deactivate QMessageBox
                    end
                end
            end

            else Korisnik zatvara CloneDialog
            CloneDialog -->> MainWindow: 9. Povratak na glavni meni
        end
    end

    MainWindow -->> Korisnik: 10. Povratak

    deactivate CloneDialog
    deactivate MainWindow
    deactivate Korisnik
```

### Kreiranje repozitorijuma

* **Kratak opis:** Korisnik iz glavnog prozora aplikacije bira lokaciju novog Git repozitorijuma, čime se inicijalizuje
  novi Git repozitorijum i otvara prozor za iscrtavanje Git stabla.
* **Akteri:** Korisnik
* **Preduslovi:** Aplikacija je pokrenuta i prikazuje glavni prozor.
* **Postuslovi** Inicijalizovan je novi repozitorijum u fajl sistemu korisnika.

* **Osnovni tok:**
    1. Korisnik bira dugme "New Repository" na glavnom prozoru aplikacije.
    2. Glavni prozor prikazuje dijalog za biranje lokalnog direktorijuma koji će postati Git repozitorijum.
    3. Glavni prozor od korisnika, preko dijaloga, dobija putanju izabranog direktorijuma.
    4. Glavni prozor inicijalizuje Git repozitorijum na odabranoj putanji.
    5. Glavni prozor otvara prozor za prikaz Git stabla Git repozitorijuma koji je inicijalizovan.

* **Alternativni tokovi:**
    * **A1:** Korisnik zatvara fajl dijalog, što ga vraća na početni prozor i Git repozitorijum se ne inicijalizuje.
    * **A2:** Neuspešno inicijalizovanje Git repozitorijuma, o čemu se korisnik obaveštava putem message box-a.

* **Podtokovi:** /

* **Specijalni zahtevi:** /

* **Dodatne informacije:** /

```mermaid
sequenceDiagram
    actor Korisnik
    activate Korisnik
    activate MainWindow
    Korisnik ->> MainWindow: 1. Klik na dugme "New Repository"
    MainWindow ->>+ QFileDialog:  2. Biranje direktorijuma
    activate QFileDialog
    alt Korisnik bira
        QFileDialog -->> MainWindow: 3. Odabran direktorijum
    else Korisnik zatvara dijalog
        QFileDialog -->> Korisnik: A1: Povratak na početak
    end
    deactivate QFileDialog
    create participant Repository
    MainWindow ->> Repository: 4. Inicijalizacija repo-a
    alt Uspešno inicijalizovanje
        Repository -->> MainWindow: 5. Putanja do uspešno inicijalizovanog repo-a
        activate Repository
        MainWindow ->> GitViewWindow: 6. Otvaranje prozora za prikaz
    else Neuspešno inicijalizovanje
        MainWindow -->> Korisnik: A2: Poruka o grešci
    end
    deactivate Repository
    activate GitViewWindow
    deactivate GitViewWindow
    deactivate MainWindow
    deactivate Korisnik
```

### Prikazivanje repozitorijuma
* **Kratak opis:** Aplikacija prikazuje prozor sa vizuelnom reprezentacijom repozitorijuma. Korisnik može da podešava repozitorijum i izvršava Git komande.
* **Akteri:** Korisnik
* **Preduslovi:** Otvoren repozitorijum.
* **Postuslovi:** Dostupan je vizuelni prikaz repozitorijuma.
* **Osnovni tok:**

    1. Aplikacija prikazuje prozor sa čije leve strane se nalaze fajlovi, a desne Git stablo otvorenog repozitorijuma.
    2. Ako Korisnik želi da izvršava Git komande:
        - 2.1. Prelazi se na slučaj upotrebe "Izvršavanje Git komandi". Po završetku prelazi se na korak 1.
    3. Ako Korisnik želi da podešava repozitorijum:
        - 3.1. Prelazi se na slučaj upotrebe "Podešavanje repozitorijuma". Po završetku prelazi se na korak 1.

* **Alternativni tokovi:** /
* **Podtokovi:** /
* **Specijalni zahtevi:** /

```mermaid
sequenceDiagram
    actor Korisnik
    participant MainWindow
    participant GitViewWindow
    participant RepoConfigWindow

    activate Korisnik
    Korisnik ->> MainWindow: 1. Otvaranje prozora za prikaz repozitorijuma
    activate MainWindow
    MainWindow ->> GitViewWindow: 2. Prikaz repozitorijuma
    activate GitViewWindow

    opt Korisnik želi da izvrši Git komandu
        loop Izvrsavanje Git komandi
            GitViewWindow ->> GitViewWindow: 3. Izvrsena Git komanda
        end
    end

    opt Korisnik želi da podešava repozitorijum
        GitViewWindow ->> RepoConfigWindow: 4. Podesava se repozitorijum
        activate RepoConfigWindow
        RepoConfigWindow-->> GitViewWindow: 5. Podesen repozitorijum
        deactivate RepoConfigWindow

    end

    GitViewWindow -->> MainWindow: 6. Povratak na MainWindow preko MenuBara
    deactivate GitViewWindow
    MainWindow -->> Korisnik: 7. Povratak
    deactivate MainWindow
    deactivate Korisnik
```
### Prikazivanje fajlova
* **Kratak opis:** Pregled svih fajlova koji se nalaze u Git repozitorijumu u opadajućem redosledu, sa pregledom trenutnog statusa svakog fajla
* **Akteri:** Korisnik
* **Preduslov:** Repozitorijum je otvoren
* **Postuslov:** Prikaz svih fajlova datog Git repozitorijuma
* **Glavni tok:**
    1. Korisnik otvara bilo koji direktorijum
    2. Prikaz svih fajlova/poddirektorijuma
    3. Ako korisnik modifikuje fajl:
        - 3.1. Promena boje fajla u odnosu na njegov status

* **Alternativni tokovi:** /
* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram

    actor Korisnik
    participant GitViewWindow
    participant gitFilesView

    activate Korisnik
    Korisnik ->>+ GitViewWindow: 1. Prikaz datog repozitorijuma
    activate GitViewWindow
    GitViewWindow ->> gitFilesView: 2. Korisnik otvara direktorijum
    activate gitFilesView
    loop
        opt Korisnik otvara poddirektorijum
            gitFilesView ->> gitFilesView: 3. Prikaz fajlova podidrektorijuma
        end

        opt Korisnik modifikuje fajl
            gitFilesView ->> gitFilesView: 4. Promena boje fajla
        end

    end

    gitFilesView -->> GitViewWindow: 5. Povratak
    deactivate gitFilesView
    GitViewWindow -->> Korisnik: 6. Povratak
    deactivate GitViewWindow
    deactivate Korisnik
```

### Prikazivanje Git stabla
* **Kratak opis:** Vizualizacija Git stabla sa čvorovima koji predstavljaju commit-ove na svojim granama
* **Akteri:** Korisnik
* **Preduslov:** Repozitorijum je otvoren
* **Postuslov:** Prikaz Git stabla datog Git repozitorijuma
* **Glavni tok:**
    1. Prikazuje se Git stablo sa čvorovima za svaki commit i granama koje ih povezuju
    2. Ukoliko korisnik želi interakciju sa čvorovima:
        - 2.1. Git stablo se ažurira u realnom vremenu

* **Alternativni tokovi:** /
* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram

actor Korisnik
    participant GitViewWindow
    participant gitTreeScene

    activate Korisnik
    Korisnik ->> GitViewWindow: 1. Prikaz datog repozitorijuma
    activate GitViewWindow
    GitViewWindow ->> gitTreeScene: 2. Prikaz stabla repozitorijuma
    activate gitTreeScene

    loop
        opt Korisnik interaktuje sa čvorom
            gitTreeScene ->> gitTreeScene: 3. Git stablo se ažurira
        end
    end


    gitTreeScene -->> GitViewWindow: 4. Povratak
    deactivate gitTreeScene
    GitViewWindow -->> Korisnik: 5. Povratak
    deactivate GitViewWindow
    deactivate Korisnik
```

### Podešavanje repozitorijuma

* **Kratak opis:** Podešavanje osnovnih opcija vezanih za repozitorijume poput adrese servera i korisničkih naloga
* **Akteri:** Korisnik
* **Preduslov:** Repozitorijum je otvoren
* **Postuslov:** Sva podešavanja su primenjena i korisnik se vraća na prikaz repozitorijuma
* **Osnovni tok:**
    1. Korisnik otvara prozor za podešavanje repozitorijuma
    2. Promenom polja `korisničko ime` podešava se korisničko ime za buduće commitove
    3. Promenom polja `e-mail` podešava se e-mail za buduće commitove
    4. Promenom polja `remote` menja se link ka serveru koji se koristi za pull/push

* **Alternativni tokovi:**
    * **A1:** Neočekivani izlazak iz programa: Ukoliko korisnik neočekivano izađe iz aplikacije, sve promene će biti
      sačuvane i zatvoriće se svi prozori
    * **A2:** Korisnik je uneo neispravno korisničko ime, korisniku se prikazuje greška i korisničko ime nije sačuvano
    * **A3:** Korisnik je uneo neispravnu e-mail adresu, korisniku se prikazuje greška i e-mail adresa nije sačuvana
    * **A4:** Korisnik je uneo neispravan link ka repozitorijumu, korisniku se prikazuje greška i adresa servera nije
      sačuvana

* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram
    actor Korisnik
    activate Korisnik
    Korisnik ->>+ RepoConfigWindow: 1. Otvaranje prikaza za podešavanje repozitorijuma

    loop
        opt Podešavanje korisničkog imena
            RepoConfigWindow ->>+ Repository: 2. Podešavanje korisničkog imena
            alt korisničko ime je validno
                Repository -->> RepoConfigWindow: 3. Korisničko ime je sačuvano
            else korisničko ime nije validno
                Repository -->>- RepoConfigWindow: 4. Korisniku se prikazuje greška i korisničko ime nije sačuvano
            end
        end

        opt Podešavanje e-mail adrese
            RepoConfigWindow ->>+ Repository: 5. Podešavanje e-mail adrese
            alt E-mail adresa je validna
                Repository -->> RepoConfigWindow: 6. E-mail adresa je sačuvana
            else E-mail adresa nije validna
                Repository -->>- RepoConfigWindow: 7. Korisniku se prikazuje greška i e-mail adresa nije sačuvana
            end
        end

        opt podešavanje linka servera
            RepoConfigWindow ->>+ Repository: 8. Podešavanje linka servera
            alt Link je validan
                Repository -->> RepoConfigWindow: 9. Adresa servera je sačuvana
            else Link nije validan
                Repository -->>- RepoConfigWindow: 10. Korisniku se prikazuje greška i adresa servera nije sačuvana
            end
        end
    end

    RepoConfigWindow -->>- Korisnik: 11. Zatvaranje prikaza za podešavanje repozitorijuma
    deactivate Korisnik
```

### Izvršavanje Git komandi

* **Kratak opis:** Interaktivno izvršavanje Git komandi
* **Akteri:**  Korisnik
* **Preduslovi:** Prikazan prozor sa iscrtanim Git stablom
* **Postuslovi:** Efekat interaktivnog izvršavanja komandi je isti kao i kod klasičnih Git komandi
* **Osnovni tok:**
    - 1. Komande koje se odnose na grane
        - 1.1. Prevlačenjem poslednjeg čvora sa grane A na poslednji čvor grane B korisniku se prikazuju 3 polja:
            - 1.1.1. merge - realizuje se merge sa grane A na granu B
            - 1.1.2. rebase - realizuje se rebase grana A i B na B
            - 1.1.3. cancel - korak 1.
        - 1.2. checkout - kliklom na granu A, pozicioniramo se na nju
    - 2. Komande koje se odnose na čvorove koje predstavljaju commit
        - 2.1. Klikom na čvor prikazuje se prozor sa 2 polja:
            - 2.1.1. git-revert - izvršava se komanda git-revert
            - 2.1.2. git commit --amend - izvršava se komanda git commit --amend
            - 2.1.3. cancel - korak 1
        - 2.2. Prelaskom kursora preko čvora, korisniku se prikazuju osnovne informacije o komitu
    - 3. Komande vezane za fajlove
        - 3.1. Klikom na fajl korisniku se prikazuju 2 polja:
            - 3.1. git-add - dodavanje fajla u staging area-u
            - 3.2. cancel - korak 1
    - 4. Korisnik ima opciju da klikne na dugme "Commit"
        - 4.1. Ako je pritisnuto dugme, prikazuje se prozor sa mogućnostima za:
            - 4.1.1. unos grane - korisnik unosi granu na kojoj želi taj komit
            - 4.1.2. zadavanje poruke - korisnik unosi poruku o komitu
            - 4.1.3. cancel - korak 1

* **Alternativni tokovi:**
    * **A1:** Neočekivani izlazak iz programa: Ukoliko korisnik neočekivano izađe iz aplikacije, sve promene će biti
      sačuvane i zatvoriće se svi prozori.

* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram

    actor Korisnik
    participant GitViewWindow
    participant GitTreeScene
    participant GitFilesView

    activate GitViewWindow
    activate Korisnik
    Korisnik ->> GitViewWindow: 1. Prikaz datog repozitorijuma


    loop
        activate GitTreeScene
        opt Korisnik bira komandu
            opt Korisnik bira komandu za granu
                GitViewWindow ->> GitTreeScene: 2. Komande za grane
                alt Korisnik prevlači poslednji čvor
                    opt
                        GitTreeScene ->> GitTreeScene: 3. merge
                    end
                    opt
                        GitTreeScene ->> GitTreeScene: 4. rebase
                    end
                    opt
                        GitTreeScene ->> GitTreeScene: 5. cancel
                    end
                else Korisnik koristi checkout
                GitTreeScene ->> GitTreeScene: 6. checkout
                end
            end

            opt Korisnik bira komandu za čvor
                alt
                    GitViewWindow ->> GitTreeScene: 7. Klik na čvor
                    opt
                        GitTreeScene ->> GitTreeScene: 8. git-revert
                    end
                    opt
                        GitTreeScene ->> GitTreeScene: 9. git commit --amend
                    end
                    opt
                        GitTreeScene ->> GitTreeScene: 10. cancel
                    end
                else Prelazak preko čvora
                    GitTreeScene ->> GitTreeScene: 11. Prikaz informacija o komitu
                end

            end

            opt Korisnik ima opciju da klikne na dugme "Commit"
                opt pritisnuto je dugme
                    GitTreeScene ->> GitTreeScene: 12. Dodata je grana na kojoj želimo taj komit i njegova poruka
                end
            end

            deactivate GitTreeScene

            opt Komande vezane za fajlove
                activate GitFilesView
                opt Klik na fajl
                    opt klik na polje za dodavanje
                        GitFilesView ->> GitFilesView: 13. git-add - dodavanje fajla u staging area-u
                    end
                    opt klik na cancel
                        GitFilesView -->> GitViewWindow: 14. Klik na cancel
                    end
                end
                deactivate GitFilesView
            end



        end

    end
    GitViewWindow -->> Korisnik: 15. Povratak
    deactivate GitViewWindow
    deactivate Korisnik
```
