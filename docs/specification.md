# GitMosaic specifikacija projekta


## Sadržaj
[[_TOC_]]

## UML dijagram klasa

```mermaid
classDiagram
    MainWindow --o "1" GitViewWindow
    GitViewWindow --o "1" MainWindow 
    GitViewWindow --* "1" GitTreeScene
    GitTreeScene --* "0..n" Node
    GitViewWindow --* "1" Repository
    Repository --* "1" Directory
    Repository --o "0..n" Commit
    Branch --o "1" Commit
    Directory --|> File
    Directory --> "0..n" File
    Commit --> "1" Author
    File --> "1" `File::Status`
    
    class MainWindow {
        - _ui: Ui::MainWindow
        - _gitViewWIndow: GitViewWindow

        - ~~slot~~ open() void
        - ~~slot~~ clone() void
        - ~~slot~~ new() void
        
        + openNewWindow(path: std::string) void
    }

    class GitViewWindow {
        - _ui: Ui::GitViewWindow
        - _repo: git::Repository
        - _model: QStandardItemModel
        - _gitTreeScene: GitTreeScene
        - _mainWindow: MainWindow

        - populateTree(parent: QStandardItem) void
    }

    class GitTreeScene {
        - _repo: git::Repository
        - _nodes: std::vector~Node~
    }

    class Node {
        - _x: int
        - _y: int
        - _commit: git::Commit
    }
    namespace git {
        class Repository {
            - _repo: git_repository
            - _dir: git::Directory
            - _branches: std::vector~git::Branch~
            - _initialCommit: git::Commit
            - _allCommits: std::unordered_map~std::string, git::Commit~
            
            + getDirectory() git::Directory
            + getBranches() std::vector~git::Branch~
            + getInitialCommit() git::Commit
            + clone(url: std::string, path: std::string) std::string$
            + new(path: std::string) std::string$
        }
    
        class Directory {
            - _files: std::vector~git::File~
            
            + getFiles() std::vector<git::File>
            + getStatus() git::File::Status
        }
    
        class File {
            - _path: std::filesystem::path
            - _repo: git::Ripository
            
            + getPath() std::string
            + getName() std::string
            + getParent() std::string
            + getStatus() git::File::Status
            + ~~virtual~~ priority() int
        }
    
        class Branch {
            - _branch: git_reference
            - _repo: git::Repository
            - _lastCommit: git::Commit
            
            - create() git::Branch
            + getLastCommit() git::Commit
            + getAllBranches() std::vector~git::Branch~$
        }
    
        class Commit {
            - _commit: git_commit
            - _parents: std::vector<git::Commit>
            - _children: std::vector<git::Commit>
            
            - create(commit: git_commit, repo: git::Repository) git::Commit$
            - getHash(commit: git_commit) std::string$
            
            + getHash() std::string
            + getParents() std::vector<git::Commit>
            + getChildren() std::vector<git::Commit>
            + getTimestamp() std::chrono::utc_clock::timestamp
            + getAuthor() git::Author
            + getMessage() std::string
        }
        
        class Author {
            - _name: std::string
            - _email: std::string
    
    
            + getName() std::string
            + getEmail() std::string
        }

        class `File::Status`{
            <<enumeration>>
            CURRENT
            MODIFIED
            ADDED
            IGNORED
        }
    }
```

## Slučajevi upotrebe
![Dijagram slučajeva upotrebe](./usecase_diagram.jpeg)


### Otvaranje repozitorijuma

```mermaid
sequenceDiagram
```

### Otvaranje postojećeg repozitorijuma

```mermaid
sequenceDiagram
```

### Kloniranje repozitorijuma

```mermaid
sequenceDiagram
```

### Kreiranje repozitorijuma
* **Kratak opis:** Korisnik iz glavnog prozora aplikacije bira lokaciju novog Git repozitorijuma, čime se inicijalizuje novi Git repozitorijum i otvara prozor za iscrtavanje Git stabla.

* **Akteri:** Korisnik

* **Preduslovi:** Aplikacija je pokrenuta i prikazuje glavni prozor.

* **Postuslovi** Inicijalizovan je novi repozitorijum u fajl sistemu korisnika.

* **Osnovni tok:**
  1. Korisnik bira dugme "New Repository" na glavnom prozoru aplikacije.
  2. Glavni prozor prikazuje dijalog za biranje lokalnog direktorijuma koji će postati Git repozitorijum.
  3. Glavni prozor od korisnika, preko dijaloga, dobija putanju izabranog direktorijuma.
  4. Glavni prozor uspešno inicijalizuje Git repozitorijum na odabranoj putanji.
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
    alt Inicijalizacija repo-a
        MainWindow -->> Repository: 4. Uspešna inicijalizacija repo-a
    else Neuspeh
        MainWindow -->> Korisnik: A2: Poruka o grešci
    end
    MainWindow ->> GitViewWindow: 5. Otvaranje prozora za prikaz
    activate GitViewWindow
    deactivate GitViewWindow
    deactivate MainWindow
    deactivate Korisnik
```

### Prikazivanje repozitorijuma

```mermaid
sequenceDiagram
```

### Prikazivanje fajlova

```mermaid
sequenceDiagram
```

### Prikazivanje Git stabla

```mermaid
sequenceDiagram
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
  * **A1:** Neočekivani izlazak iz programa: Ukoliko korisnik neočekivano izađe iz aplikacije, sve promene će biti sačuvane i zatvoriće se svi prozori
  * **A2:** Korisnik je uneo neispravno korisničko ime, korisniku se prikazuje greška i korisničko ime nije sačuvano
  * **A3:** Korisnik je uneo neispravnu e-mail adresu, korisniku se prikazuje greška i e-mail adresa nije sačuvana
  * **A4:** Korisnik je uneo neispravan link ka repozitorijumu, korisniku se prikazuje greška i adresa servera nije sačuvana

* **Podtokovi:** /
* **Specijalni zahtevi:** /
* **Dodatne informacije:** /

```mermaid
sequenceDiagram
    actor Korisnik
    Korisnik ->> RepoConfigWindow: Otvaranje prikaza za podešavanje repozitorijuma

    loop
        opt Podešavanje korisničkog imena
            RepoConfigWindow ->> RepoConfig: Podešavanje korisničkog imena
            alt korisničko ime je validno
                RepoConfig -->> RepoConfigWindow: Korisničko ime je sačuvano
            else korisničko ime nije validno
                RepoConfig -->> RepoConfigWindow: Korisniku se prikazuje greška i korisničko ime nije sačuvano
            end 
        end

        opt Podešavanje e-mail adrese
            RepoConfigWindow ->> RepoConfig: Podešavanje e-mail adrese
            alt E-mail adresa je validna
                RepoConfig -->> RepoConfigWindow: E-mail adresa je sačuvana
            else E-mail adresa nije validna
                RepoConfig -->> RepoConfigWindow: Korisniku se prikazuje greška i e-mail adresa nije sačuvana
            end
        end

        opt podešavanje linka servera
            RepoConfigWindow ->> RepoConfig: Podešavanje linka servera
            alt Link je validan
                RepoConfig -->> RepoConfigWindow: Adresa servera je sačuvana
            else Link nije validan
                RepoConfig -->> RepoConfigWindow: Korisniku se prikazuje greška i adresa servera nije sačuvana
            end
        end
    end

    RepoConfigWindow -->> Korisnik: Zatvaranje prikaza za podešavanje repozitorijuma  
```

### Izvršavanje Git komandi

```mermaid
sequenceDiagram
```
