#!/usr/bin/env bash
set -euo pipefail

DB_PATH="data/typst_database.db"
INIT_SQL="sql/init.sql"
DROP_SQL="sql/drop.sql"
FAKE_SQL="sql/fake_data.sql"

usage() {
  cat <<EOF
Usage: $(basename "$0") [-c] [-d] [-a] [-h]

Options:
  -c    Initialise / crée la structure de la base ($INIT_SQL)
  -d    Supprime / vide les tables via $DROP_SQL
  -a    Insère les données de test via $FAKE_SQL
  -h    Affiche cette aide

Exemples:
  $(basename "$0") -c          # Crée les tables
  $(basename "$0") -d          # Vide / drop les tables
  $(basename "$0") -a          # Ajoute les fausses données
  $(basename "$0") -d -c -a    # Réinitialise complètement et remplit
EOF
}

DO_DROP=false
DO_CREATE=false
DO_FAKE=false

while getopts ":dcah" opt; do
  case "$opt" in
    d) DO_DROP=true ;;
    c) DO_CREATE=true ;;
    a) DO_FAKE=true ;;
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

if ! $DO_DROP && ! $DO_CREATE && ! $DO_FAKE; then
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

if $DO_FAKE; then
  run_sql "$FAKE_SQL" "FAKE DATA"
fi

echo "Terminé avec succès."