#!/usr/bin/env bash
# install.sh : initialise le back (base de données, dossiers de données, image Docker) et compile en option.
#
# Usage : ./install.sh [-y] [--no-db] [--no-docker] [--build]
#   -y            ne demande pas de confirmation avant de vider les dossiers
#   --no-db       n'exécute pas sql/create_db.sh
#   --no-docker   ne télécharge pas l'image Docker de Typst
#   --build       compile le projet (cmake + make) dans build/
set -euo pipefail

cd "$(dirname "$0")"

TYPST_IMAGE="ghcr.io/typst/typst:latest"

ASSUME_YES=0
DO_DB=1
DO_DOCKER=1
DO_BUILD=0

for arg in "$@"; do
  case "$arg" in
    -y)           ASSUME_YES=1 ;;
    --no-db)      DO_DB=0 ;;
    --no-docker)  DO_DOCKER=0 ;;
    --build)      DO_BUILD=1 ;;
    -h|--help)
      sed -n '2,9p' "$0"
      exit 0
      ;;
    *)
      echo "Option inconnue : $arg" >&2
      exit 1
      ;;
  esac
done

DATA_DIRS=(data/tmp data/projects data/exports)

# --- Confirmation (l'opération supprime le contenu des projets) -------------
if [[ $ASSUME_YES -ne 1 ]]; then
  echo "Ceci va VIDER : ${DATA_DIRS[*]}"
  [[ $DO_DB -eq 1 ]] && echo "et exécuter sql/create_db.sh -dc"
  read -r -p "Continuer ? [y/N] " answer
  [[ "$answer" =~ ^[yYoO]$ ]] || { echo "Annulé."; exit 1; }
fi

# --- Base de données ---------------------------------------------------------
if [[ $DO_DB -eq 1 ]]; then
  command -v sqlite3 >/dev/null || { echo "sqlite3 est introuvable : installez-le (ex. sudo apt install sqlite3)." >&2; exit 1; }
  echo "==> Création de la base de données"
  bash sql/create_db.sh -dc
fi

# --- Image Docker ------------------------------------------------------------
if [[ $DO_DOCKER -eq 1 ]]; then
  command -v docker >/dev/null || { echo "docker est introuvable : installez-le (ou utilisez --no-docker)." >&2; exit 1; }
  docker info >/dev/null 2>&1 || { echo "Le démon Docker ne répond pas (est-il lancé ? votre utilisateur est-il dans le groupe docker ?)." >&2; exit 1; }
  if docker image inspect "$TYPST_IMAGE" >/dev/null 2>&1; then
    echo "==> Image Docker $TYPST_IMAGE déjà présente"
  else
    echo "==> Téléchargement de l'image Docker $TYPST_IMAGE"
    docker pull "$TYPST_IMAGE"
  fi
fi

# --- Conteneurs Docker existants --------------------------------------------
if [[ $DO_DOCKER -eq 1 ]]; then
  mapfile -t OLD_CONTAINERS < <(docker ps -a --filter "name=^typst_container_" --format '{{.Names}}')
  if [[ ${#OLD_CONTAINERS[@]} -gt 0 ]]; then
    echo "==> Conteneurs existants : ${OLD_CONTAINERS[*]}"
    remove=0
    if [[ $ASSUME_YES -eq 1 ]]; then
      remove=1
    else
      read -r -p "Les supprimer ? [y/N] " answer
      [[ "$answer" =~ ^[yYoO]$ ]] && remove=1
    fi
    if [[ $remove -eq 1 ]]; then
      docker rm -f "${OLD_CONTAINERS[@]}" >/dev/null
      echo "    supprimés"
    else
      echo "    conservés (le serveur échouera à démarrer un conteneur de même nom)"
    fi
  fi
fi

# --- Dossiers de données -----------------------------------------------------
echo "==> Préparation des dossiers de données"
for dir in "${DATA_DIRS[@]}"; do
  mkdir -p "$dir"
  # vide le contenu (fichiers cachés inclus) sans supprimer le dossier lui-même
  find "$dir" -mindepth 1 -delete
  echo "    $dir : prêt et vide"
done

# --- Compilation (optionnelle) -----------------------------------------------
if [[ $DO_BUILD -eq 1 ]]; then
  echo "==> Compilation"
  bash ./run.sh compile
fi

echo "==> Terminé."