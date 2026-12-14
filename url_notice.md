# Référence API HTTP et WebSocket

Cette documentation décrit les routes et formats présents dans le backend.

## Configuration et authentification

En configuration locale (`config.json`) :

```text
HTTP : http://localhost:8081
WS   : ws://localhost:8081
```

Le backend utilise une session serveur Drogon, pas un token dans le JSON. Après `register` ou `login`, le client doit conserver et renvoyer le cookie de session reçu dans `Set-Cookie` pour les requêtes protégées et le handshake WebSocket. La session expire après 3600 secondes et est configurée avec `SameSite=Lax`.

Les appels navigateur depuis une autre origine nécessitent une attention particulière : le backend renvoie `Access-Control-Allow-Origin: *` sans autoriser les credentials. Le navigateur ne pourra donc pas utiliser ce cookie cross-origin comme une session avec credentials.

Les paramètres de corps sont lus dans un objet JSON (`Content-Type: application/json`). Les champs requis absents, vides ou de type invalide renvoient généralement `400` avec :

```json
{
  "action": "error",
  "message": "..."
}
```

`id`, `idProject` et `fileId` désignent des entiers. Les booléens JSON sont `true` ou `false`.

# API HTTP

## AuthController

Ces routes ne requièrent pas le filtre `AuthFilter`. Une session existante empêche toutefois de refaire une inscription ou une connexion.

### `POST /back/register`

- **Arguments (JSON body)** :
  - `username` (string, requis)
  - `password` (string, requis)
- **Conditions** : aucune session déjà authentifiée ; le nom d’utilisateur doit pouvoir être inséré en base.
- **Succès `200`** : crée le compte et ajoute `userId` à la session.

```json
{"action":"login","message":"Register successful"}
```

- **Erreurs** : `400` corps/champs invalides ; `401` session déjà authentifiée ; `500` erreur de hachage ou de base de données.

### `POST /back/login`

- **Arguments (JSON body)** :
  - `username` (string, requis)
  - `password` (string, requis)
- **Conditions** : aucune session déjà authentifiée ; identifiants correspondant à un compte.
- **Succès `200`** : ajoute `userId` à la session et renvoie :

```json
{"action":"login","message":"Login successful"}
```

- **Erreurs** : `400` corps/champs invalides ; `401` session déjà authentifiée ou identifiants incorrects ; `500` erreur de base de données.

### `POST /back/logout`

- **Arguments** : aucun.
- **Conditions** : session authentifiée.
- **Succès `200`** : efface la session.

```json
{"action":"logout","message":"Logout successful."}
```

- **Erreur** : `401` si l’utilisateur n’est pas authentifié.

### `GET /back/auth/check`

- **Arguments** : aucun.
- **Conditions** : session authentifiée.
- **Succès `200`** :

```json
{"action":"login","message":"User is authenticated."}
```

- **Erreur** : `401` si l’utilisateur n’est pas authentifié.

## UserController

### `GET /back/users/search?pattern=...`

- **Arguments (query)** :
  - `pattern` (string, requis) : recherche partielle, insensible à la casse.
- **Conditions** : session authentifiée. Le résultat est limité à 10 utilisateurs.
- **Succès `200`** :

```json
{
  "action": "users_list",
  "users": [
    {"id": 12, "username": "alice"}
  ]
}
```

- **Erreurs** : `400` paramètre manquant/invalide ; `401` non authentifié ; `500` erreur de base de données.

## ProjectController

Toutes les routes de ce contrôleur nécessitent une session authentifiée.

### `POST /back/projects/create`

- **Arguments (JSON body)** :
  - `projectName` (string, requis)
- **Conditions** : session authentifiée ; nom de projet insérable en base.
- **Succès `201`** : crée le projet, son fichier `main.typ` et l’accès propriétaire.

```json
{"action":"create_project","project_name":"Mon projet","id":42}
```

- **Erreurs** : `400` création ou attribution d’accès impossible ; `500` erreur de base de données ou de système de fichiers.

