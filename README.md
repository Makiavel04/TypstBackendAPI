# Typst Backend

Serveur C++ ([Drogon](https://github.com/drogonframework/drogon)) pour un éditeur collaboratif de documents Typst : gestion de projets, collaborateurs et tags, édition en temps réel via WebSocket, compilation Typst dans un conteneur Docker avec rendu PDF et logs.

Le front-end est dans un autre dépôt : <[lien](https://github.com/XverCVL/TypstFrontend)>.

## Fonctionnalités

- Authentification (mots de passe hachés avec Argon2, sessions)
- Projets, collaborateurs (droits lecture / édition) et tags
- Arborescence de fichiers : création, renommage, déplacement, suppression, import
- Édition collaborative : les diffs sont reçus par WebSocket, appliqués avec `patch`, puis diffusés aux autres utilisateurs
- Compilation Typst en continu dans un conteneur Docker (rendu `project.pdf` et `watch.log`)

## Prérequis

- Compilateur C++17 ou plus, CMake
- Drogon avec support sqlite3
- `sqlite3`, `patch`
- Docker (image : `ghcr.io/typst/typst:latest`)
- libargon2

## Installation

```bash
./init.sh --build   # crée la base, prépare data/{tmp,projects,exports}, compile, installe l'image docker et vide les containers précédents s'il en reste.
./run.sh               # lance le serveur
```

`install.sh` vide `data/tmp`, `data/projects` et `data/exports`, recrée la base : **ne pas l'utiliser sur des données à conserver** et télécharge l'image docker.
Options : `-y` (pas de confirmation), `--no-db`, `--build`.
Données de test : `bash sql/create_db.sh -a`.

## Configuration

## Configuration

Le serveur lit `config.json` à la racine du projet au démarrage.
Il faut donc le lancer depuis la racine (`./run.sh` le fait).
`config.yaml` est le modèle de référence fourni par Drogon et n'est pas chargé.

| Champ | Valeur par défaut | Rôle |
|---|---|---|
| `listeners[0].port` | `8081` | Port HTTP/WebSocket du serveur |
| `listeners[0].address` | `0.0.0.0` | Interface d'écoute |
| `db_clients[].filename` | `./data/typst_database.db` | Fichier SQLite (chemin relatif à la racine) |
| `db_clients[].number_of_connections` | `1` | Connexions par client (`default` et `sync` pointent sur la même base) |
| `app.enable_session` / `session_timeout` | `true` / `3600` | Sessions d'authentification (en secondes) |
| `app.session_same_site` | `Lax` | Attribut SameSite du cookie de session |
| `app.client_max_body_size` | `16M` | Taille maximale d'une requête (uploads) |

Les clés `PRAGMA foreign_keys = ON` et les en-têtes CORS (`Access-Control-Allow-Origin: *`)
sont définis dans `main.cc`, pas dans `config.json`.
Les dossiers de travail (`data/tmp`, `data/projects`, `data/exports`) sont fixés dans le code
(`Constants`) et créés par `install.sh`.

Le front attend l'API sous `/back/...` (voir `url_notice.md`).
En dev, le proxy Vite redirige `/back` vers `http://localhost:8081`.

## API

Voir `url_notice.md` pour la liste des routes. Résumé :

| Contrôleur | Rôle |
|---|---|
| `AuthController` | inscription, connexion, déconnexion |
| `ProjectController` | CRUD projets, export |
| `ProjectAccessController` | collaborateurs et droits |
| `ProjectWorkspaceController` | arbre, fichiers, logs, rendu |
| `TagController` | tags |
| `socketRoomController` | WebSocket `/back/projects/rooms?room=<id>` |

### Protocole WebSocket

Messages JSON avec une clé `action` : envoi d'un diff, changement de fichier, demande de nouveau rendu (timestamp) et de nouveau log (curseur). <détailler les clés de `jsonHelper.h`>.

## Architecture

```
controllers/  routes HTTP et WebSocket
services/     ProjectRoom, RoomManager, DockerHandler, contrôle d'accès
filters/      AuthFilter
utils/        helpers (JSON, chemins, Argon2, sessions)
sql/          init.sql, drop.sql, fake_data.sql, create_db.sh
data/         projects/, exports/, tmp/, base SQLite (non versionné)
```

Une `ProjectRoom` est créée à la première connexion sur un projet et supprimée quand le dernier utilisateur part. Elle applique les diffs toutes les 250 ms et pilote le conteneur Docker.

## Sécurité

Protection contre le path traversal (`FilepathHelper`), contrôle d'accès par projet, filtre d'authentification sur les routes.

## Tests

`./build/test/TypstBackend_test`

## Licence / Auteurs