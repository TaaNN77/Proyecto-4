#!/bin/bash
# Uso: ./subir.sh "mensaje del commit"

read -p "Mensaje del commit: " MSG

while [ -z "$MSG" ]; do
  read -p "No puede estar vacío. Mensaje del commit: " MSG
done

git add .
git commit -m "$MSG"
git push