### `DELETE /back/projects/{idProject}/delete`

- **Arguments (path)** :
  - `idProject` (entier, requis)
- **Conditions** : session authentifiée ; l’utilisateur doit être propriétaire du projet.
- **Succès `200`** :

```json
{"action":"delete_project","id":42}
```

- **Erreurs** : `404` projet absent ou utilisateur non propriétaire ; `500` erreur de suppression du dossier ou de base de données.

### `GET /back/projects/list`

- **Arguments** : aucun.
- **Conditions** : session authentifiée.
- **Succès `200`** : projets auxquels l’utilisateur a accès.

```json
{
  "action": "project_list",
  "projects": [
    {
      "id": 42,
      "project_name": "Mon projet",
      "canWrite": true,
      "owner_id": 7,
      "owner_name": "alice"
    }
  ]
}
```

- **Erreur** : `500` erreur de base de données.

### `GET /back/projects/{idProject}/users`

- **Arguments (path)** :
  - `idProject` (entier, requis)
- **Conditions** : session authentifiée ; accès en lecture au projet.
- **Succès `200`** :

```json
{
  "action": "users_list",
  "users": [
    {"id": 7, "username": "alice", "canWrite": true},
    {"id": 12, "username": "bob", "canWrite": false}
  ]
}
```

- **Erreurs** : `404` projet absent ou accès refusé ; `500` erreur de base de données.

### `GET /back/projects/{idProject}/export`

- **Arguments (path)** :
  - `idProject` (entier, requis)
- **Conditions** : session authentifiée ; accès en lecture au projet ; PDF d’export présent.
- **Succès `200`** : contenu du fichier PDF (réponse binaire, pas JSON).
- **Erreurs** : `404` accès/projet refusé ou fichier export absent ; `500` erreur lors du contrôle d’accès.

## ProjectAccessController

Les deux routes requièrent une session. Seul le propriétaire du projet peut accorder ou révoquer les accès. Le propriétaire ne peut pas être ajouté ou retiré comme utilisateur cible.

### `POST /back/projects/{idProject}/access/update`

- **Arguments** :
  - Path : `idProject` (entier, requis)
  - JSON body : `targetId` (entier, requis), `canWrite` (booléen, requis)
- **Conditions** : l’utilisateur connecté est propriétaire ; l’utilisateur cible et le projet existent.
- **Succès `200`** :

```json
{
  "action": "access_updated",
  "user": 12,
  "project": 42,
  "canWrite": false
}
```

- **Erreurs** : `400` corps/champs invalides ; `404` cible/projet invalide ou accès non modifiable ; `500` erreur de base de données.

### `DELETE /back/projects/{idProject}/access/revoke?targetId=12`

- **Arguments** :
  - Path : `idProject` (entier, requis)
  - Query : `targetId` (entier, requis)
- **Conditions** : l’utilisateur connecté est propriétaire ; un accès existe pour la cible ; la cible n’est pas le propriétaire.
- **Succès `200`** :

```json
{"action":"access_revoked","user":12,"project":42}
```

- **Erreurs** : `400` paramètre invalide/manquant ; `404` accès absent ou demande non autorisée ; `500` erreur de base de données.

## ProjectWorkspaceController

Le préfixe des routes de fichiers est `/back/projects/{id}/workspace` (`id` est l’identifiant du projet). Toutes les routes demandent une session et un accès au projet. Les opérations sur les fichiers requièrent également que l’utilisateur soit connecté à la room du projet via WebSocket.

### `GET /back/projects/{id}/workspace/tree`

- **Arguments (path)** : `id` (entier, requis).
- **Conditions** : accès en lecture ; room ouverte ; utilisateur présent dans cette room.
- **Succès `200`** :

```json
{
  "action": "tree",
  "content": {
    "name": "42",
    "id": 1,
    "isMain": false,
    "type": "directory",
    "children": [
      {"name": "main.typ", "id": 2, "isMain": true, "type": "file"}
    ]
  }
}
```

