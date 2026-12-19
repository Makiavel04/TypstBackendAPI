# Référence API — HTTP et WebSocket

Documentation établie à partir des routes des contrôleurs et des helpers de réponses actuellement présents dans le projet. Les conditions et réponses ci-dessous décrivent le comportement visible dans le code ; elles ne constituent pas une garantie d’exécution.

## Configuration et conventions

Configuration locale de `config.json` :

```text
HTTP : http://localhost:8081
WS   : ws://localhost:8081
```

Le backend utilise une session serveur Drogon. Après inscription ou connexion, conserver le cookie de session reçu (`Set-Cookie`) et le renvoyer dans les requêtes protégées et lors du handshake WebSocket. La configuration active les sessions, avec un timeout de 3600 secondes et `SameSite=Lax`.

Le serveur écoute en HTTP sans TLS dans la configuration locale. Les en-têtes CORS actuels autorisent `Access-Control-Allow-Origin: *`, mais ne définissent pas `Access-Control-Allow-Credentials`; les appels navigateur cross-origin avec cookie nécessitent donc une configuration adaptée.

Pour les routes qui lisent un corps JSON, envoyer `Content-Type: application/json` et un objet JSON. Les paramètres de corps sont requis sauf indication contraire. Les paramètres `Query` se placent dans l’URL, les paramètres `Path` dans le chemin.

Les erreurs JSON ont généralement la forme suivante :

```json
{"action":"error","message":"..."}
```

Les réponses de fichier sont binaires, et plusieurs opérations de workspace réussies renvoient un corps vide. Le statut HTTP reste donc important pour interpréter la réponse.

### Authentification et accès

- Les routes marquées **Session requise** vérifient la session utilisateur, directement ou via `AuthFilter`.
- Le contrôle de session seul ne donne pas accès à tous les projets : les routes de projet contrôlent également l’accès en lecture ou en écriture, selon l’opération.
- Le contrôle d’accès générique à un projet renvoie `404` pour un projet inexistant ou un accès refusé, et `500` si la vérification en base échoue.
- Les contrôles de workspace exigent en plus que l’utilisateur soit connecté à la room WebSocket du projet.

# API HTTP

## AuthController

Ces routes ne passent pas par `AuthFilter`. L’inscription et la connexion refusent toutefois une session déjà authentifiée.

### `POST /back/register`

- **Session** : non requise ; doit être absente/non authentifiée.
- **Corps JSON** :
  - `username` (string, requis)
  - `password` (string, requis)
- **Succès `200`** : crée le compte, ajoute `userId` à la session et répond :

```json
{"action":"login","message":"Register successful"}
```

- **Erreurs** : `400` corps/champ absent ou invalide ; `401` si déjà authentifié ; `500` si le hachage ou l’insertion en base échoue (y compris les erreurs telles qu’un nom déjà utilisé).

### `POST /back/login`

- **Session** : non requise ; doit être absente/non authentifiée.
- **Corps JSON** :
  - `username` (string, requis)
  - `password` (string, requis)
- **Succès `200`** : ajoute `userId` à la session et répond :

```json
{"action":"login","message":"Login successful"}
```

- **Erreurs** : `400` corps/champ absent ou invalide ; `401` si déjà authentifié ou identifiants incorrects ; `500` erreur de base de données.

### `POST /back/logout`

- **Session** : requise.
- **Arguments** : aucun.
- **Succès `200`** : vide la session.

```json
{"action":"logout","message":"Logout successful."}
```

- **Erreur** : `401` si la session n’est pas authentifiée.

### `GET /back/auth/check`

- **Session** : requise.
- **Arguments** : aucun.
- **Succès `200`** :

```json
{"action":"login","message":"User is authenticated."}
```

- **Erreur** : `401` si la session n’est pas authentifiée.

## UserController

### `GET /back/users/search?pattern=...`

- **Session** : requise (`AuthFilter` et vérification de session).
- **Query** :
  - `pattern` (string, requis) : fragment de nom d’utilisateur ; recherche insensible à la casse.
