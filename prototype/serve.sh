#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
echo "Character Lab: http://localhost:8000/web/"
python3 -m http.server 8000