Les identifiants d’éléments (`id`) servent aux routes de lecture, modification, suppression et sélection de fichier.

- **Erreurs** : `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` projet/room absent ou accès refusé ; `400` chemin de projet invalide.

### `GET /back/projects/{id}/workspace/file?fileId=2`

- **Arguments** :
  - Path : `id` (entier, requis)
  - Query : `fileId` (entier, requis ; identifiant provenant de l’arborescence)
- **Conditions** : accès en lecture ; room ouverte ; utilisateur présent dans cette room ; fichier existant dans le projet.
- **Succès `200`** : contenu brut du fichier (pas d’enveloppe JSON).
- **Erreurs** : `400` paramètre/chemin invalide ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès, room, identifiant de fichier ou fichier absent.

### `PUT /back/projects/{id}/workspace/create`

- **Arguments** :
  - Path : `id` (entier, requis)
  - JSON body : `filename` (string, chemin relatif requis), `type` (string requis : `"file"` ou `"directory"`)
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur présent dans la room ; chemin relatif autorisé.
- **Succès `201`** : corps vide ; diffuse une notification de changement d’arborescence.
- **Erreurs** : `400` champs invalides ou type différent de `file`/`directory` ; `401` non authentifié ; `404` projet/accès/room absent ; `403` utilisateur non connecté à la room ; `500` erreur de création.

### `DELETE /back/projects/{id}/workspace/delete?fileId=3`

- **Arguments** :
  - Path : `id` (entier, requis)
  - Query : `fileId` (entier, requis)
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur présent dans la room ; l’élément existe et n’est ni le fichier principal ni un dossier contenant le fichier principal.
- **Succès `200`** : corps vide ; diffuse une notification de changement d’arborescence.
- **Erreurs** : `400` suppression interdite ou erreur de fichier ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès, room ou fichier absent.

### `POST /back/projects/{id}/workspace/rename`

- **Arguments** :
  - Path : `id` (entier, requis)
  - JSON body : `fileId` (entier, requis), `newFilename` (string, nom relatif requis)
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur présent dans la room ; l’élément existe ; le nouveau nom ne doit pas déplacer l’élément dans un autre dossier.
- **Succès `200`** : corps vide ; diffuse une notification d’arborescence. Si le fichier principal est renommé, le chemin principal est mis à jour.
- **Erreurs** : `400` paramètres invalides ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room absent ; `500` erreur de renommage.

### `POST /back/projects/{id}/workspace/move`

- **Arguments** :
  - Path : `id` (entier, requis)
  - JSON body : `fileId` (entier, requis), `newPath` (string, chemin relatif de destination requis)
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur présent dans la room ; destination dans le projet et non existante ; un dossier ne peut pas être déplacé dans lui-même.
- **Succès `200`** : corps vide ; diffuse une notification d’arborescence. Si le fichier principal est déplacé, son chemin est mis à jour.
- **Erreurs** : `400` paramètres invalides ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room absent ; `500` erreur de déplacement.

### `POST /back/projects/{idProject}/mainfile`

- **Arguments** :
  - Path : `idProject` (entier, requis)
  - JSON body : `newMainFileId` (entier, requis ; `id` d’un fichier de l’arborescence)
- **Conditions** : session authentifiée ; utilisateur propriétaire du projet ; fichier présent dans le projet.
- **Succès `200`** :

```json
{"action":"change_main_file","id":42,"filename":"chapitres/introduction.typ"}
```

- **Erreurs** : `400` corps/champ invalide ; `404` projet absent, utilisateur non propriétaire ou fichier absent ; `500` erreur de base de données/mise à jour.

Les routes `create`, `delete`, `rename` et `move` sont aussi enregistrées pour `OPTIONS`. Les pré-requêtes CORS sont traitées globalement par le serveur et répondent sans exécuter les opérations métier.

# API WebSocket collaborative

## Connexion

### `GET /back/projects/rooms?room={idProject}`

URL locale :

```text
ws://localhost:8081/back/projects/rooms?room=42
```