- **Traitement** : au plus 10 résultats, triés par nom d’utilisateur.
- **Succès `200`** :

```json
{
  "action": "users_list",
  "users": [
    {"id": 12, "username": "alice"}
  ]
}
```

- **Erreurs** : `400` paramètre absent/invalide ; `401` non authentifié ; `500` erreur de base de données.

## ProjectController

Toutes les routes de ce contrôleur requièrent une session.

### `POST /back/projects/create`

- **Corps JSON** :
  - `projectName` (string, requis)
- **Conditions** : utilisateur authentifié ; le projet et l’accès propriétaire doivent pouvoir être créés. Le code crée également le dossier de projet, `main.typ` et le dossier d’export.
- **Succès `201`** :

```json
{"action":"create_project","project_name":"Mon projet","id":42}
```

- **Erreurs** : `400` création du projet ou attribution de l’accès impossible ; `401` non authentifié ; `500` erreur DB ou filesystem.

### `DELETE /back/projects/{idProject}/delete`

- **Path** :
  - `idProject` (entier, requis)
- **Conditions** : l’utilisateur doit être propriétaire du projet.
- **Succès `200`** :

```json
{"action":"delete_project","id":42}
```

- **Erreurs** : `401` non authentifié ; `404` projet absent ou utilisateur non propriétaire ; `500` erreur lors de la suppression du dossier ou en base.

### `GET /back/projects/list`

- **Arguments** : aucun.
- **Conditions** : session authentifiée ; renvoie les projets accessibles à l’utilisateur.
- **Tri** : nom de projet, insensible à la casse.
- **Succès `200`** (chaque élément contient les identifiants de tags associés) :

```json
{
  "action": "project_list",
  "projects": [
    {
      "id": 42,
      "project_name": "Mon projet",
      "canWrite": true,
      "owner_id": 7,
      "owner_name": "alice",
      "tags": [3, 8]
    }
  ]
}
```

Quand l’utilisateur n’a aucun projet, `projects` est un tableau vide. Les tags sont renvoyés sous forme d’identifiants, pas d’objets détaillés.

- **Attention sur `owner_name`** : dans la requête actuelle, ce champ vient de l’utilisateur associé à la ligne `access` filtrée par l’ID de l’utilisateur connecté. Il peut donc contenir le nom de l’utilisateur connecté plutôt que celui du propriétaire indiqué par `owner_id`.
- **Erreurs** : `401` non authentifié ; `500` erreur de lecture des projets ou de leurs tags.

### `GET /back/projects/{idProject}/users`

- **Path** :
  - `idProject` (entier, requis)
- **Conditions** : accès en lecture au projet.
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

- **Erreurs** : `401` non authentifié ; `404` projet absent ou accès refusé ; `500` erreur de base de données.

### `GET /back/projects/{idProject}/export`

- **Path** :
  - `idProject` (entier, requis)
- **Conditions** : accès en lecture au projet ; le PDF d’export doit exister.
- **Succès `200`** : fichier `project.pdf` en réponse binaire, avec le nom de fichier et le type de contenu détecté (`application/pdf`).
- **Erreurs** : `401` non authentifié ; `404` accès/projet refusé ou PDF absent ; `500` erreur du contrôle d’accès.

## ProjectAccessController

Les deux routes demandent une session. Seul le propriétaire peut modifier les accès ; le propriétaire lui-même ne peut pas être ajouté ou retiré comme cible.

### `POST /back/projects/{idProject}/access/update`

- **Path** :
  - `idProject` (entier, requis)
- **Corps JSON** :
  - `targetId` (entier, requis) : identifiant de l’utilisateur cible.
  - `canWrite` (booléen, requis) : `true` pour autoriser l’écriture, `false` pour lecture seule.
- **Conditions** : utilisateur connecté propriétaire du projet ; utilisateur cible existant et non propriétaire.
- **Succès `200`** :

```json
{"action":"access_updated","user":12,"project":42,"canWrite":false}
```

