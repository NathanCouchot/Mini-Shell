# Mini-Shell

Un interpréteur de commandes (shell) basique écrit en C, conçu pour exécuter des commandes classiques avec le support de plusieurs fonctionnalités avancées telles que la redirection, les tubes (pipes) et l'exécution en arrière-plan.

## Fonctionnalités

- **Exécution de commandes simples** : Lance des programmes standards (ex: `ls`, `pwd`, `echo`, etc.).
- **Commandes internes (built-ins)** :
  - `cd` : Changer de répertoire courant (supporte `cd` sans argument pour retourner au répertoire utilisateur `HOME`).
  - `exit` : Quitter le minishell.
- **Redirection des entrées/sorties** :
  - `>` : Rediriger la sortie standard vers un fichier (écrase le fichier s'il existe).
  - `>>` : Rediriger la sortie standard vers un fichier (ajoute à la fin du fichier).
  - `<` : Lire l'entrée standard depuis un fichier.
- **Tubes (Pipes)** : `|` permet de chaîner l'exécution de deux commandes, la sortie de la première devenant l'entrée de la seconde (ex: `ls -l | grep txt`).
- **Processus en arrière-plan** : L'ajout de `&` à la fin d'une commande permet de l'exécuter en tâche de fond sans bloquer le shell.
- **Gestion des signaux** :
  - Le shell principal ignore `Ctrl+C` (`SIGINT`) pour ne pas se fermer accidentellement.
  - Les processus enfants (en avant-plan) peuvent être interrompus avec `Ctrl+C`.
  - Nettoyage automatique des processus zombies en arrière-plan grâce à la gestion du signal `SIGCHLD`.

## Prérequis et Compilation

### Prérequis
- Un compilateur C (comme `gcc` ou `clang`).
- Un système d'exploitation de type UNIX (Linux, macOS, WSL) car le programme utilise les appels système POSIX (`fork`, `execvp`, `pipe`, `dup2`, etc.).

### Compilation

Pour compiler le minishell depuis le terminal, placez-vous dans le répertoire du projet et exécutez la commande suivante :

```bash
gcc -o minishell shell.c
```

### Exécution

Lancez l'exécutable généré :

```bash
./minishell
```

Le prompt s'affichera avec le chemin du répertoire courant, indiquant que le minishell est prêt à recevoir vos commandes.

## Exemples d'utilisation

```bash
# Commande simple avec arguments
/home/user/Mini-Shell> ls -la

# Redirection de sortie
/home/user/Mini-Shell> echo "Bonjour le monde" > test.txt

# Redirection d'entrée et de sortie
/home/user/Mini-Shell> sort < mots.txt > mots_tries.txt

# Utilisation d'un tube (pipe)
/home/user/Mini-Shell> cat shell.c | grep include

# Exécution en arrière-plan
/home/user/Mini-Shell> sleep 10 &
```

## Structure du Code Source

Le fichier `shell.c` est structuré autour des fonctions principales suivantes :
- **`readLine()`** : Récupère la saisie de l'utilisateur.
- **`parseLine()`** : Découpe la ligne saisie en un tableau de chaînes de caractères (arguments).
- **`analyzeCommand()`** : Inspecte la commande pour identifier les marqueurs de pipes (`|`) ou d'exécution en arrière-plan (`&`), et remplit la structure `Parts`.
- **`handleRedirect()`** : Gère les opérateurs de redirection (`>`, `>>`, `<`) et reconfigure les descripteurs de fichiers standard avant l'exécution du programme.
- **`executeSimpleCommand()`** / **`executePipedCommand()`** : S'occupent de la création des processus via `fork()`, de la mise en place des tubes, et de l'exécution finale avec `execvp()`.
- **`executeCommand()`** : Intercepte les commandes built-in (`cd`, `exit`) ou délègue aux fonctions d'exécution appropriées.