- **Authentification** : le handshake doit transmettre le cookie de session de la connexion HTTP.
- **Paramètre query** : `room` (entier, requis en pratique) identifiant du projet. Le contrôleur ne lit actuellement que ce paramètre ; les anciens paramètres `name` et `filename` sont ignorés.
- **Conditions** : session authentifiée et accès en lecture au projet.
- **À la connexion** : le serveur crée ou rejoint la room. Lorsqu’il crée une nouvelle room, le fichier principal devient le fichier de travail initial. Si la room existe déjà, le client doit sélectionner son fichier avec `switch_file`. Aucun message JSON de succès initial n’est envoyé.
- **Refus** : le handshake/socket est fermé si l’accès au projet est refusé ou si la room ne peut pas être créée.

## Messages client → serveur

Les messages applicatifs doivent être des trames texte contenant un objet JSON.

### Envoyer un diff

```json
{"action":"diff","patch":"<texte du patch>"}
```

`patch` est une chaîne contenant le patch de modification attendu par le backend. Le client doit avoir un fichier de travail sélectionné et le droit d’écriture. Les diffs sont mis en file, appliqués périodiquement au projet, puis diffusés aux autres utilisateurs de la room qui travaillent sur le même fichier.

### Changer de fichier de travail

```json
{"action":"switch_file","filename":2}
```

Bien que la propriété s’appelle `filename`, sa valeur attendue est un **entier `fileId`**, obtenu dans `content` de la réponse HTTP `/tree` — pas un nom de fichier. Un identifiant de fichier inexistant provoque un message `error`.

### Demander si un rendu plus récent est disponible

```json
{"action":"new_render_ask","timestamp":1734200000000}
```

- `timestamp` (entier 64 bits, millisecondes depuis l’époque Unix) : timestamp du PDF dont le client dispose déjà. Utiliser `0` si aucun rendu précédent n’est connu.
- Le serveur compare cette valeur à la date de modification de `project.pdf`.

## Messages serveur → client

### Diff reçu d’un autre utilisateur

```json
{"action":"diff","patch":"<texte du patch>"}
```

Le serveur diffuse normalement les diffs aux autres connexions de la room qui travaillent sur le même fichier ; il ne renvoie pas le diff à son auteur.

### Résultat de la vérification du rendu

```json
{"action":"new_render_resp","has_newer":true,"timestamp":1734200001000}
```

- `has_newer` (booléen) indique si le PDF est plus récent que le timestamp envoyé.
- `timestamp` (entier 64 bits, millisecondes depuis l’époque Unix) donne la date de modification du PDF. Il vaut `-1` si le PDF n’existe pas ou si sa date ne peut pas être lue ; dans ce cas, `has_newer` vaut `false`.
- Si la room n’existe plus, le serveur répond avec `{"action":"error","message":"Room does not exist."}`.

### Arborescence modifiée

```json
{"action":"tree"}
```

Cette trame est une notification sans contenu d’arborescence. Le client doit ensuite appeler `GET /back/projects/{id}/workspace/tree`.

### Erreur

```json
{"action":"error","message":"..."}
```

Peut notamment être envoyé si le JSON est invalide, si le changement de fichier échoue ou si la connexion à la room échoue. Une action inconnue est actuellement journalisée côté serveur, sans réponse d’erreur garantie.

### Accès révoqué

```json
{"action":"access_revoked","user":12,"project":42}
```

Après cette notification, le serveur ferme la connexion WebSocket.

# Formats d’erreur HTTP génériques

Les erreurs JSON suivent généralement cette structure :

```json
{"action":"error","message":"User not authenticated."}
```

Les erreurs d’authentification sont généralement `401`, les paramètres invalides `400`, l’accès refusé ou les éléments absents `403`/`404` selon la route, et les erreurs internes `500`. Les réponses de fichiers et certains succès (`create`, `delete`, `rename`, `move`) ne sont pas des objets JSON.

---

> **Note :** ce fichier a été généré par une IA à titre informatif uniquement et ne fait pas nécessairement foi.
