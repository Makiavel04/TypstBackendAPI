#!/usr/bin/env bash
set -euo pipefail

DB_PATH="data/typst_database.db"
INIT_SQL="sql/init.sql"
DROP_SQL="sql/drop.sql"

usage() {
  cat <<EOF
Usage: $(basename "$0") [-c] [-d] [-h]

Options:
  -c    Initialise / crée la structure de la base ($INIT_SQL)
  -d    Supprime / vide les tables via $DROP_SQL
  -h    Affiche cette aide

Exemples:
  $(basename "$0") -c          # Crée les tables
  $(basename "$0") -d          # Vide / drop les tables
  $(basename "$0") -d -c       # Réinitialise complètement
EOF
}

DO_DROP=false
DO_CREATE=false

while getopts ":dch" opt; do
  case "$opt" in
    d) DO_DROP=true ;;
    c) DO_CREATE=true ;;
    h)
      usage
      exit 0
      ;;
    \?)
      echo "Option invalide : -$OPTARG" >&2
      usage >&2
      exit 1
      ;;
  esac
done

if ! $DO_DROP && ! $DO_CREATE; then
  echo "Aucune option spécifiée." >&2
  usage >&2
  exit 1
fi

# S'assure que le dossier parent de la base existe
mkdir -p "$(dirname "$DB_PATH")"

run_sql() {
  local file="$1"
  local label="$2"

  if [[ ! -f "$file" ]]; then
    echo "Erreur : fichier introuvable -> $file" >&2
    exit 1
  fi

  echo "[$label] Exécution de $file sur $DB_PATH..."
  sqlite3 "$DB_PATH" < "$file"
}

if $DO_DROP; then
  run_sql "$DROP_SQL" "DROP"
fi

if $DO_CREATE; then
  run_sql "$INIT_SQL" "CREATE"
fi

echo "Terminé avec succès."