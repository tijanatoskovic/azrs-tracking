# GitMosaic specifikacija projekta

## UML dijagram klasa

```mermaid
classDiagram
    MainWindow --* GitViewWindow
    GitViewWindow --* GitTreeScene
    GitTreeScene --* Node
    GitViewWindow --* `git::Repository`
    `git::Repository` --* `git::Directory`
    `git::Repository` --o `git::Commit`
    `git::Branch` --o `git::Commit`
    `git::Directory` --> `git::File`
    `git::Commit` --> `git::Author`
    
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
    
    class `git::Repository` {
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

    class `git::Directory` {
        - _files: std::vector~git::File~
        
        + getFiles() std::vector<git::File>
        + getStatus() git::File::Status
    }

    class `git::File` {
        - _path: std::filesystem::path
        - _repo: git::Ripository
        
        + getPath() std::string
        + getName() std::string
        + getParent() std::string
        + getStatus() git::File::Status
        + ~~virtual~~ priority() int
    }

    class `git::Branch` {
        - _branch: git_reference
        - _repo: git::Repository
        - _lastCommit: git::Commit
        
        - create() git::Branch
        + getLastCommit() git::Commit
        + getAllBranches() std::vector~git::Branch~$
    }

    class `git::Commit` {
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
    
    class `git::Author` {
        - _name: std::string
        - _email: std::string


        + getName() std::string
        + getEmail() std::string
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

```mermaid
sequenceDiagram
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

```mermaid
sequenceDiagram
```

### Izvršavanje Git komandi

```mermaid
sequenceDiagram
```