Si l’utilisateur cible est connecté à la room, son droit d’écriture dans le contexte WebSocket est actualisé.

- **Erreurs** : `400` corps/champ invalide ; `401` non authentifié ; `404` cible/projet introuvable ou opération non applicable ; `500` erreur DB.

### `DELETE /back/projects/{idProject}/access/revoke?targetId=12`

- **Path** :
  - `idProject` (entier, requis)
- **Query** :
  - `targetId` (entier, requis) : identifiant de l’utilisateur dont l’accès doit être révoqué.
- **Conditions** : l’utilisateur connecté est propriétaire ; l’accès cible doit exister ; la cible ne peut pas être le propriétaire.
- **Succès `200`** :

```json
{"action":"access_revoked","user":12,"project":42}
```

Les connexions WebSocket actives de la cible à cette room sont averties puis fermées.

- **Erreurs** : `400` query/champ invalide ; `401` non authentifié ; `404` accès absent ou demande non autorisée ; `500` erreur DB.

## TagController

Toutes les routes de ce contrôleur requièrent une session. Les tags sont personnels (propriétaire `id_owner`) et peuvent être associés à des projets.

### `POST /back/tags/create`

- **Corps JSON** :
  - `tagName` (string, requis)
- **Conditions** : l’utilisateur connecté devient propriétaire du tag ; le nom doit pouvoir être inséré.
- **Succès `201`** :

```json
{"action":"create_tag","tag_name":"Cours","id":3,"owner_id":7}
```

- **Erreurs** : `400` corps/champ invalide ; `401` non authentifié ; `409` insertion sans ligne créée (par exemple tag déjà existant) ; `500` erreur DB.

### `DELETE /back/tags/{idTag}/delete`

- **Path** :
  - `idTag` (entier, requis)
- **Conditions** : l’utilisateur connecté doit être propriétaire du tag.
- **Succès `200`** :

```json
{"action":"delete_tag","id":3}
```

- **Erreurs** : `401` non authentifié ; `404` tag absent ou non détenu par l’utilisateur ; `500` erreur DB.

### `GET /back/tags/search?pattern=...`

- **Query** :
  - `pattern` (string, requis) : fragment du nom de tag, recherche insensible à la casse.
- **Conditions** : recherche limitée aux tags appartenant à l’utilisateur connecté ; au plus 10 résultats, triés par nom.
- **Succès `200`** :

```json
{
  "action": "tags_list",
  "tags": [
    {"id": 3, "tag_name": "Cours"}
  ]
}
```

- **Erreurs** : `400` paramètre absent/invalide ; `401` non authentifié ; `500` erreur DB.

### `GET /back/tags/list`

- **Arguments** : aucun.
- **Conditions** : renvoie tous les tags appartenant à l’utilisateur connecté, triés par nom sans tenir compte de la casse.
- **Succès `200`** :

```json
{
  "action": "tags_list",
  "tags": [
    {"id": 3, "tag_name": "Cours"}
  ]
}
```

- **Erreurs** : `401` non authentifié ; `500` erreur DB.

### `POST /back/projects/{idProject}/tags/add`

- **Path** :
  - `idProject` (entier, requis)
- **Corps JSON** :
  - `tagId` (entier, requis)
- **Conditions effectives dans le code** : une ligne d’accès au projet doit exister pour l’utilisateur connecté et le tag doit lui appartenir. La route ne demande pas explicitement `canWrite`.
- **Succès `200`** :

```json
{"action":"add_project_tag","project":42,"tag":3}
```

- **Erreurs** : `400` corps/champ invalide ; `401` non authentifié ; `404` projet, accès ou tag introuvable/non détenu ; `500` erreur DB.

### `DELETE /back/projects/{idProject}/tags/{idTag}/remove`

- **Path** :
  - `idProject` (entier, requis)
  - `idTag` (entier, requis)
- **Conditions effectives dans le code** : le tag doit appartenir à l’utilisateur connecté et l’association tag-projet doit exister. Cette route ne vérifie pas séparément un droit d’accès au projet.
- **Succès `200`** :

