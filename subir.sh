#!/bin/bash
# Uso: ./subir.sh "mensaje del commit"

if [ -z "$1" ]; then
  MSG="cambios $(date '+%Y-%m-%d %H:%M')"
else
  MSG="$1"
fi

git add .
git commit -m "$MSG"
git push
