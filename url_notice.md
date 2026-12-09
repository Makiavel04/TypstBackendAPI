# Documentation des URL et messages API

Documentation relevée dans les routes et réponses actuellement définies par le backend.

## Base URL

Configuration locale actuelle :

```text
HTTP : http://localhost:8081
WS   : ws://localhost:8081
```

En production, privilégier HTTPS et WSS. Les routes protégées utilisent la session Drogon : le client doit conserver le cookie reçu après l'inscription ou la connexion et le renvoyer dans les requêtes suivantes, y compris lors du handshake WebSocket.

Les exemples ci-dessous utilisent des corps JSON (`Content-Type: application/json`).

## Authentification

| Méthode | URL | Corps de requête | Réponse de succès |
|---|---|---|---|
| `POST` | `/back/register` | `{"username":"alice","password":"..."}` | `200` — `{"action":"login","message":"Register successful"}` |
| `POST` | `/back/login` | `{"username":"alice","password":"..."}` | `200` — `{"action":"login","message":"Login successful"}` |

L'inscription et la connexion stockent `userId` dans la session. Ces routes refusent actuellement avec `401` un utilisateur qui possède déjà une session authentifiée. Les identifiants invalides renvoient également `401`.

## Projets

Toutes ces routes nécessitent une session authentifiée.

| Méthode | URL | Corps de requête | Réponse de succès |
|---|---|---|---|
| `POST` | `/back/projects` | `{"projectName":"Mon projet"}` | `201` |
| `GET` | `/back/projects/list` | Aucun | `200` |
| `DELETE` | `/back/projects/{idProject}/delete` | Aucun | `200` |

Création :

```json
{
  "action": "create_project",
  "project_name": "Mon projet",
  "project_id": 42
}
```

Liste :

```json
{
  "action": "project_list",
  "projects": [
    {
      "project_id": 42,
      "project_name": "Mon projet",
      "isWriteable": true
    },
    {
      "project_id": 57,
      "project_name": "Projet partagé",
      "isWriteable": false
    }
  ]
}
```

Suppression :

```json
{
  "action": "delete_project",
  "project_id": 42
}
```

## Gestion des droits

Ces routes nécessitent une session authentifiée. Le propriétaire du projet est autorisé à gérer les accès.

| Méthode | URL | Corps de requête | Réponse de succès |
|---|---|---|---|
| `POST` | `/back/projects/{idProject}/access/update` | `{"targetUsername":"bob","isWriteable":false}` | `200` |
| `DELETE` | `/back/projects/{idProject}/access/revoke` | `{"targetUsername":"bob"}` | `200` |

Mise à jour :

```json
{
  "action": "access_updated",
  "user": "bob",
  "project": 42,
  "isWriteable": false
}
```

Révocation :

```json
{
  "action": "access_revoked",
  "user": "bob",
  "project": 42
}
```

La route de révocation attend `targetUsername` dans le corps JSON de la requête `DELETE`.

## Espace de travail

Ces routes nécessitent une session authentifiée et un accès au projet. La lecture demande le droit de lecture ; les opérations de création, suppression, renommage et déplacement demandent le droit d'écriture.

| Méthode | URL | Paramètres/corps | Réponse de succès |
|---|---|---|---|
| `GET` | `/back/project/{id}/workspace/tree` | Aucun | `200`, arborescence JSON |
| `GET` | `/back/project/{id}/workspace/file?filename=main.typ` | Query : `filename` | `200`, contenu brut du fichier |
| `PUT` | `/back/project/{id}/workspace/create` | `{"filename":"chapitre.typ","type":"file"}` ou `type: "directory"` | `200`, corps vide |
| `DELETE` | `/back/project/{id}/workspace/delete?fileId=3` | Query : `fileId` | `200`, corps vide |
| `POST` | `/back/project/{id}/workspace/rename` | `{"fileId":3,"newFilename":"intro.typ"}` | `200`, corps vide |
| `POST` | `/back/project/{id}/workspace/move` | `{"fileId":3,"newPath":"chapitres/intro.typ"}` | `200`, corps vide |

Exemple d'arborescence :

```json
{
  "action": "tree",
  "content": {
    "name": "42",
    "id": 1,
    "type": "directory",
    "children": [
      {
        "name": "main.typ",
        "id": 2,
        "type": "file"
      }
    ]
  }
}
```

La réponse de `/file` est le fichier lui-même, pas un objet JSON. L'arborescence est disponible si le projet est ouvert dans une room ; sinon, le contrôleur peut répondre `404`.

### À vérifier : doubles barres obliques

Le préfixe du workspace se termine actuellement par `/`, et les suffixes des routes commencent aussi par `/`. La concaténation produit littéralement des chemins tels que :

```text
/back/project/{id}/workspace//tree
/back/project/{id}/workspace//file
```

Les URL dans le tableau ci-dessus montrent la forme attendue avec une seule barre oblique. Vérifier le routage Drogon ou harmoniser les déclarations avant de figer ces URL côté frontend.

## WebSocket collaboratif

Route :

```text
GET /back/projects/rooms?room=42&name=alice&filename=main.typ
```

Exemple d'URL locale :

```text
ws://localhost:8081/back/projects/rooms?room=42&name=alice&filename=main.typ
```

Le handshake utilise le cookie de session. Les paramètres de query lus par le serveur sont :

| Paramètre | Rôle |
|---|---|
| `room` | ID du projet |
| `name` | Nom affiché/loggé pour l'utilisateur |
| `filename` | Fichier de travail initial |

Messages client vers serveur :

```json
{
  "action": "diff",
  "patch": "..."
}
```

```json
{
  "action": "switch_file",
  "filename": "chapitre.typ"
}
```

Messages serveur possibles :

```json
{
  "action": "diff",
  "patch": "..."
}
```

```json
{
  "action": "tree"
}
```

```json
{
  "action": "error",
  "message": "..."
}
```

```json
{
  "action": "access_revoked",
  "user": "alice",
  "project": 42
}
```

Le message `{"action":"tree"}` est une notification de changement de l'arborescence ; il ne contient pas l'arbre. Le client doit appeler la route HTTP `/tree` pour le récupérer.

## Format courant des erreurs

Les erreurs JSON construites par le helper utilisent généralement cette forme :

```json
{
  "action": "error",
  "message": "User not authenticated."
}
```

Les statuts HTTP dépendent du cas : `400` pour une requête invalide, `401` pour une session absente/invalide, `403` pour une opération interdite, `404` pour un projet ou accès introuvable, et `500` pour une erreur serveur.

## Endpoints non déclarés actuellement

- Aucune route de déconnexion explicite n'est déclarée.
- Aucune route HTTP de compilation Typst n'est déclarée dans les contrôleurs consultés.