```json
{"action":"remove_project_tag","project":42,"tag":3}
```

- **Erreurs** : `401` non authentifié ; `404` association absente ou tag non détenu ; `500` erreur DB.

### `GET /back/projects/{idProject}/tags`

- **Path** :
  - `idProject` (entier, requis)
- **Conditions effectives dans le code** : renvoie les tags associés au projet qui appartiennent à l’utilisateur connecté. Le contrôleur ne fait pas d’appel au contrôle générique d’accès au projet.
- **Succès `200`** :

```json
{
  "action": "tags_list",
  "tags": [
    {"id": 3, "tag_name": "Cours"}
  ]
}
```

- **Erreurs** : `401` non authentifié ; `500` erreur DB. Une liste vide est possible.

## ProjectWorkspaceController

Les routes de workspace exigent une session. Elles contrôlent l’accès au projet, puis requièrent généralement une room active et l’utilisateur connecté à cette room. Les opérations de lecture demandent l’accès en lecture ; création/modification/import demandent l’accès en écriture.

Préfixe utilisé pour les routes de fichiers :

```text
/back/projects/{id}/workspace
```

`id` est l’identifiant entier du projet.

### `GET /back/projects/{id}/workspace/tree`

- **Arguments** : `id` dans le path.
- **Conditions** : accès en lecture ; room ouverte ; utilisateur connecté à la room.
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

Chaque nœud contient `name`, `id`, `isMain` et `type`; les dossiers ont également `children`. Les IDs sont ceux à utiliser pour les opérations qui ciblent un élément.

- **Erreurs** : `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/projet/room absent ; `400` chemin inexistant invalide ou erreur filesystem.

### `GET /back/projects/{id}/workspace/file?fileId=2`

- **Path** : `id` (entier).
- **Query** : `fileId` (entier, requis), l’ID d’un nœud de l’arborescence.
- **Conditions** : accès en lecture ; room ouverte ; utilisateur connecté à la room ; élément et fichier présents.
- **Succès `200`** : fichier renvoyé en binaire, sans enveloppe JSON. Le type MIME dépend de l’extension reconnue ; sinon, `application/octet-stream`.
- **Erreurs** : `400` paramètre invalide ou chemin refusé ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room/ID/fichier absent.

### `PUT /back/projects/{id}/workspace/create`

- **Path** : `id` (entier).
- **Corps JSON** :
  - `filename` (string, requis) : chemin relatif du nouveau fichier ou dossier.
  - `type` (string, requis) : `"file"` ou `"directory"`.
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur connecté à la room ; chemin situé dans le projet ; destination non existante.
- **Succès `201`** : réponse vide ; une notification WebSocket `{"action":"tree"}` est diffusée.
- **Erreurs** : `400` paramètres invalides ou type inconnu ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room/projet absent ; `500` exception de création filesystem.

### `DELETE /back/projects/{id}/workspace/delete?fileId=3`

- **Path** : `id` (entier).
- **Query** : `fileId` (entier, requis).
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur connecté à la room ; ID présent ; l’élément ne doit être ni le fichier principal ni un parent de celui-ci.
- **Succès `200`** : réponse vide ; notification WebSocket `{"action":"tree"}`.
- **Erreurs** : `400` suppression interdite ou exception de suppression ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room/ID absent.

### `POST /back/projects/{id}/workspace/rename`

- **Path** : `id` (entier).
- **Corps JSON** :
  - `fileId` (entier, requis) : ID de l’élément à renommer.
  - `newFilename` (string, requis) : nouveau nom dans le même dossier ; ce champ n’est pas un chemin de déplacement.
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur connecté à la room ; élément existant ; nouveau nom valide et destination libre.
- **Succès `200`** : réponse vide ; notification WebSocket `{"action":"tree"}`. Si le fichier principal est renommé, son chemin est mis à jour.
- **Erreurs** : `400` paramètres invalides ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room absent ; `500` exception de renommage.

### `POST /back/projects/{id}/workspace/move`

- **Path** : `id` (entier).
- **Corps JSON** :
  - `fileId` (entier, requis) : ID de l’élément à déplacer.
  - `newDirId` (entier, requis) : ID du dossier de destination, obtenu dans l’arborescence.
- **Comportement** : le serveur reconstitue le chemin de destination et conserve le nom actuel de l’élément. Il ne faut pas fournir un chemin ou un nom dans `newDirId`.
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur connecté à la room ; `newDirId` désigne un dossier ; l’élément à déplacer existe ; le déplacement ne crée pas de destination déjà existante ni de déplacement d’un dossier dans lui-même.
- **Succès `200`** : réponse vide ; notification WebSocket `{"action":"tree"}`. Si le fichier principal est déplacé, son chemin est mis à jour.
- **Erreurs** : `400` paramètres invalides, cible qui n’est pas un dossier ou déplacement invalide ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room/ID cible/ID élément absent ; `500` autre exception de déplacement.

### `POST /back/projects/{idProject}/workspace/mainfile`

- **Path** : `idProject` (entier).
- **Corps JSON** :
  - `newMainFileId` (entier, requis) : ID du fichier à définir comme fichier principal.
- **Conditions** : l’utilisateur connecté doit être propriétaire du projet ; le fichier ID doit être connu de la room.
- **Succès `200`** :

```json
{"action":"change_main_file","id":42,"filename":"chapitres/introduction.typ"}
```

- **Erreurs** : `400` corps/champ invalide ; `401` non authentifié ; `404` projet absent, utilisateur non propriétaire ou fichier introuvable ; `500` erreur DB ou mise à jour du fichier principal.

### `POST /back/projects/{id}/workspace/import`

- **Path** : `id` (entier).
- **Corps** : `multipart/form-data` contenant au moins un fichier. Le code importe le premier fichier reçu ; son nom d’origine est utilisé comme nom dans la racine du projet.
- **Conditions** : droit d’écriture ; room ouverte ; utilisateur connecté à la room ; nom de fichier importable dans le projet.
- **Succès `200`** : réponse vide ; notification WebSocket `{"action":"tree"}`.
- **Erreurs** : `400` fichier absent, requête multipart invalide ou chemin refusé ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room absent ; `500` erreur filesystem/import.

### `GET /back/projects/{idProject}/workspace/log?cursor=0`

- **Path** : `idProject` (entier).
- **Query** :
  - `cursor` (entier requis par le lecteur de requête ; offset en octets dans le fichier de log).
- **Conditions** : accès en lecture ; room ouverte ; utilisateur connecté à la room.
- **Succès `200`** :

```json
{
  "action": "new_log",
  "content": "Log output...\n",
  "cursor": 42,
  "reset": false
}
```

`content` contient les lignes complètes disponibles après le curseur. `cursor` est le nouvel offset en octets. `reset` indique que le curseur fourni était supérieur à la taille courante du log et que la lecture a repris au début. Si le fichier de log est absent/non lisible, le helper renvoie un contenu vide avec un curseur réinitialisé.

- **Erreurs** : `400` curseur absent/invalide ; `401` non authentifié ; `403` utilisateur non connecté à la room ; `404` accès/room absent ; `500` erreur de vérification d’accès.

Les opérations `create`, `delete`, `rename`, `move` et `import` sont aussi enregistrées pour `OPTIONS`. Le serveur traite globalement les requêtes pré-vol CORS `OPTIONS`.

# API WebSocket collaborative

## Connexion à une room

### `GET /back/projects/rooms?room={idProject}`

Exemple local :

```text
ws://localhost:8081/back/projects/rooms?room=42
```

- **Authentification** : transmettre le cookie de session dans le handshake.
- **Query** : `room` (ID entier du projet). Le code ne lit pas les paramètres `name` ou `filename`.
- **Conditions** : session authentifiée et accès en lecture au projet.
- **À la connexion** : l’utilisateur rejoint la room et son fichier de travail initial est défini sur le fichier principal, que la room vienne d’être créée ou qu’elle existe déjà.
- **Succès** : après connexion, le serveur envoie :

```json
{"action":"ws_connected"}
```

- **Refus** : le socket est fermé si le projet/l’accès est refusé ou si la room ne peut pas être créée. Une erreur JSON peut être envoyée avant fermeture en cas d’exception pendant la création de room.

## Messages client → serveur

Les messages applicatifs attendus sont des trames texte contenant un objet JSON.

### Envoyer un diff

```json
{"action":"diff","patch":"<texte du patch>"}
```

- `patch` (string) : patch de modification.
- Le diff est pris en compte si le contexte a un fichier de travail défini et `canWrite=true`. Les diffs sont appliqués périodiquement ; après application, ils sont diffusés aux autres utilisateurs de la room travaillant sur le même fichier.
- Le serveur ne renvoie pas d’accusé de réception dédié à l’émetteur.

### Changer de fichier de travail

```json
{"action":"switch_file","filename":2}
```

- `filename` est historiquement le nom de la clé, mais sa valeur attendue est un entier `fileId` issu du `tree`, et non un chemin ou nom de fichier.
- Un ID invalide/non existant produit un message WebSocket `error`.

### Vérifier si un rendu PDF est plus récent

```json
{"action":"new_render","timestamp":1734200000000}
```

- `timestamp` (entier 64 bits, millisecondes depuis l’époque Unix) : timestamp du PDF détenu par le client ; s’il est omis, le code utilise `0`.
- Le serveur compare le timestamp avec la date de modification du `project.pdf`.

### Vérifier si le log a changé

```json
{"action":"new_log","cursor":42}
```

- `cursor` (entier non signé lu comme `uint64`, offset en octets connu du client) ; s’il est omis, le code utilise `0`.
- Cette vérification indique si la taille du log diffère du curseur. Pour recevoir le contenu, appeler ensuite la route HTTP `GET /back/projects/{idProject}/workspace/log?cursor=...`.

## Messages serveur → client

### Diff reçu d’un autre utilisateur

```json
{"action":"diff","patch":"<texte du patch>"}
```

Diffusé aux autres connexions de la room dont le fichier de travail correspond au fichier du diff.

### Notification de connexion

```json
{"action":"ws_connected"}
```

Envoyée à la connexion après l’ajout de l’utilisateur à la room.

### Notification d’arborescence modifiée

```json
{"action":"tree"}
```

Notification sans arborescence intégrée ; récupérer les nouvelles données via `GET /back/projects/{id}/workspace/tree`.

### Résultat de vérification du rendu

```json
{"action":"new_render","has_newer":true,"timestamp":1734200001000}
```

- `has_newer` (booléen) indique si le PDF est plus récent que le timestamp client.
- `timestamp` (entier 64 bits en millisecondes) est le timestamp du PDF ; vaut `-1` si le PDF n’existe pas ou si sa date ne peut pas être lue, auquel cas `has_newer` vaut `false`.

### Résultat de vérification du log

```json
{"action":"new_log","has_newer":true}
```

`has_newer` est vrai si la taille courante du fichier log est différente du curseur envoyé. Ce message ne contient pas les lignes du log ; utiliser l’endpoint HTTP de lecture des logs.

### Erreur

```json
{"action":"error","message":"..."}
```

Envoyée notamment pour un JSON invalide, un fichier sélectionné inexistant, un contexte invalide ou une room absente. Une action inconnue est journalisée ; le code ne garantit pas de réponse d’erreur dans ce cas.

### Accès révoqué

```json
{"action":"access_revoked","user":12,"project":42}
```

Envoyée aux connexions de l’utilisateur concerné lors de la révocation de ses droits, puis le socket est fermé.

# Mention

> Ce fichier a été généré par une IA à titre informatif uniquement et ne fait pas nécessairement foi. Les routes et comportements peuvent évoluer ; vérifier le code source en cas de divergence.
